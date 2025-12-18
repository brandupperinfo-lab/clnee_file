/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    tim.c
  * @brief   타이머(Timer) 설정 및 초기화 파일
  *
  * ============================================================================
  *                              이 파일의 역할
  * ============================================================================
  *
  * 이 파일은 4개의 타이머를 설정하고 초기화합니다:
  *
  * 【TIM1 - 초음파 세척기 구동】
  * 목적: 피에조 트랜스듀서를 구동하여 초음파 발생
  * 주파수: 약 40kHz (PRELOAD_VALUE로 결정)
  * 출력: PA7(하이사이드), PA8(로우사이드) - H-bridge 상보 출력
  *
  * 【TIM3 - LED 표시】
  * 목적: 상태 LED와 UV LED의 밝기 제어
  * 주파수: 16kHz (Period=1000, 클럭 16MHz)
  * 출력: PA6(상태 LED), PB5(UV LED)
  *
  * 【TIM14 - 시스템 타이머】
  * 목적: 10ms마다 인터럽트 발생
  * 용도: 버튼 스캔, Task 업데이트 타이밍
  * 인터럽트: TIM14_IRQHandler에서 처리
  *
  * 【TIM17 - 충전 LED】
  * 목적: 충전 상태 LED 밝기 제어
  * 주파수: 16kHz
  * 출력: PB9(충전 LED)
  *
  * ============================================================================
  *                              타이머 설정 계산
  * ============================================================================
  *
  * 타이머 주파수 계산:
  *
  *   타이머 주파수 = 시스템클럭 / ((Prescaler+1) × (Period+1))
  *
  * 예시 1: TIM14 (10ms 인터럽트)
  *   - 시스템클럭: 16MHz
  *   - Prescaler: 16-1 = 15
  *   - Period: 10000-1 = 9999
  *   - 주파수 = 16MHz / (16 × 10000) = 100Hz → 주기 = 10ms ✓
  *
  * 예시 2: TIM1 (40kHz PWM)
  *   - 시스템클럭: 16MHz
  *   - Prescaler: 0 (분주 없음)
  *   - Period: PRELOAD_VALUE-1 = 399 (PRELOAD_VALUE=400일 때)
  *   - 주파수 = 16MHz / (1 × 400) = 40kHz ✓
  *
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2023 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "tim.h"

/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/* ============================================================================
 *                              타이머 핸들 선언
 * ============================================================================ */

TIM_HandleTypeDef htim1;   /* 초음파 세척기 구동용 (H-bridge PWM) */
TIM_HandleTypeDef htim3;   /* LED 표시용 (상태/UV LED PWM) */
TIM_HandleTypeDef htim14;  /* 10ms 주기 인터럽트용 */
TIM_HandleTypeDef htim17;  /* 충전 LED용 (PWM) */

/* ============================================================================
 *                          TIM1 초기화 (초음파 세척기)
 * ============================================================================
 *
 * TIM1은 고급 타이머(Advanced Timer)입니다.
 * 주요 특징: 상보 출력, 데드타임 삽입, 브레이크 기능
 *
 * 【H-bridge 동작 원리】
 *
 *     VCC ────┬────────┬──── VCC
 *            │        │
 *          [Q1]      [Q3]      ← 하이사이드 FET
 *            │        │
 *            ├──[압전]──┤        ← 피에조 트랜스듀서
 *            │        │
 *          [Q2]      [Q4]      ← 로우사이드 FET
 *            │        │
 *     GND ────┴────────┴──── GND
 *
 * 상보 출력으로 Q1/Q4와 Q2/Q3가 교대로 켜짐
 * → 피에조에 교류 전압 인가 → 초음파 발생
 *
 * 【데드타임의 중요성】
 *
 * 데드타임이 없으면:
 * Q1 켜짐 ━━━━┓
 * Q2 켜짐     ┃━━━━     ← 동시에 켜지는 순간 발생!
 *              ↑
 *         단락(쇼트) → FET 파손!
 *
 * 데드타임 삽입:
 * Q1 켜짐 ━━━━┃    ┃
 * Q2 켜짐     ┃━━━━┃    ← 데드타임 동안 둘 다 꺼짐
 *              ↑
 *          데드타임 (안전 구간)
 */
void MX_TIM1_Init(void)
{

  /* USER CODE BEGIN TIM1_Init 0 */

  /* USER CODE END TIM1_Init 0 */

  /* 설정용 임시 구조체들 */
  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};
  TIM_BreakDeadTimeConfigTypeDef sBreakDeadTimeConfig = {0};

  /* USER CODE BEGIN TIM1_Init 1 */

  /* USER CODE END TIM1_Init 1 */

  /* -------------------------------------------------------------------------
   * TIM1 기본 설정
   * ------------------------------------------------------------------------- */
  htim1.Instance = TIM1;

  /* 프리스케일러: 0 (분주 없음, 클럭 그대로 사용)
   * 16MHz 클럭을 그대로 타이머에 공급 */
  htim1.Init.Prescaler = 0;

  /* 카운터 모드: 업 카운트 (0 → Period까지 증가) */
  htim1.Init.CounterMode = TIM_COUNTERMODE_UP;

  /* 주기(Period): PRELOAD_VALUE - 1
   * PRELOAD_VALUE=400이면 → 16MHz / 400 = 40kHz
   * 초음파 세척에 적합한 주파수 */
  htim1.Init.Period = PRELOAD_VALUE - 1;

  /* 클럭 분주: 없음 */
  htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;

  /* 반복 카운터: 0 (매 주기마다 이벤트 발생) */
  htim1.Init.RepetitionCounter = 0;

  /* 오토리로드 프리로드: 비활성화
   * 활성화하면 Period 변경이 다음 주기부터 적용됨 */
  htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

  /* 타이머 기본 초기화 */
  if (HAL_TIM_Base_Init(&htim1) != HAL_OK)
  {
    Error_Handler();
  }

  /* 클럭 소스: 내부 클럭 */
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim1, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /* PWM 모드 초기화 */
  if (HAL_TIM_PWM_Init(&htim1) != HAL_OK)
  {
    Error_Handler();
  }

  /* 마스터 모드 설정 (다른 타이머와 동기화용, 여기서는 사용 안 함) */
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterOutputTrigger2 = TIM_TRGO2_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim1, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /* -------------------------------------------------------------------------
   * PWM 채널 1 설정 (CH1: PA8, CH1N: PA7)
   * ------------------------------------------------------------------------- */

  /* PWM 모드 1: 카운터 < CCR이면 HIGH, 그 외 LOW */
  sConfigOC.OCMode = TIM_OCMODE_PWM1;

  /* Pulse(CCR): 듀티 사이클 50% (Period/2)
   * 초음파 세척기는 50% 듀티가 최적 */
  sConfigOC.Pulse = (PRELOAD_VALUE / 2) - 1;

  /* 출력 극성: 둘 다 HIGH 활성화
   * CH1(PA8): 하이사이드 FET
   * CH1N(PA7): 로우사이드 FET (상보 출력) */
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCNPolarity = TIM_OCNPOLARITY_HIGH;

  /* 고속 모드: 비활성화 */
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;

  /* 아이들 상태: 둘 다 RESET (LOW)
   * 타이머가 정지했을 때 출력 상태 */
  sConfigOC.OCIdleState = TIM_OCIDLESTATE_RESET;
  sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;

  if (HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }

  /* -------------------------------------------------------------------------
   * 브레이크 및 데드타임 설정
   * -------------------------------------------------------------------------
   * 브레이크: 비상 정지 기능 (여기서는 비활성화)
   * 데드타임: 상보 출력 사이의 안전 간격
   */
  sBreakDeadTimeConfig.OffStateRunMode = TIM_OSSR_DISABLE;
  sBreakDeadTimeConfig.OffStateIDLEMode = TIM_OSSI_DISABLE;
  sBreakDeadTimeConfig.LockLevel = TIM_LOCKLEVEL_OFF;

  /* 데드타임: 1 (약 62.5ns @ 16MHz)
   * FET 스위칭 시 동시 도통 방지 */
  sBreakDeadTimeConfig.DeadTime = 1;

  /* 브레이크 기능: 비활성화 (외부 비상정지 신호 없음) */
  sBreakDeadTimeConfig.BreakState = TIM_BREAK_DISABLE;
  sBreakDeadTimeConfig.BreakPolarity = TIM_BREAKPOLARITY_HIGH;
  sBreakDeadTimeConfig.BreakFilter = 0;
  sBreakDeadTimeConfig.BreakAFMode = TIM_BREAK_AFMODE_INPUT;
  sBreakDeadTimeConfig.Break2State = TIM_BREAK2_DISABLE;
  sBreakDeadTimeConfig.Break2Polarity = TIM_BREAK2POLARITY_HIGH;
  sBreakDeadTimeConfig.Break2Filter = 0;
  sBreakDeadTimeConfig.Break2AFMode = TIM_BREAK_AFMODE_INPUT;
  sBreakDeadTimeConfig.AutomaticOutput = TIM_AUTOMATICOUTPUT_DISABLE;

  if (HAL_TIMEx_ConfigBreakDeadTime(&htim1, &sBreakDeadTimeConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM1_Init 2 */

  /* USER CODE END TIM1_Init 2 */

  /* PWM 출력용 GPIO 핀 설정 */
  HAL_TIM_MspPostInit(&htim1);

}

/* ============================================================================
 *                          TIM3 초기화 (LED 표시)
 * ============================================================================
 *
 * 상태 LED와 UV LED의 밝기를 PWM으로 제어합니다.
 *
 * 채널 1 (PA6): 상태 표시 LED - 극성 HIGH
 * 채널 2 (PB5): UV 표시 LED - 극성 LOW (반전)
 *
 * 주파수: 16MHz / 1000 = 16kHz (눈에 보이지 않는 깜빡임)
 */
void MX_TIM3_Init(void)
{

  /* USER CODE BEGIN TIM3_Init 0 */

  /* USER CODE END TIM3_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM3_Init 1 */

  /* USER CODE END TIM3_Init 1 */

  htim3.Instance = TIM3;

  /* 프리스케일러: 0 (16MHz 그대로) */
  htim3.Init.Prescaler = 0;

  htim3.Init.CounterMode = TIM_COUNTERMODE_UP;

  /* Period: 1000-1 → CCR 값 0~999로 밝기 0~100% 조절
   * 주파수: 16MHz / 1000 = 16kHz */
  htim3.Init.Period = 1000-1;

  htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

  if (HAL_TIM_Base_Init(&htim3) != HAL_OK)
  {
    Error_Handler();
  }

  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim3, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }

  if (HAL_TIM_PWM_Init(&htim3) != HAL_OK)
  {
    Error_Handler();
  }

  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /* -------------------------------------------------------------------------
   * 채널 1 설정: 상태 LED (PA6)
   * ------------------------------------------------------------------------- */
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;  /* 초기값 0 (꺼짐) */
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;  /* HIGH 극성: CCR 커지면 밝아짐 */
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }

  /* -------------------------------------------------------------------------
   * 채널 2 설정: UV LED (PB5)
   * ------------------------------------------------------------------------- */
  sConfigOC.OCPolarity = TIM_OCPOLARITY_LOW;  /* LOW 극성: CCR 커지면 어두워짐 (반전) */
  if (HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM3_Init 2 */

  /* USER CODE END TIM3_Init 2 */

  /* PWM 출력용 GPIO 핀 설정 */
  HAL_TIM_MspPostInit(&htim3);

}

/* ============================================================================
 *                       TIM14 초기화 (10ms 인터럽트)
 * ============================================================================
 *
 * 시스템의 "심장박동" 역할을 합니다.
 * 10ms마다 인터럽트를 발생시켜 주기적인 작업을 처리합니다.
 *
 * 【인터럽트에서 하는 일】
 * 1. ACIO_Update() 호출 → 버튼 입력 처리
 * 2. next_tick = 1 설정 → 메인 루프에 알림
 *
 * 계산:
 * 16MHz / (16 × 10000) = 100Hz → 10ms 주기
 */
void MX_TIM14_Init(void)
{

  /* USER CODE BEGIN TIM14_Init 0 */

  /* USER CODE END TIM14_Init 0 */

  /* USER CODE BEGIN TIM14_Init 1 */

  /* USER CODE END TIM14_Init 1 */

  htim14.Instance = TIM14;

  /* 프리스케일러: 16-1 = 15
   * 16MHz / 16 = 1MHz (1μs마다 카운트) */
  htim14.Init.Prescaler = 16-1;

  htim14.Init.CounterMode = TIM_COUNTERMODE_UP;

  /* Period: 10000-1 = 9999
   * 10000 카운트 × 1μs = 10ms */
  htim14.Init.Period = 10000 - 1;

  htim14.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim14.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

  if (HAL_TIM_Base_Init(&htim14) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM14_Init 2 */

  /* USER CODE END TIM14_Init 2 */

}

/* ============================================================================
 *                         TIM17 초기화 (충전 LED)
 * ============================================================================
 *
 * 충전 상태 LED (PB9)의 밝기를 PWM으로 제어합니다.
 *
 * 충전 상태에 따른 LED 동작:
 * - 충전 중: 깜빡임 (밝기 0 ↔ 밝기 max)
 * - 충전 완료: 계속 켜짐
 * - 방전 중: 꺼짐
 */
void MX_TIM17_Init(void)
{

  /* USER CODE BEGIN TIM17_Init 0 */

  /* USER CODE END TIM17_Init 0 */

  TIM_OC_InitTypeDef sConfigOC = {0};
  TIM_BreakDeadTimeConfigTypeDef sBreakDeadTimeConfig = {0};

  /* USER CODE BEGIN TIM17_Init 1 */

  /* USER CODE END TIM17_Init 1 */

  htim17.Instance = TIM17;

  /* 프리스케일러: 0 (16MHz 그대로) */
  htim17.Init.Prescaler = 0;

  htim17.Init.CounterMode = TIM_COUNTERMODE_UP;

  /* Period: 1000-1 → 16kHz PWM */
  htim17.Init.Period = 1000-1;

  htim17.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim17.Init.RepetitionCounter = 0;
  htim17.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;

  if (HAL_TIM_Base_Init(&htim17) != HAL_OK)
  {
    Error_Handler();
  }

  if (HAL_TIM_PWM_Init(&htim17) != HAL_OK)
  {
    Error_Handler();
  }

  /* PWM 채널 설정 */
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;  /* 초기값 0 (꺼짐) */
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCNPolarity = TIM_OCNPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  sConfigOC.OCIdleState = TIM_OCIDLESTATE_RESET;
  sConfigOC.OCNIdleState = TIM_OCNIDLESTATE_RESET;

  if (HAL_TIM_PWM_ConfigChannel(&htim17, &sConfigOC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }

  /* 브레이크/데드타임: 사용 안 함 (단일 출력이므로) */
  sBreakDeadTimeConfig.OffStateRunMode = TIM_OSSR_DISABLE;
  sBreakDeadTimeConfig.OffStateIDLEMode = TIM_OSSI_DISABLE;
  sBreakDeadTimeConfig.LockLevel = TIM_LOCKLEVEL_OFF;
  sBreakDeadTimeConfig.DeadTime = 0;
  sBreakDeadTimeConfig.BreakState = TIM_BREAK_DISABLE;
  sBreakDeadTimeConfig.BreakPolarity = TIM_BREAKPOLARITY_HIGH;
  sBreakDeadTimeConfig.BreakFilter = 0;
  sBreakDeadTimeConfig.AutomaticOutput = TIM_AUTOMATICOUTPUT_DISABLE;

  if (HAL_TIMEx_ConfigBreakDeadTime(&htim17, &sBreakDeadTimeConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM17_Init 2 */

  /* USER CODE END TIM17_Init 2 */

  /* PWM 출력용 GPIO 핀 설정 */
  HAL_TIM_MspPostInit(&htim17);

}

/* ============================================================================
 *                       타이머 MSP 초기화 (클럭 및 인터럽트)
 * ============================================================================
 *
 * HAL_TIM_Base_Init() 내부에서 자동 호출됩니다.
 * 타이머 클럭을 활성화하고 필요한 경우 인터럽트를 설정합니다.
 */
void HAL_TIM_Base_MspInit(TIM_HandleTypeDef* tim_baseHandle)
{

  if(tim_baseHandle->Instance==TIM1)
  {
  /* USER CODE BEGIN TIM1_MspInit 0 */

  /* USER CODE END TIM1_MspInit 0 */
    /* TIM1 클럭 활성화 */
    __HAL_RCC_TIM1_CLK_ENABLE();
  /* USER CODE BEGIN TIM1_MspInit 1 */

  /* USER CODE END TIM1_MspInit 1 */
  }
  else if(tim_baseHandle->Instance==TIM3)
  {
  /* USER CODE BEGIN TIM3_MspInit 0 */

  /* USER CODE END TIM3_MspInit 0 */
    /* TIM3 클럭 활성화 */
    __HAL_RCC_TIM3_CLK_ENABLE();
  /* USER CODE BEGIN TIM3_MspInit 1 */

  /* USER CODE END TIM3_MspInit 1 */
  }
  else if(tim_baseHandle->Instance==TIM14)
  {
  /* USER CODE BEGIN TIM14_MspInit 0 */

  /* USER CODE END TIM14_MspInit 0 */
    /* TIM14 클럭 활성화 */
    __HAL_RCC_TIM14_CLK_ENABLE();

    /* TIM14 인터럽트 설정
     * - 우선순위 0 (가장 높음)
     * - 10ms마다 TIM14_IRQHandler() 호출됨 */
    HAL_NVIC_SetPriority(TIM14_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(TIM14_IRQn);
  /* USER CODE BEGIN TIM14_MspInit 1 */

  /* USER CODE END TIM14_MspInit 1 */
  }
  else if(tim_baseHandle->Instance==TIM17)
  {
  /* USER CODE BEGIN TIM17_MspInit 0 */

  /* USER CODE END TIM17_MspInit 0 */
    /* TIM17 클럭 활성화 */
    __HAL_RCC_TIM17_CLK_ENABLE();
  /* USER CODE BEGIN TIM17_MspInit 1 */

  /* USER CODE END TIM17_MspInit 1 */
  }
}

/* ============================================================================
 *                       타이머 GPIO 후처리 초기화
 * ============================================================================
 *
 * PWM 출력용 GPIO 핀을 설정합니다.
 * 타이머 초기화 후 별도로 호출됩니다.
 *
 * 왜 분리되어 있나?
 * - HAL_TIM_Base_Init()은 타이머 자체만 초기화
 * - GPIO는 애플리케이션마다 다를 수 있으므로 별도 처리
 */
void HAL_TIM_MspPostInit(TIM_HandleTypeDef* timHandle)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(timHandle->Instance==TIM1)
  {
  /* USER CODE BEGIN TIM1_MspPostInit 0 */

  /* USER CODE END TIM1_MspPostInit 0 */
    __HAL_RCC_GPIOA_CLK_ENABLE();

    /* TIM1 PWM 출력 핀 설정
     * PA7: TIM1_CH1N (로우사이드 FET, PL)
     * PA8: TIM1_CH1 (하이사이드 FET, PH)
     */
    GPIO_InitStruct.Pin = PL_Pin|PH_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;       /* 대체 기능 푸시풀 출력 */
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.Alternate = GPIO_AF2_TIM1;    /* TIM1 대체 기능 */
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* USER CODE BEGIN TIM1_MspPostInit 1 */

  /* USER CODE END TIM1_MspPostInit 1 */
  }
  else if(timHandle->Instance==TIM3)
  {
  /* USER CODE BEGIN TIM3_MspPostInit 0 */

  /* USER CODE END TIM3_MspPostInit 0 */

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    /* TIM3 PWM 출력 핀 설정
     * PA6: TIM3_CH1 (상태 표시 LED, STAT_IND)
     */
    GPIO_InitStruct.Pin = STAT_IND_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.Alternate = GPIO_AF1_TIM3;
    HAL_GPIO_Init(STAT_IND_GPIO_Port, &GPIO_InitStruct);

    /* PB5: TIM3_CH2 (UV 표시 LED, UV_IND) */
    GPIO_InitStruct.Pin = UV_IND_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.Alternate = GPIO_AF1_TIM3;
    HAL_GPIO_Init(UV_IND_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN TIM3_MspPostInit 1 */

  /* USER CODE END TIM3_MspPostInit 1 */
  }
  else if(timHandle->Instance==TIM17)
  {
  /* USER CODE BEGIN TIM17_MspPostInit 0 */

  /* USER CODE END TIM17_MspPostInit 0 */

    __HAL_RCC_GPIOB_CLK_ENABLE();

    /* TIM17 PWM 출력 핀 설정
     * PB9: TIM17_CH1 (충전 LED, CHRG_LED)
     */
    GPIO_InitStruct.Pin = CHRG_LED_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    GPIO_InitStruct.Alternate = GPIO_AF2_TIM17;
    HAL_GPIO_Init(CHRG_LED_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN TIM17_MspPostInit 1 */

  /* USER CODE END TIM17_MspPostInit 1 */
  }

}

/* ============================================================================
 *                          타이머 MSP 해제
 * ============================================================================
 *
 * 타이머를 비활성화할 때 호출됩니다.
 * 클럭을 끄고 인터럽트를 비활성화합니다.
 */
void HAL_TIM_Base_MspDeInit(TIM_HandleTypeDef* tim_baseHandle)
{

  if(tim_baseHandle->Instance==TIM1)
  {
  /* USER CODE BEGIN TIM1_MspDeInit 0 */

  /* USER CODE END TIM1_MspDeInit 0 */
    /* TIM1 클럭 비활성화 */
    __HAL_RCC_TIM1_CLK_DISABLE();
  /* USER CODE BEGIN TIM1_MspDeInit 1 */

  /* USER CODE END TIM1_MspDeInit 1 */
  }
  else if(tim_baseHandle->Instance==TIM3)
  {
  /* USER CODE BEGIN TIM3_MspDeInit 0 */

  /* USER CODE END TIM3_MspDeInit 0 */
    /* TIM3 클럭 비활성화 */
    __HAL_RCC_TIM3_CLK_DISABLE();
  /* USER CODE BEGIN TIM3_MspDeInit 1 */

  /* USER CODE END TIM3_MspDeInit 1 */
  }
  else if(tim_baseHandle->Instance==TIM14)
  {
  /* USER CODE BEGIN TIM14_MspDeInit 0 */

  /* USER CODE END TIM14_MspDeInit 0 */
    /* TIM14 클럭 비활성화 */
    __HAL_RCC_TIM14_CLK_DISABLE();

    /* TIM14 인터럽트 비활성화 */
    HAL_NVIC_DisableIRQ(TIM14_IRQn);
  /* USER CODE BEGIN TIM14_MspDeInit 1 */

  /* USER CODE END TIM14_MspDeInit 1 */
  }
  else if(tim_baseHandle->Instance==TIM17)
  {
  /* USER CODE BEGIN TIM17_MspDeInit 0 */

  /* USER CODE END TIM17_MspDeInit 0 */
    /* TIM17 클럭 비활성화 */
    __HAL_RCC_TIM17_CLK_DISABLE();
  /* USER CODE BEGIN TIM17_MspDeInit 1 */

  /* USER CODE END TIM17_MspDeInit 1 */
  }
}

/* USER CODE BEGIN 1 */

/* USER CODE END 1 */
