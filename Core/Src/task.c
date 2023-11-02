#include "task.h"

extern uint8_t button_short_wait;
extern uint8_t button_long_wait;
extern uint16_t adc_values[3];
extern float adc_voltages[3];

extern ADC_HandleTypeDef hadc1;

TASK_STATE_CHARGER s_chrg = TASK_CHARGER_INIT;
TASK_STATE_CLEANER s_cln = TASK_CLEANER_INIT;
TASK_STATE_POWER s_pwr = TASK_POWER_INIT;

uint8_t charger_state;
GPIO_PinState hall_state;
GPIO_PinState vusb_state;

void Read_Inputs() {
	charger_state =
			(HAL_GPIO_ReadPin(CHRG_STAT_2_GPIO_Port, CHRG_STAT_2_Pin) == GPIO_PIN_RESET ? 0x10 : 0x00) | \
			(HAL_GPIO_ReadPin(CHRG_STAT_1_GPIO_Port, CHRG_STAT_1_Pin) == GPIO_PIN_RESET ? 0x01 : 0x00);
	hall_state = Read_Hall();
	vusb_state = Read_VUSB();
}

void Task_Charger() {
	static volatile uint8_t dir = 1;
	static volatile uint16_t val = 0;


	switch(s_chrg) {
		case TASK_CHARGER_INIT:
			if(charger_state == 0x00) s_chrg = TASK_CHARGER_IDLE_ENTRY;
			else if(charger_state == 0x01) s_chrg = TASK_CHARGER_STANDBY_ENTRY;
			else if(charger_state == 0x10) s_chrg = TASK_CHARGER_CHARGING_ENTRY;
			break;

		case TASK_CHARGER_IDLE_ENTRY:
			if(val > 0) --val;
			else s_chrg = TASK_CHARGER_IDLE;
			Set_Chrg_LED(val);
			break;

		case TASK_CHARGER_IDLE:
			if(charger_state == 0x01) s_chrg = TASK_CHARGER_STANDBY_ENTRY;
			else if(charger_state == 0x10) s_chrg = TASK_CHARGER_CHARGING_ENTRY;
			break;

		case TASK_CHARGER_CHARGING_ENTRY:
			dir = 1;
			s_chrg = TASK_CHARGER_CHARGING;
			break;

		case TASK_CHARGER_CHARGING:
			if(dir == 1) {
				if(val < 999) ++val;
				else dir = 0;
			}
			else {
				if(val > 0) --val;
				else dir = 1;
			}
			Set_Chrg_LED(val);

			if(charger_state == 0x00) s_chrg = TASK_CHARGER_IDLE_ENTRY;
			else if(charger_state == 0x01) s_chrg = TASK_CHARGER_STANDBY_ENTRY;
			break;

		case TASK_CHARGER_STANDBY_ENTRY:
			if(val < 999) ++val;
			else s_chrg = TASK_CHARGER_STANDBY;
			Set_Chrg_LED(val);
			break;

		case TASK_CHARGER_STANDBY:
			if(charger_state == 0x00) s_chrg = TASK_CHARGER_IDLE_ENTRY;
			else if(charger_state == 0x10) s_chrg = TASK_CHARGER_CHARGING_ENTRY;
			break;
	}
}

void Task_Cleaner() {
	static uint16_t ind_val = 0;
	static uint16_t stat_val = 0;
	static int32_t timer = 0;
	static uint16_t counter = 0;
	static uint8_t stat_dir = 1;

	switch(s_cln) {
		case TASK_CLEANER_INIT:

			s_cln = TASK_CLEANER_IDLE;
			break;

		case TASK_CLEANER_IDLE:
			if(button_short_wait == 1) {
				s_cln = TASK_CLEANER_CLEAN_ENTRY;
				HAL_ADCEx_Calibration_Start(&hadc1);
				button_short_wait = 0;
				button_long_wait = 0;
			}
			else if(button_long_wait == 1) {
				s_cln = TASK_CLEANER_BATT_CHECK;
				button_short_wait = 0;
				button_long_wait = 0;
			}
			break;

		case TASK_CLEANER_CLEAN_ENTRY:
			if(vusb_state == GPIO_PIN_SET) {
				s_cln = TASK_CLEANER_CLEAN_USC;
				timer = 5 * 6 * 1000;
				stat_dir = 1;
			}
			else if(hall_state == GPIO_PIN_RESET) {
				s_cln = TASK_CLEANER_CLEAN_UV;
				timer = 5 * 6 * 1000;
				stat_dir = 1;
				ind_val = 999;
				stat_val = 999;
				Set_UV_C(1);
			}
			else {
				counter = 5;
				timer = 100;
				s_cln = TASK_CLEANER_CLEAN_DONE;
			}
			break;

		case TASK_CLEANER_CLEAN_UV:
			if(button_short_wait == 1 || timer == 0 || hall_state == GPIO_PIN_SET) {
				counter = 5;
				timer = 100;
				s_cln = TASK_CLEANER_CLEAN_DONE;
			}
			else {
				--timer;
			}
			break;

		case TASK_CLEANER_CLEAN_USC:
			Update_USC(adc_voltages[ADC_VAL_IDX_ISENSE]);

			if(stat_dir == 1) {
				if(stat_val < 999) stat_val += 3;
				else stat_dir = 0;
			}
			else {
				if(stat_val > 0) stat_val -= 3;
				else stat_dir = 1;
			}

			if(hall_state == GPIO_PIN_RESET) {
				ind_val = 999;
				Set_UV_C(1);
			}
			else {
				ind_val = 0;
				Set_UV_C(0);
			}

			if(timer == 0 || button_short_wait == 1 || vusb_state == GPIO_PIN_RESET) {
				counter = 5;
				timer = 100;
				s_cln = TASK_CLEANER_CLEAN_DONE;
			}
			else {
				--timer;
			}

			break;

		case TASK_CLEANER_CLEAN_DONE:
			ind_val = 0;
			Set_USC(0);
			Set_UV_C(0);
			if(timer == 0) {
				if(--counter & 0x01) {
					stat_val = 999;
				}
				else {
					stat_val = 0;
				}
				timer = 100;
			}
			else --timer;

			if(counter == 0) {
				s_cln = TASK_CLEANER_IDLE;
				button_short_wait = 0;
				button_long_wait = 0;
			}
			break;

		case TASK_CLEANER_BATT_CHECK:
			s_cln = TASK_CLEANER_IDLE;
			break;
	}
	Set_Stat_LED(stat_val);
	Set_UV_IND(ind_val);
}

void Task_Power() {
	static uint16_t timer = 0;

	switch(s_pwr) {
		case TASK_POWER_INIT:
			timer = 10000;
			s_pwr = TASK_POWER_WFIDLE;
			break;

		case TASK_POWER_WFIDLE:
			if(timer > 0) {
				if(s_chrg != TASK_CHARGER_IDLE || s_cln != TASK_CLEANER_IDLE) {
					timer = 10000;
				}
				--timer;
			}
			else {
				s_pwr = TASK_POWER_STANDBY;
			}
			break;

		case TASK_POWER_STANDBY:
			Standby_Mode();
			break;
	}
}
