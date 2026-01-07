/**
 * ACIO - Advanced Controller I/O Library
 * Implementation file
 */

#include "ACIO.h"
#include <string.h>

void ACIO_NthInputController_SetConfig(NthInputController_HandleTypeDef *hnic,
                                        NthInputController_ConfigTypeDef *config) {
    if (hnic == NULL || config == NULL) return;
    memcpy(&hnic->config, config, sizeof(NthInputController_ConfigTypeDef));
}

void ACIO_NthInputController_SetCallback(NthInputController_HandleTypeDef *hnic,
                                          NthInputController_CallbackTypeDef *callback) {
    if (hnic == NULL || callback == NULL) return;
    memcpy(&hnic->callback, callback, sizeof(NthInputController_CallbackTypeDef));
}

void ACIO_NthInputController_Init(NthInputController_HandleTypeDef *hnic) {
    if (hnic == NULL) return;

    hnic->current_state = ACIO_INPUTSTATE_RELEASED;
    hnic->last_state = ACIO_INPUTSTATE_RELEASED;
    hnic->debounce_counter = 0;
    hnic->press_counter = 0;
    hnic->release_counter = 0;
    hnic->click_count = 0;
    hnic->is_long_press = 0;
    hnic->initialized = 1;
}

void ACIO_NthInputController_Update(NthInputController_HandleTypeDef *hnic) {
    if (hnic == NULL || !hnic->initialized) return;
    if (hnic->config.hli == NULL || hnic->config.hli->get_state == NULL) return;

    /* Read current input state */
    ACIO_InputState raw_state = hnic->config.hli->get_state();

    /* Debounce logic */
    if (raw_state != hnic->current_state) {
        hnic->debounce_counter++;
        if (hnic->debounce_counter >= hnic->config.debounce_tick) {
            hnic->last_state = hnic->current_state;
            hnic->current_state = raw_state;
            hnic->debounce_counter = 0;

            /* State changed - handle transitions */
            if (hnic->current_state == ACIO_INPUTSTATE_PRESSED) {
                /* Button just pressed */
                hnic->press_counter = 0;
                hnic->is_long_press = 0;

                if (hnic->click_count < hnic->config.max_nth) {
                    hnic->click_count++;
                }
            } else {
                /* Button just released */
                if (hnic->callback.nth_after_released != NULL) {
                    hnic->callback.nth_after_released(hnic->click_count, hnic->press_counter);
                }

                /* If not a long press, trigger click callback */
                if (!hnic->is_long_press && hnic->callback.nth_clicked != NULL) {
                    hnic->callback.nth_clicked(hnic->click_count);
                }

                hnic->release_counter = 0;
            }
        }
    } else {
        hnic->debounce_counter = 0;
    }

    /* Handle press duration */
    if (hnic->current_state == ACIO_INPUTSTATE_PRESSED) {
        hnic->press_counter++;

        /* Check for long press */
        if (hnic->press_counter % hnic->config.event_interval_tick == 0) {
            if (hnic->callback.nth_long_pressed != NULL) {
                hnic->callback.nth_long_pressed(hnic->click_count, hnic->press_counter);
            }
            hnic->is_long_press = 1;
        }
    } else {
        /* Handle release duration - reset click count after timeout */
        hnic->release_counter++;
        if (hnic->release_counter >= hnic->config.debounce_tick * 10) {
            hnic->click_count = 0;
            hnic->release_counter = 0;
        }
    }
}
