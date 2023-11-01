#pragma once

#include "main.h"
#include "tim.h"

#define ADC_VAL_IDX_VREF 0
#define ADC_VAL_IDX_VBAT_DIV 1
#define ADC_VAL_IDX_ISENSE 2

void Set_Stat_LED(uint16_t brightness);
void Set_Chrg_LED(uint16_t brightness);
void Set_UV_C(uint8_t b);
void Set_UV_IND(uint16_t brightness);
void Set_USC(uint8_t b);
void Update_USC(uint16_t intensity);
void Set_Hall_Power(uint8_t b);
GPIO_PinState Read_Button();
GPIO_PinState Read_Hall();
GPIO_PinState Read_VUSB();

void Standby_Mode();
