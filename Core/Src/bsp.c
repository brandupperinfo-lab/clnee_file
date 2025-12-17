#include "bsp.h"
#include "tim.h"
#include "gpio.h"

int32_t usc_underload_counter = 0;

extern uint16_t usc_freq;
extern float adc_voltages[];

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

/* EMC improvement: Soft-start reduces inrush current transients
 * that generate broadband EMI during initial power-up */
static uint8_t usc_soft_start_active = 0;
static uint16_t usc_soft_start_duty = 0;

void Set_USC(uint8_t b) {
	if(b) {
		MX_TIM1_Init();
		Set_USC_Freq(usc_freq);
		/* Start with reduced duty cycle for soft-start */
		usc_soft_start_duty = usc_freq >> 3;  /* Start at 12.5% duty */
		__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, usc_soft_start_duty);
		HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
		HAL_TIMEx_PWMN_Start(&htim1, TIM_CHANNEL_1);
		usc_soft_start_active = 1;
	}
	else {
		usc_soft_start_active = 0;
		HAL_TIMEx_PWMN_Stop(&htim1, TIM_CHANNEL_1);
		HAL_TIM_PWM_Stop(&htim1, TIM_CHANNEL_1);
	}
}

/* Call this periodically (e.g., every 1ms) to ramp up duty cycle */
void USC_Soft_Start_Update(void) {
	if (usc_soft_start_active) {
		uint16_t target_duty = usc_freq >> 1;  /* 50% duty target */
		if (usc_soft_start_duty < target_duty) {
			/* Gradual ramp: increase by ~2% per call */
			usc_soft_start_duty += (usc_freq >> 5) + 1;
			if (usc_soft_start_duty > target_duty) {
				usc_soft_start_duty = target_duty;
				usc_soft_start_active = 0;  /* Soft-start complete */
			}
			__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, usc_soft_start_duty);
		} else {
			usc_soft_start_active = 0;
		}
	}
}

void Set_Charge_Enable(uint8_t b) {
	HAL_GPIO_WritePin(CHRG_CTRL_GPIO_Port, CHRG_CTRL_Pin, b ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void Set_USC_Freq(uint16_t pv) {
	__HAL_TIM_SET_AUTORELOAD(&htim1, pv);
	__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, pv >> 1);
}

void Update_USC(float intensity) {
	const float th_h = 0.020;
	const float th_l = 0.008;
	static uint8_t state = 1;
	++usc_underload_counter;

	if(state == 0) {
		if(intensity > th_h) {
			Set_USC(0);
			state = 1;
			usc_underload_counter = 0;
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

float Get_Temperature() {
	adc_voltages[ADC_VAL_IDX_NTC];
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
	HAL_PWREx_EnablePullUpPullDownConfig();
	HAL_PWREx_EnableGPIOPullUp(PWR_GPIO_A, PWR_GPIO_BIT_3);

//	HAL_DBGMCU_EnableDBGStandbyMode();

	HAL_PWR_EnableWakeUpPin(PWR_WAKEUP_PIN1_HIGH);
	HAL_PWR_EnableWakeUpPin(PWR_WAKEUP_PIN4_HIGH);
	HAL_PWR_EnterSTANDBYMode();
}
