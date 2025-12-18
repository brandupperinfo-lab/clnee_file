/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    gpio.c
  * @brief   GPIO(범용 입출력) 설정 및 초기화 파일
  *
  * ============================================================================
  *                              이 파일의 역할
  * ============================================================================
  *
  * 이 파일은 MCU의 GPIO 핀들을 초기화합니다.
  * 각 핀이 입력인지 출력인지, 어떤 설정을 사용할지 결정합니다.
  *
  * 【이 프로젝트의 GPIO 핀 맵】
  *
  * ┌─────────────────────────────────────────────────────────────┐
  * │                     STM32G030F6P6 핀 배치                    │
  * ├──────────┬────────┬──────────────────────────────────────────┤
  * │   핀     │ 이름   │ 용도                                     │
  * ├──────────┼────────┼──────────────────────────────────────────┤
  * │ PA0      │CHRG_ST │ 충전 IC 상태 입력 (풀업)                 │
  * │ PA1      │VUSB_DIV│ USB 전원 감지 입력                       │
  * │ PA3      │UV_EN   │ UV LED 활성화 출력                       │
  * │ PA4      │VBAT_DIV│ 배터리 전압 ADC                          │
  * │ PA5      │ISENSE  │ 전류 센서 ADC                            │
  * │ PA6      │STAT_IND│ 상태 LED PWM (TIM3_CH1)                  │
  * │ PA7      │PL      │ H-bridge 로우사이드 PWM (TIM1_CH1N)      │
  * │ PA8      │PH      │ H-bridge 하이사이드 PWM (TIM1_CH1)       │
  * │ PA11     │CHRG_CTL│ 충전 제어 출력 (오픈드레인)              │
  * │ PA12     │NTC     │ 온도 센서 ADC                            │
  * │ PB5      │UV_IND  │ UV 표시 LED PWM (TIM3_CH2)               │
  * │ PB7      │H_SENSE │ 홀 센서 입력 (뚜껑 감지, 풀다운)         │
  * │ PB8      │H_EN    │ H-bridge 활성화 출력                     │
  * │ PB9      │CHRG_LED│ 충전 LED PWM (TIM17_CH1)                 │
  * │ PC14     │BUTTON  │ 사용자 버튼 입력 (풀다운)                │
  * └──────────┴────────┴──────────────────────────────────────────┘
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
#include "gpio.h"

/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/*----------------------------------------------------------------------------*/
/* Configure GPIO                                                             */
/*----------------------------------------------------------------------------*/
/* USER CODE BEGIN 1 */

/* USER CODE END 1 */

/**
 * @brief GPIO 핀 초기화 함수
 *
 * 시스템에서 사용하는 모든 GPIO 핀의 모드, 풀업/풀다운, 속도를 설정합니다.
 * 이 함수는 main.c에서 가장 먼저 호출되는 초기화 함수 중 하나입니다.
 */
void MX_GPIO_Init(void)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* -------------------------------------------------------------------------
   * GPIO 포트 클럭 활성화
   * -------------------------------------------------------------------------
   * GPIO를 사용하려면 먼저 해당 포트의 클럭을 켜야 합니다.
   * 클럭이 꺼져 있으면 핀을 읽거나 쓸 수 없습니다.
   */
  __HAL_RCC_GPIOB_CLK_ENABLE();  /* GPIOB 클럭 활성화 */
  __HAL_RCC_GPIOC_CLK_ENABLE();  /* GPIOC 클럭 활성화 */
  __HAL_RCC_GPIOA_CLK_ENABLE();  /* GPIOA 클럭 활성화 */

  /* -------------------------------------------------------------------------
   * 출력 핀 초기값 설정
   * -------------------------------------------------------------------------
   * 출력 핀을 설정하기 전에 원하는 초기값을 먼저 설정합니다.
   * 이렇게 하면 핀이 활성화되는 순간 의도하지 않은 동작을 방지합니다.
   */

  /* H_EN (PB8): H-bridge 활성화 - 초기값 OFF (RESET)
   * H-bridge가 꺼진 상태로 시작 (안전) */
  HAL_GPIO_WritePin(H_EN_GPIO_Port, H_EN_Pin, GPIO_PIN_RESET);

  /* CHRG_CTRL (PA11): 충전 제어 - 초기값 ON (SET)
   * 오픈드레인이므로 SET = HIGH-Z (충전 허용) */
  HAL_GPIO_WritePin(CHRG_CTRL_GPIO_Port, CHRG_CTRL_Pin, GPIO_PIN_SET);

  /* UV_EN (PA3): UV LED 활성화 - 초기값 OFF (RESET)
   * UV LED가 꺼진 상태로 시작 (안전) */
  HAL_GPIO_WritePin(UV_EN_GPIO_Port, UV_EN_Pin, GPIO_PIN_RESET);

  /* -------------------------------------------------------------------------
   * H_SENSE (PB7): 홀 센서 입력
   * -------------------------------------------------------------------------
   * 뚜껑에 장착된 자석을 감지하는 홀 센서입니다.
   * - 뚜껑 닫힘: 자석이 가까워 HIGH
   * - 뚜껑 열림: 자석이 멀어져 LOW
   *
   * 풀다운 저항: 홀 센서가 연결되지 않았을 때 LOW 유지
   */
  GPIO_InitStruct.Pin = H_SENSE_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;    /* 입력 모드 */
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;      /* 내부 풀다운 저항 활성화 */
  HAL_GPIO_Init(H_SENSE_GPIO_Port, &GPIO_InitStruct);

  /* -------------------------------------------------------------------------
   * H_EN (PB8): H-bridge 활성화 출력
   * -------------------------------------------------------------------------
   * 초음파 세척기의 H-bridge 전원을 제어합니다.
   * - HIGH: H-bridge 활성화 → 초음파 발생 가능
   * - LOW: H-bridge 비활성화 → 초음파 정지, 전력 절약
   */
  GPIO_InitStruct.Pin = H_EN_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;  /* 푸시풀 출력 */
  GPIO_InitStruct.Pull = GPIO_NOPULL;          /* 풀업/풀다운 없음 */
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW; /* 저속 (전력 절약) */
  HAL_GPIO_Init(H_EN_GPIO_Port, &GPIO_InitStruct);

  /* -------------------------------------------------------------------------
   * BUTTON (PC14): 사용자 버튼 입력
   * -------------------------------------------------------------------------
   * 사용자가 누르는 메인 버튼입니다.
   * - 짧게 누름: 청소 시작/정지
   * - 길게 누름: 전원 ON/OFF
   *
   * 풀다운 저항: 버튼을 누르지 않으면 LOW
   */
  GPIO_InitStruct.Pin = BUTTON_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  HAL_GPIO_Init(BUTTON_GPIO_Port, &GPIO_InitStruct);

  /* -------------------------------------------------------------------------
   * CHRG_STAT_1 (PA0): 충전 IC 상태 입력
   * -------------------------------------------------------------------------
   * 충전 IC(BQ24074 등)의 상태 핀을 읽습니다.
   * - LOW: 충전 중
   * - HIGH: 충전 완료 또는 충전 안 함
   *
   * 풀업 저항: 충전 IC가 오픈드레인으로 출력하므로 풀업 필요
   */
  GPIO_InitStruct.Pin = CHRG_STAT_1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;        /* 내부 풀업 저항 활성화 */
  HAL_GPIO_Init(CHRG_STAT_1_GPIO_Port, &GPIO_InitStruct);

  /* -------------------------------------------------------------------------
   * VUSB_DIV (PA1): USB 전원 감지 입력
   * -------------------------------------------------------------------------
   * USB 케이블이 연결되었는지 감지합니다.
   * 분압기를 통해 5V USB 전압을 3.3V 이하로 낮춰서 읽습니다.
   * - HIGH: USB 연결됨 (충전 가능)
   * - LOW: USB 연결 안 됨 (배터리 구동)
   */
  GPIO_InitStruct.Pin = VUSB_DIV_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;        /* 외부 분압기 사용 */
  HAL_GPIO_Init(VUSB_DIV_GPIO_Port, &GPIO_InitStruct);

  /* -------------------------------------------------------------------------
   * CHRG_CTRL (PA11): 충전 제어 출력 (오픈드레인)
   * -------------------------------------------------------------------------
   * 충전 IC의 CE(Chip Enable) 핀을 제어합니다.
   *
   * 오픈드레인 모드란?
   * - LOW 출력: 핀을 GND로 연결 (충전 비활성화)
   * - HIGH 출력: 핀을 뜨게 함 (풀업으로 HIGH 유지, 충전 활성화)
   *
   * 왜 오픈드레인?
   * - 충전 IC가 다른 전압 레벨을 사용할 수 있음
   * - 여러 장치가 같은 라인을 공유할 수 있음 (와이어드 OR)
   */
  GPIO_InitStruct.Pin = CHRG_CTRL_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;  /* 오픈드레인 출력 */
  GPIO_InitStruct.Pull = GPIO_PULLUP;          /* 내부 풀업 (기본 HIGH) */
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(CHRG_CTRL_GPIO_Port, &GPIO_InitStruct);

  /* -------------------------------------------------------------------------
   * UV_EN (PA3): UV LED 활성화 출력
   * -------------------------------------------------------------------------
   * UV-C LED 모듈의 전원을 제어합니다.
   * - HIGH: UV LED 켜짐 (살균 모드)
   * - LOW: UV LED 꺼짐
   *
   * 주의: UV-C 빛은 눈과 피부에 해로우므로 뚜껑이 열리면
   *       반드시 UV를 꺼야 합니다 (H_SENSE로 감지)
   */
  GPIO_InitStruct.Pin = UV_EN_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(UV_EN_GPIO_Port, &GPIO_InitStruct);

}

/* USER CODE BEGIN 2 */
/**
 * @brief TIM1 PWM 핀을 유휴(안전) 상태로 전환
 *
 * 초음파 세척기를 끌 때 H-bridge 제어 핀(PH, PL)을
 * 일반 GPIO 출력으로 전환하고 LOW로 설정합니다.
 *
 * 【왜 이 함수가 필요한가?】
 *
 * TIM1을 정지해도 PWM 핀의 상태가 불확실할 수 있습니다:
 * - 타이머 정지 시점에 따라 HIGH 또는 LOW 상태
 * - 두 FET이 동시에 켜지면 단락(쇼트) 발생!
 *
 * 이 함수로 명시적으로 두 핀을 LOW로 설정하여:
 * - 모든 FET이 확실히 꺼짐
 * - 단락 위험 제거
 * - 전력 소모 최소화
 *
 * 【호출 시점】
 * - 청소 종료 시
 * - 뚜껑 열림 감지 시
 * - 저전력 모드 진입 시
 */
void TIM1_Pin_Idle_Init() {
	  GPIO_InitTypeDef GPIO_InitStruct = {0};

	  /* 먼저 핀 출력을 LOW로 설정 (FET 꺼짐 상태) */
	  HAL_GPIO_WritePin(PH_GPIO_Port, PH_Pin, GPIO_PIN_RESET);
	  HAL_GPIO_WritePin(PL_GPIO_Port, PL_Pin, GPIO_PIN_RESET);

	  /* PH (PA8): 하이사이드 FET 제어 핀
	   * TIM1_CH1 대체 기능에서 일반 GPIO 출력으로 전환 */
	  GPIO_InitStruct.Pin = PH_Pin;
	  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;   /* 푸시풀 출력 */
	  GPIO_InitStruct.Pull = GPIO_NOPULL;
	  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_MEDIUM;
	  HAL_GPIO_Init(PH_GPIO_Port, &GPIO_InitStruct);

	  /* PL (PA7): 로우사이드 FET 제어 핀
	   * TIM1_CH1N 대체 기능에서 일반 GPIO 출력으로 전환 */
	  GPIO_InitStruct.Pin = PL_Pin;
	  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	  GPIO_InitStruct.Pull = GPIO_NOPULL;
	  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_MEDIUM;
	  HAL_GPIO_Init(PL_GPIO_Port, &GPIO_InitStruct);
}
/* USER CODE END 2 */
