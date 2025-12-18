/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    tim.h
  * @brief   타이머(Timer) 설정 헤더 파일
  *
  * ============================================================================
  *                              타이머란 무엇인가?
  * ============================================================================
  *
  * 타이머(Timer)는 MCU 내부에서 시간을 측정하거나 주기적인 이벤트를 발생시키는
  * 하드웨어 장치입니다.
  *
  * 【타이머의 동작 원리】
  *
  * 1. 카운터: 클럭 신호가 들어올 때마다 숫자를 1씩 증가
  * 2. 프리스케일러: 클럭을 나눠서 카운터 속도 조절
  * 3. 오토리로드: 최대값에 도달하면 0으로 돌아감
  *
  *   클럭 16MHz
  *        ↓
  *   [프리스케일러 ÷16]
  *        ↓
  *   1MHz (1μs마다 카운트)
  *        ↓
  *   [카운터: 0 → 1 → 2 → ... → Period]
  *        ↓
  *   Period에 도달하면 이벤트 발생 + 0으로 리셋
  *
  * 【타이머의 용도】
  *
  * 1. PWM 신호 생성 (LED 밝기, 모터 속도 제어)
  * 2. 주기적 인터럽트 (10ms마다 함수 호출)
  * 3. 시간 측정 (버튼 누른 시간 측정)
  * 4. 펄스 카운트 (회전 속도 측정)
  *
  * ============================================================================
  *                       이 프로젝트에서 사용하는 타이머
  * ============================================================================
  *
  * 【TIM1: 초음파 세척기(USC) 구동】
  * - 고급 타이머 (Advanced Timer)
  * - 상보 출력(Complementary Output) 지원
  * - H-bridge 제어용 PWM 출력
  * - PA7(PL): 로우사이드 FET
  * - PA8(PH): 하이사이드 FET
  * - 데드타임 삽입으로 단락 방지
  *
  * 【TIM3: LED 표시 제어】
  * - 범용 타이머 (General Purpose Timer)
  * - PWM으로 LED 밝기 조절
  * - PA6(STAT_IND): 상태 표시 LED
  * - PB5(UV_IND): UV LED 표시
  *
  * 【TIM14: 주기적 인터럽트】
  * - 기본 타이머 (Basic Timer)
  * - 10ms마다 인터럽트 발생
  * - 버튼 입력 스캔, Task 업데이트에 사용
  * - 시스템의 "심장박동" 역할
  *
  * 【TIM17: 충전 LED 제어】
  * - PWM으로 충전 LED 밝기 조절
  * - PB9(CHRG_LED): 충전 상태 표시 LED
  *
  * ============================================================================
  *                              PWM이란?
  * ============================================================================
  *
  * PWM = Pulse Width Modulation (펄스 폭 변조)
  *
  * LED를 50% 밝기로 만들고 싶다면?
  * → 전압을 반으로 줄이는 대신, 빠르게 껐다 켰다를 반복!
  *
  *   100% 밝기 (항상 켬)        50% 밝기 (반만 켬)
  *   ████████████████          ████    ████    ████
  *   ________________          ____████____████____
  *
  * - 사람 눈에는 평균 밝기로 보임
  * - Duty Cycle: 켜져있는 시간의 비율
  *   - 0% = 완전히 꺼짐
  *   - 50% = 반만 켜짐
  *   - 100% = 완전히 켜짐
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
#ifndef __TIM_H__
#define __TIM_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/**
 * @brief TIM1 핸들 - 초음파 세척기 구동용
 *
 * H-bridge를 제어하여 피에조 트랜스듀서에 AC 신호를 공급합니다.
 * 상보 출력(CH1, CH1N)을 사용하여 푸시풀 동작을 합니다.
 *
 * 주파수: main.h의 PRELOAD_VALUE로 결정
 * 예: PRELOAD_VALUE=400, 클럭 16MHz → 40kHz
 */
extern TIM_HandleTypeDef htim1;

/**
 * @brief TIM3 핸들 - LED 표시 제어용
 *
 * PWM으로 LED 밝기를 제어합니다.
 * - 채널 1 (PA6): 상태 표시 LED
 * - 채널 2 (PB5): UV 표시 LED
 *
 * Period=1000 → CCR 값 0~1000으로 0~100% 밝기 조절
 */
extern TIM_HandleTypeDef htim3;

/**
 * @brief TIM14 핸들 - 10ms 주기 인터럽트용
 *
 * 10ms마다 인터럽트를 발생시켜 주기적인 작업을 수행합니다:
 * - 버튼 입력 스캔 (ACIO_Update)
 * - 다음 틱 플래그 설정 (next_tick = 1)
 *
 * 설정: Prescaler=16-1, Period=10000-1
 * → 16MHz / 16 = 1MHz → 10000 카운트 = 10ms
 */
extern TIM_HandleTypeDef htim14;

/**
 * @brief TIM17 핸들 - 충전 LED 제어용
 *
 * PWM으로 충전 LED 밝기를 제어합니다.
 * - 채널 1 (PB9): 충전 상태 표시 LED
 *
 * Period=1000 → CCR 값 0~1000으로 0~100% 밝기 조절
 */
extern TIM_HandleTypeDef htim17;

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

/**
 * @brief TIM1 초기화 - 초음파 세척기 PWM 설정
 *
 * H-bridge 구동을 위한 상보 PWM을 설정합니다.
 * 데드타임을 삽입하여 FET 단락을 방지합니다.
 */
void MX_TIM1_Init(void);

/**
 * @brief TIM3 초기화 - LED PWM 설정
 *
 * 상태/UV LED 밝기 제어용 PWM을 설정합니다.
 * 두 채널의 극성이 반대로 설정되어 있습니다.
 */
void MX_TIM3_Init(void);

/**
 * @brief TIM14 초기화 - 10ms 타이머 인터럽트 설정
 *
 * 시스템 타이밍의 기준이 되는 10ms 주기 인터럽트를 설정합니다.
 */
void MX_TIM14_Init(void);

/**
 * @brief TIM17 초기화 - 충전 LED PWM 설정
 *
 * 충전 상태 LED 밝기 제어용 PWM을 설정합니다.
 */
void MX_TIM17_Init(void);

/**
 * @brief 타이머 GPIO 후처리 초기화
 *
 * HAL_TIM_Base_Init() 또는 HAL_TIM_PWM_Init() 후에 호출되어
 * PWM 출력용 GPIO 핀을 설정합니다.
 *
 * 왜 별도 함수인가?
 * - 타이머 초기화와 GPIO 초기화를 분리
 * - 유연한 설정 가능 (필요한 채널만 GPIO 설정)
 *
 * @param htim 초기화할 타이머 핸들
 */
void HAL_TIM_MspPostInit(TIM_HandleTypeDef *htim);

/* USER CODE BEGIN Prototypes */

/* USER CODE END Prototypes */

#ifdef __cplusplus
}
#endif

#endif /* __TIM_H__ */

