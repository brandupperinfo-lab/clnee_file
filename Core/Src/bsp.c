/*******************************************************************************
 * @file    bsp.c
 * @brief   Board Support Package (BSP) - 하드웨어 제어 함수 구현
 *
 * === 이 파일의 역할 ===
 * 이 파일은 하드웨어를 직접 제어하는 함수들을 구현합니다.
 * LED 밝기 조절, 센서 읽기, 모터 제어 등의 저수준 동작을 담당합니다.
 *
 * === 함수 호출 관계 ===
 * task.c (태스크) → bsp.c (하드웨어 제어) → HAL (하드웨어 추상화 계층)
 *
 * 예: Task_Cleaner()에서 Set_UV_C(1)을 호출하면
 *     bsp.c의 Set_UV_C()가 HAL_GPIO_WritePin()을 호출하여
 *     실제로 GPIO 핀을 HIGH로 설정합니다.
 ******************************************************************************/

#include "bsp.h"
#include "tim.h"
#include "gpio.h"

/*******************************************************************************
 * === 전역 변수 ===
 ******************************************************************************/

/*
 * usc_underload_counter: 초음파 언더로드(저부하) 카운터
 *
 * 초음파 진동자가 물에 닿지 않으면 전류가 낮아집니다.
 * 이 카운터는 저부하 상태가 얼마나 지속되었는지 추적합니다.
 * 너무 오래 저부하 상태면 진동자 보호를 위해 PWM을 조정합니다.
 */
int32_t usc_underload_counter = 0;

/*
 * extern 변수: 다른 파일에 정의된 변수 참조
 * usc_freq: 현재 초음파 주파수 (task.c에서 정의)
 * adc_voltages: ADC 측정 전압 배열 (main.c에서 정의)
 */
extern uint16_t usc_freq;
extern float adc_voltages[];

/*******************************************************************************
 * === LED 제어 함수 ===
 ******************************************************************************/

/**
 * @brief  상태 표시 LED 밝기 설정
 * @param  brightness: LED 밝기 (0~999)
 *
 * === PWM으로 LED 밝기 조절하는 원리 ===
 *
 * PWM(Pulse Width Modulation)은 신호를 빠르게 켜고 끄는 기술입니다.
 *
 * 예: 1ms 주기에서
 *     - brightness=500이면 0.5ms 켜고 0.5ms 끔 → 50% 밝기
 *     - brightness=999이면 거의 항상 켜짐 → 100% 밝기
 *     - brightness=100이면 0.1ms만 켜짐 → 10% 밝기
 *
 * 사람의 눈은 빠른 깜빡임을 인식하지 못하므로
 * 밝기가 부드럽게 조절되는 것처럼 보입니다.
 *
 * __HAL_TIM_SET_COMPARE(): 타이머의 비교 값을 설정
 * 비교 값이 크면 HIGH 시간이 길어져 LED가 밝아집니다.
 */
void Set_Stat_LED(uint16_t brightness) {
	__HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, brightness);
}

/**
 * @brief  충전 LED 밝기 설정
 * @param  brightness: LED 밝기 (0~999)
 */
void Set_Chrg_LED(uint16_t brightness) {
	__HAL_TIM_SET_COMPARE(&htim17, TIM_CHANNEL_1, brightness);
}

/**
 * @brief  UV-C LED 켜기/끄기
 * @param  b: 1 = 켜기, 0 = 끄기
 *
 * === GPIO 제어 설명 ===
 *
 * HAL_GPIO_WritePin(): GPIO 핀의 출력 상태를 설정
 *
 * @param GPIO_Port: 포트 (GPIOA, GPIOB 등)
 * @param GPIO_Pin: 핀 번호
 * @param PinState: GPIO_PIN_SET(HIGH) 또는 GPIO_PIN_RESET(LOW)
 *
 * 삼항 연산자 (? :) 설명:
 * b ? GPIO_PIN_SET : GPIO_PIN_RESET
 * → "b가 참이면 GPIO_PIN_SET, 거짓이면 GPIO_PIN_RESET"
 */
void Set_UV_C(uint8_t b) {
	HAL_GPIO_WritePin(UV_EN_GPIO_Port, UV_EN_Pin, b ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

/**
 * @brief  UV 표시 LED 밝기 설정
 * @param  brightness: LED 밝기 (0~999)
 */
void Set_UV_IND(uint16_t brightness) {
	__HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, brightness);
}

/*******************************************************************************
 * === 초음파 클리너(USC) 제어 함수 ===
 ******************************************************************************/

/**
 * @brief  초음파 클리너 켜기/끄기
 * @param  b: 1 = 켜기, 0 = 끄기
 *
 * === 초음파 진동자 구동 원리 ===
 *
 * 초음파 진동자는 피에조 소자로, 교류(AC) 신호로 구동됩니다.
 * H-브리지 회로를 사용하여 DC 전원을 AC 신호로 변환합니다.
 *
 * H-브리지 동작:
 * ┌────┬────┬────┐
 * │    │ PH │ PL │
 * ├────┼────┼────┤
 * │ T1 │ ON │OFF │ → 전류가 +방향으로 흐름
 * │ T2 │OFF │ ON │ → 전류가 -방향으로 흐름
 * └────┴────┴────┘
 *
 * PH와 PL이 번갈아 켜지면서 진동자에 AC 신호가 공급됩니다.
 * TIM1은 상보 PWM(Complementary PWM)을 생성하여 이를 자동으로 처리합니다.
 *
 * HAL_TIM_PWM_Start(): 일반 PWM 출력 시작
 * HAL_TIMEx_PWMN_Start(): 상보(반전) PWM 출력 시작 (N = Negative)
 */
void Set_USC(uint8_t b) {
	if(b) {
		/* 초음파 켜기 */
		MX_TIM1_Init();                            /* TIM1 재초기화 */
		Set_USC_Freq(usc_freq);                    /* 주파수 설정 */
		HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);  /* PH (하이사이드) PWM 시작 */
		HAL_TIMEx_PWMN_Start(&htim1, TIM_CHANNEL_1); /* PL (로우사이드) PWM 시작 */
	}
	else {
		/* 초음파 끄기 */
		HAL_TIMEx_PWMN_Stop(&htim1, TIM_CHANNEL_1); /* PL PWM 정지 */
		HAL_TIM_PWM_Stop(&htim1, TIM_CHANNEL_1);    /* PH PWM 정지 */
	}
}

/**
 * @brief  충전 활성화/비활성화
 * @param  b: 1 = 충전 활성화, 0 = 충전 비활성화
 *
 * === 왜 충전을 비활성화하나요? ===
 *
 * 초음파 모터는 많은 전류를 소비합니다.
 * 동시에 배터리 충전도 하면 전원이 불안정해질 수 있습니다.
 * 따라서 초음파 사용 중에는 충전을 비활성화합니다.
 */
void Set_Charge_Enable(uint8_t b) {
	HAL_GPIO_WritePin(CHRG_CTRL_GPIO_Port, CHRG_CTRL_Pin, b ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

/**
 * @brief  초음파 클리너 주파수 설정
 * @param  pv: 프리로드 값 (타이머 주기)
 *
 * === 주파수 계산 ===
 *
 * 타이머 클럭: 16MHz
 * 프리스케일러: 1 (분주 없음)
 *
 * PWM 주파수 = 타이머클럭 / (프리스케일러 × 프리로드값)
 *           = 16,000,000 / (1 × pv)
 *
 * 예: pv = 400 → 주파수 = 40,000Hz = 40kHz
 *
 * __HAL_TIM_SET_AUTORELOAD(): 자동 재로드 값(ARR) 설정
 * __HAL_TIM_SET_COMPARE(): 비교 값(CCR) 설정 (듀티 사이클)
 *
 * pv >> 1: pv를 2로 나눔 (비트 시프트)
 * → 듀티 사이클 50%로 설정
 */
void Set_USC_Freq(uint16_t pv) {
	__HAL_TIM_SET_AUTORELOAD(&htim1, pv);         /* 주기 설정 */
	__HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, pv >> 1); /* 듀티 50% */
}

/**
 * @brief  초음파 출력 자동 조정 (히스테리시스 제어)
 * @param  intensity: 전류 센서 값 (A)
 *
 * === 히스테리시스(Hysteresis) 제어란? ===
 *
 * 단순히 임계값 하나로 켜고 끄면 경계 근처에서
 * 출력이 빠르게 켜졌다 꺼졌다 합니다 (채터링).
 *
 * 히스테리시스는 켜는 임계값(th_h)과 끄는 임계값(th_l)을
 * 다르게 설정하여 이 문제를 해결합니다.
 *
 * 예:
 * - 전류가 0.020A 이상이면 PWM 끄기
 * - 전류가 0.008A 이하이면 PWM 켜기
 * - 0.008~0.020A 사이에서는 현재 상태 유지
 *
 * 이렇게 하면 출력이 안정적으로 유지됩니다.
 *
 *           th_l          th_h
 *     ───────┼────────────┼───────
 *            │  유지 구간  │
 *     꺼짐 ← │            │ → 켜짐
 */
void Update_USC(float intensity) {
	const float th_h = 0.020;  /* 상위 임계값: 이 이상이면 PWM 끄기 */
	const float th_l = 0.008;  /* 하위 임계값: 이 이하이면 PWM 켜기 */
	static uint8_t state = 1;  /* static: 함수 호출 간에 값 유지 */
	++usc_underload_counter;   /* 저부하 카운터 증가 */

	if(state == 0) {
		/* 현재 PWM이 꺼진 상태 */
		if(intensity > th_h) {
			Set_USC(0);        /* PWM 끄기 */
			state = 1;
			usc_underload_counter = 0;  /* 카운터 리셋 */
		}
	}
	else {
		/* 현재 PWM이 켜진 상태 */
		if(intensity < th_l) {
			Set_USC(1);        /* PWM 켜기 */
			state = 0;
		}
	}
}

/*******************************************************************************
 * === 센서 제어 함수 ===
 ******************************************************************************/

/**
 * @brief  Hall 센서 전원 켜기/끄기
 * @param  b: 1 = 전원 켜기, 0 = 전원 끄기
 *
 * === Hall 센서 전원 제어 이유 ===
 *
 * Hall 센서는 항상 전류를 소비합니다 (수 mA).
 * 배터리 수명을 늘리기 위해 필요할 때만 전원을 공급합니다.
 * 대기 모드 전에는 반드시 전원을 꺼야 합니다.
 */
void Set_Hall_Power(uint8_t b) {
	if(b) {
		HAL_GPIO_WritePin(H_EN_GPIO_Port, H_EN_Pin, GPIO_PIN_SET);
	}
	else {
		HAL_GPIO_WritePin(H_EN_GPIO_Port, H_EN_Pin, GPIO_PIN_RESET);
	}
}

/**
 * @brief  NTC 온도 읽기
 * @return NTC 전압 값
 *
 * 참고: 현재 구현은 전압만 반환합니다.
 * 실제 온도로 변환하려면 NTC_TO_TEMP() 매크로를 사용하세요.
 */
float Get_Temperature() {
	adc_voltages[ADC_VAL_IDX_NTC];  /* 경고: 이 줄은 값을 반환하지 않음 (버그) */
	/* 올바른 코드: return adc_voltages[ADC_VAL_IDX_NTC]; */
}

/*******************************************************************************
 * === 입력 읽기 함수 ===
 ******************************************************************************/

/**
 * @brief  버튼 상태 읽기
 * @return GPIO_PIN_SET = 눌림, GPIO_PIN_RESET = 안눌림
 *
 * HAL_GPIO_ReadPin(): GPIO 핀의 입력 상태를 읽음
 * 풀다운 저항이 설정되어 있어 버튼을 누르면 HIGH가 됩니다.
 */
GPIO_PinState Read_Button() {
	return HAL_GPIO_ReadPin(BUTTON_GPIO_Port, BUTTON_Pin);
}

/**
 * @brief  Hall 센서 상태 읽기
 * @return GPIO_PIN_SET = 자석 감지됨 (덮개 닫힘)
 *         GPIO_PIN_RESET = 자석 없음 (덮개 열림)
 */
GPIO_PinState Read_Hall() {
	return HAL_GPIO_ReadPin(H_SENSE_GPIO_Port, H_SENSE_Pin);
}

/**
 * @brief  USB 연결 상태 읽기
 * @return GPIO_PIN_SET = USB 연결됨
 *         GPIO_PIN_RESET = USB 연결 안됨
 */
GPIO_PinState Read_VUSB() {
	return HAL_GPIO_ReadPin(VUSB_DIV_GPIO_Port, VUSB_DIV_Pin);
}

/*******************************************************************************
 * === 전원 관리 함수 ===
 ******************************************************************************/

/**
 * @brief  대기 모드(Standby) 진입
 *
 * === 대기 모드란? ===
 *
 * STM32는 여러 저전력 모드를 제공합니다:
 *
 * 1. Sleep 모드: CPU만 정지, 주변장치 동작, ~수 mA
 * 2. Stop 모드: 대부분 정지, RAM 유지, ~수십 μA
 * 3. Standby 모드: 거의 모든 것 정지, RAM 소실, ~1μA
 *
 * Standby 모드는 가장 전력 소비가 낮지만,
 * 깨어나면 리셋처럼 처음부터 다시 시작합니다.
 *
 * === 깨우기(Wakeup) 조건 ===
 *
 * Standby 모드에서 깨어날 수 있는 조건:
 * - WKUP 핀에 상승 에지 (버튼, USB)
 * - RTC 알람
 * - NRST 핀 (리셋)
 *
 * 이 코드에서는:
 * - WAKEUP_PIN1 (PA0): 버튼
 * - WAKEUP_PIN4 (PA2): USB 전원
 */
void Standby_Mode() {
	/*
	 * 이전 깨우기 플래그 지우기
	 * 이전 깨우기 이벤트의 플래그가 남아있으면
	 * 대기 모드 진입 즉시 깨어날 수 있습니다.
	 */
	__HAL_PWR_CLEAR_FLAG(PWR_FLAG_WUF);

	/*
	 * Hall 센서 전원 끄기
	 * 대기 모드에서는 불필요한 전원 소비를 최소화해야 합니다.
	 */
	Set_Hall_Power(0);

	/*
	 * 풀업/풀다운 저항 설정 활성화
	 * 대기 모드에서 핀이 플로팅(떠있는) 상태가 되면
	 * 노이즈로 인해 전류가 소비될 수 있습니다.
	 * 풀업 저항을 설정하여 핀 상태를 안정화합니다.
	 */
	HAL_PWREx_EnablePullUpPullDownConfig();
	HAL_PWREx_EnableGPIOPullUp(PWR_GPIO_A, PWR_GPIO_BIT_3);  /* PA3에 풀업 */

	/*
	 * 깨우기 핀 활성화
	 * _HIGH: 핀이 HIGH가 되면 깨어남
	 * WAKEUP_PIN1 (PA0): 버튼을 누르면 HIGH
	 * WAKEUP_PIN4 (PA2): USB 연결되면 HIGH
	 */
	HAL_PWR_EnableWakeUpPin(PWR_WAKEUP_PIN1_HIGH);
	HAL_PWR_EnableWakeUpPin(PWR_WAKEUP_PIN4_HIGH);

	/*
	 * 대기 모드 진입
	 * 이 함수 호출 후 MCU는 거의 모든 것을 끄고 대기합니다.
	 * 깨어나면 이 다음 코드가 실행되지 않고 리셋됩니다.
	 */
	HAL_PWR_EnterSTANDBYMode();
}
