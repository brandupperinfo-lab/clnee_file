/**
 * ACIO - Advanced Controller I/O Library
 * Button input handling with debounce and multi-click detection
 */

#ifndef ACIO_H
#define ACIO_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Input State Enum */
typedef enum {
    ACIO_INPUTSTATE_RELEASED = 0,
    ACIO_INPUTSTATE_PRESSED = 1
} ACIO_InputState;

/* Logic Input Handle - stores function pointer to read input state */
typedef struct {
    ACIO_InputState (*get_state)(void);
} LogicInput_HandleTypeDef;

/* NthInputController Configuration */
typedef struct {
    uint16_t debounce_tick;       /* Debounce time in ticks */
    uint16_t event_interval_tick; /* Interval between events */
    uint8_t max_nth;              /* Maximum click count to detect */
    LogicInput_HandleTypeDef *hli; /* Pointer to logic input handle */
} NthInputController_ConfigTypeDef;

/* NthInputController Callbacks */
typedef struct {
    void (*nth_clicked)(uint8_t nth);
    void (*nth_long_pressed)(uint8_t nth, uint16_t iter);
    void (*nth_after_released)(uint8_t nth, uint16_t iter);
} NthInputController_CallbackTypeDef;

/* NthInputController Handle - internal state */
typedef struct {
    NthInputController_ConfigTypeDef config;
    NthInputController_CallbackTypeDef callback;

    /* Internal state */
    ACIO_InputState current_state;
    ACIO_InputState last_state;
    uint16_t debounce_counter;
    uint16_t press_counter;
    uint16_t release_counter;
    uint8_t click_count;
    uint8_t is_long_press;
    uint8_t initialized;
} NthInputController_HandleTypeDef;

/* Function Prototypes */
void ACIO_NthInputController_SetConfig(NthInputController_HandleTypeDef *hnic,
                                        NthInputController_ConfigTypeDef *config);
void ACIO_NthInputController_SetCallback(NthInputController_HandleTypeDef *hnic,
                                          NthInputController_CallbackTypeDef *callback);
void ACIO_NthInputController_Init(NthInputController_HandleTypeDef *hnic);
void ACIO_NthInputController_Update(NthInputController_HandleTypeDef *hnic);

#ifdef __cplusplus
}
#endif

#endif /* ACIO_H */
