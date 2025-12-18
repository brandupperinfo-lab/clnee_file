/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    gpio.h
  * @brief   GPIO(범용 입출력) 설정 헤더 파일
  *
  * ============================================================================
  *                              GPIO란 무엇인가?
  * ============================================================================
  *
  * GPIO = General Purpose Input/Output (범용 입출력)
  *
  * MCU(마이크로컨트롤러)의 핀을 입력 또는 출력으로 사용할 수 있게 해주는 기능입니다.
  *
  * 【입력 모드】
  * 외부에서 들어오는 신호를 읽습니다.
  * - 버튼이 눌렸는지 확인
  * - 센서 상태 읽기
  * - 외부 장치 신호 감지
  *
  * 【출력 모드】
  * MCU에서 외부로 신호를 내보냅니다.
  * - LED 켜기/끄기
  * - 모터 제어
  * - 외부 장치 활성화
  *
  * 【GPIO 모드 종류】
  *
  * 1. 입력 모드 (GPIO_MODE_INPUT)
  *    - 외부 신호를 읽기만 함
  *    - 풀업/풀다운 저항 설정 가능
  *
  * 2. 출력 모드 - 푸시풀 (GPIO_MODE_OUTPUT_PP)
  *    - HIGH(3.3V) 또는 LOW(0V)를 강하게 출력
  *    - 대부분의 디지털 출력에 사용
  *
  * 3. 출력 모드 - 오픈드레인 (GPIO_MODE_OUTPUT_OD)
  *    - LOW만 강하게 출력, HIGH는 외부 풀업 필요
  *    - I2C 통신, 오픈 컬렉터 장치에 사용
  *
  * 4. 대체 기능 모드 (GPIO_MODE_AF_PP)
  *    - GPIO가 아닌 다른 기능으로 사용 (타이머 PWM, UART 등)
  *
  * 5. 아날로그 모드 (GPIO_MODE_ANALOG)
  *    - ADC 입력으로 사용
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
/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __GPIO_H__
#define __GPIO_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

/**
 * @brief GPIO 핀 초기화
 *
 * 시스템에서 사용하는 모든 GPIO 핀을 초기화합니다.
 * 각 핀의 모드, 풀업/풀다운, 속도를 설정합니다.
 *
 * 초기화되는 핀들:
 *
 * 【입력 핀】
 * - H_SENSE (PB7): 홀 센서 입력 (뚜껑 열림 감지)
 * - BUTTON (PC14): 사용자 버튼
 * - CHRG_STAT_1 (PA0): 충전 IC 상태
 * - VUSB_DIV (PA1): USB 전원 감지
 *
 * 【출력 핀】
 * - H_EN (PB8): H-bridge 활성화 (초음파 세척기)
 * - CHRG_CTRL (PA11): 충전 제어
 * - UV_EN (PA3): UV LED 활성화
 */
void MX_GPIO_Init(void);

/* USER CODE BEGIN Prototypes */

/**
 * @brief TIM1 PWM 핀을 유휴 상태로 설정
 *
 * 초음파 세척기를 끌 때 PWM 핀을 일반 GPIO 출력으로 전환하고
 * LOW 상태로 만들어 H-bridge FET들을 안전하게 꺼둡니다.
 *
 * 왜 필요한가?
 * - TIM1 PWM을 정지해도 핀이 예측 불가능한 상태가 될 수 있음
 * - 명시적으로 LOW로 설정하여 FET 동시 도통 방지
 * - 전력 소모 최소화
 */
void TIM1_Pin_Idle_Init();

/* USER CODE END Prototypes */

#ifdef __cplusplus
}
#endif
#endif /*__ GPIO_H__ */

