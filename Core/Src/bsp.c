#include "bsp.h"

void Set_Stat_LED(uint16_t brightness) {
	__HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, brightness);
}

void Set_Chrg_LED(uint16_t brightness) {
	__HAL_TIM_SET_COMPARE(&htim17, TIM_CHANNEL_1, brightness);
}

void Set_UV_C(uint8_t b) {
	HAL_GPIO_WritePin(UV_EN_GPIO_Port, UV_EN_Pin, b ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void Set_UV_IND(uint16_t brightness) {
	__HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, brightness);
}

void Set_USC(uint8_t b) {
	if(b) {
		HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
		HAL_TIMEx_PWMN_Start(&htim1, TIM_CHANNEL_1);
	}
	else {
		HAL_TIM_PWM_Stop(&htim1, TIM_CHANNEL_1);
		HAL_TIMEx_PWMN_Stop(&htim1, TIM_CHANNEL_1);
	}
}

void Update_USC(uint16_t intensity) {
	const uint16_t th_h = 18;
	const uint16_t th_l = 9;
	static uint8_t state = 1;

	if(state == 0) {
		if(intensity > th_h) {
			Set_USC(0);
			state = 1;
		}
	}
	else {
		if(intensity < th_l) {
			Set_USC(1);
			state = 0;
		}
	}
}

void Set_Hall_Power(uint8_t b) {
	if(b) {
		HAL_GPIO_WritePin(H_EN_GPIO_Port, H_EN_Pin, GPIO_PIN_SET);
	}
	else {
		HAL_GPIO_WritePin(H_EN_GPIO_Port, H_EN_Pin, GPIO_PIN_RESET);
	}
}

GPIO_PinState Read_Button() {
	return HAL_GPIO_ReadPin(BUTTON_GPIO_Port, BUTTON_Pin);
}

GPIO_PinState Read_Hall() {
	return HAL_GPIO_ReadPin(H_SENSE_GPIO_Port, H_SENSE_Pin);
}

GPIO_PinState Read_VUSB() {
	return HAL_GPIO_ReadPin(VUSB_DIV_GPIO_Port, VUSB_DIV_Pin);
}

void Standby_Mode() {
	__HAL_PWR_CLEAR_FLAG(PWR_FLAG_WUF);
	Set_Hall_Power(0);

//	HAL_DBGMCU_EnableDBGStandbyMode();

	HAL_PWR_EnableWakeUpPin(PWR_WAKEUP_PIN1_HIGH);
	HAL_PWR_EnableWakeUpPin(PWR_WAKEUP_PIN4_HIGH);
	HAL_PWR_EnterSTANDBYMode();
}
