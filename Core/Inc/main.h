/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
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

/*******************************************************************************
 * [main.h 파일 설명 - 초보자를 위한 가이드]
 *
 * === 헤더 파일(.h)이란? ===
 * 헤더 파일은 다른 소스 파일(.c)에서 사용할 수 있도록
 * 상수, 타입, 함수 선언 등을 모아놓은 파일입니다.
 *
 * #include "main.h"를 하면 이 파일의 모든 내용을 사용할 수 있습니다.
 *
 * === 이 파일의 내용 ===
 * 1. GPIO 핀 정의 (어떤 핀이 어떤 기능에 연결되어 있는지)
 * 2. 프리로드 값 상수
 * 3. 공통 헤더 파일 포함
 ******************************************************************************/

/* Define to prevent recursive inclusion -------------------------------------*/
/*
 * === 중복 포함 방지 (Include Guard) ===
 *
 * #ifndef __MAIN_H: "만약 __MAIN_H가 정의되지 않았다면"
 * #define __MAIN_H: "__MAIN_H를 정의한다"
 * #endif: "조건 끝"
 *
 * 이렇게 하면 이 헤더가 여러 번 포함되어도 한 번만 처리됩니다.
 * 여러 파일에서 #include "main.h"를 해도 에러가 나지 않습니다.
 */
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
/*
 * stm32g0xx_hal.h: STM32 HAL 라이브러리의 메인 헤더
 * HAL(Hardware Abstraction Layer)은 하드웨어를 쉽게 제어할 수 있게 해주는 라이브러리입니다.
 * 이 헤더를 포함하면 모든 HAL 함수를 사용할 수 있습니다.
 */
#include "stm32g0xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "bsp.h"    /* Board Support Package - 하드웨어 제어 함수들 */
#include "ACIO.h"   /* 버튼 입력 처리 라이브러리 */
/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */
/*
 * 외부로 공개할 타입 정의
 * 다른 파일에서도 사용할 수 있는 struct, enum, typedef 등
 */
/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */
/*
 * 외부로 공개할 상수 정의
 */
/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */
/*
 * 외부로 공개할 매크로 정의
 */
/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
/*
 * Error_Handler(): 에러 발생 시 호출되는 함수
 * 이 함수는 main.c에 정의되어 있지만, 다른 파일에서도 호출할 수 있습니다.
 */
void Error_Handler(void);

/* USER CODE BEGIN EFP */
/*
 * 사용자 정의 함수 프로토타입
 */
/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
/*******************************************************************************
 * === GPIO 핀 정의 (Pin Definitions) ===
 *
 * 아래는 MCU의 핀이 어떤 기능에 연결되어 있는지 정의합니다.
 * STM32CubeMX 도구에서 자동 생성된 코드입니다.
 *
 * 형식: #define 이름_Pin GPIO_PIN_번호
 *       #define 이름_GPIO_Port GPIO포트
 *
 * 예: H_SENSE_Pin은 GPIOB의 핀7에 연결되어 있습니다.
 *
 * === STM32 GPIO 포트 설명 ===
 * STM32에는 여러 GPIO 포트가 있습니다: GPIOA, GPIOB, GPIOC 등
 * 각 포트에는 0~15번까지 16개의 핀이 있습니다.
 * 예: PA7 = GPIOA의 7번 핀
 *     PB9 = GPIOB의 9번 핀
 ******************************************************************************/

/*
 * PRELOAD_VALUE: PWM 타이머의 프리로드(주기) 값
 * TIM1의 카운터가 0에서 399까지 세면 한 주기가 완료됩니다.
 * 주파수 = 클럭 / PRELOAD_VALUE = 16MHz / 400 = 40kHz (초음파 주파수)
 */
#define PRELOAD_VALUE 400

/*
 * === Hall 센서 핀 (H_SENSE) ===
 * 핀: PB7
 * 기능: 홀 효과 센서 입력
 *
 * Hall 센서는 자석을 감지합니다.
 * 기기 덮개에 자석이 있어서, 덮개가 닫히면 센서가 자석을 감지합니다.
 * 안전을 위해 덮개가 닫혔을 때만 UV-C가 작동합니다.
 */
#define H_SENSE_Pin GPIO_PIN_7
#define H_SENSE_GPIO_Port GPIOB

/*
 * === 충전 LED 핀 (CHRG_LED) ===
 * 핀: PB9
 * 기능: 충전 상태 표시 LED (PWM으로 밝기 제어)
 *
 * 충전 중: LED가 부드럽게 밝아졌다 어두워지는 "숨쉬기" 효과
 * 충전 완료: LED가 항상 켜져 있음
 * 미충전: LED 꺼짐
 */
#define CHRG_LED_Pin GPIO_PIN_9
#define CHRG_LED_GPIO_Port GPIOB

/*
 * === Hall 센서 전원 핀 (H_EN) ===
 * 핀: PC15
 * 기능: Hall 센서의 전원을 제어
 *
 * Hall 센서는 전원을 공급해야 작동합니다.
 * 절전을 위해 필요할 때만 전원을 켭니다.
 */
#define H_EN_Pin GPIO_PIN_15
#define H_EN_GPIO_Port GPIOC

/*
 * === 버튼 핀 (BUTTON) ===
 * 핀: PA0
 * 기능: 사용자 입력 버튼
 *
 * 짧게 누르기: 청소 시작/중지
 * 길게 누르기: 배터리 상태 확인
 *
 * PA0은 대기 모드에서 MCU를 깨울 수 있는 WAKEUP_PIN1입니다.
 */
#define BUTTON_Pin GPIO_PIN_0
#define BUTTON_GPIO_Port GPIOA

/*
 * === 충전 상태 핀 1 (CHRG_STAT_1) ===
 * 핀: PA1
 * 기능: 충전 IC의 상태 출력 읽기
 *
 * 충전 IC(예: TP4056)는 상태 핀으로 충전 상태를 알려줍니다.
 * LOW: 충전 중
 * HIGH: 충전 완료 또는 미연결
 */
#define CHRG_STAT_1_Pin GPIO_PIN_1
#define CHRG_STAT_1_GPIO_Port GPIOA

/*
 * === USB 전압 감지 핀 (VUSB_DIV) ===
 * 핀: PA2
 * 기능: USB 전원 연결 여부 감지
 *
 * USB가 연결되면 5V가 공급됩니다.
 * 저항 분배기로 전압을 낮춰서 MCU가 읽을 수 있게 합니다.
 *
 * PA2는 대기 모드에서 MCU를 깨울 수 있는 WAKEUP_PIN4입니다.
 */
#define VUSB_DIV_Pin GPIO_PIN_2
#define VUSB_DIV_GPIO_Port GPIOA

/*
 * === 충전 제어 핀 (CHRG_CTRL) ===
 * 핀: PA3
 * 기능: 충전 활성화/비활성화 제어
 *
 * HIGH: 충전 활성화
 * LOW: 충전 비활성화
 *
 * 초음파 모드 사용 중에는 충전을 비활성화하여
 * 전원 간섭을 방지합니다.
 */
#define CHRG_CTRL_Pin GPIO_PIN_3
#define CHRG_CTRL_GPIO_Port GPIOA

/*
 * === 배터리 전압 분배 핀 (VBAT_DIV) ===
 * 핀: PA4 (ADC 채널 4)
 * 기능: 배터리 전압 측정 (아날로그 입력)
 *
 * 리튬 배터리는 3.0~4.2V 범위입니다.
 * 저항 분배기로 절반으로 낮춰서 ADC로 측정합니다.
 * 측정값에 2를 곱하면 실제 배터리 전압이 됩니다.
 */
#define VBAT_DIV_Pin GPIO_PIN_4
#define VBAT_DIV_GPIO_Port GPIOA

/*
 * === 전류 감지 핀 (ISENSE) ===
 * 핀: PA5 (ADC 채널 5)
 * 기능: 초음파 모터 전류 측정 (아날로그 입력)
 *
 * 초음파 진동자에 흐르는 전류를 측정합니다.
 * 전류가 낮으면 진동자가 물에 닿지 않은 것으로 판단하여
 * PWM을 조정합니다.
 */
#define ISENSE_Pin GPIO_PIN_5
#define ISENSE_GPIO_Port GPIOA

/*
 * === 상태 표시 LED 핀 (STAT_IND) ===
 * 핀: PA6 (TIM3 채널 1)
 * 기능: 상태 표시 LED (PWM으로 밝기 제어)
 *
 * 기기의 현재 상태를 사용자에게 알려줍니다.
 * 청소 중: 부드럽게 깜빡임
 * 대기 중: 꺼짐
 */
#define STAT_IND_Pin GPIO_PIN_6
#define STAT_IND_GPIO_Port GPIOA

/*
 * === 초음파 하이사이드 드라이버 핀 (PL) ===
 * 핀: PA7 (TIM1 채널 1N)
 * 기능: H-브리지의 Low-side MOSFET 구동
 *
 * 초음파 진동자는 H-브리지 회로로 구동됩니다.
 * PL과 PH가 번갈아 켜지면서 진동자에 AC 신호를 공급합니다.
 * 데드타임을 두어 동시에 켜지는 것을 방지합니다 (단락 방지).
 */
#define PL_Pin GPIO_PIN_7
#define PL_GPIO_Port GPIOA

/*
 * === 초음파 로우사이드 드라이버 핀 (PH) ===
 * 핀: PA8 (TIM1 채널 1)
 * 기능: H-브리지의 High-side MOSFET 구동
 */
#define PH_Pin GPIO_PIN_8
#define PH_GPIO_Port GPIOA

/*
 * === UV-C LED 활성화 핀 (UV_EN) ===
 * 핀: PA11
 * 기능: UV-C LED 전원 제어
 *
 * HIGH: UV-C LED 켜기 (살균 시작)
 * LOW: UV-C LED 끄기
 *
 * 주의: UV-C는 피부와 눈에 해로우므로 덮개가 닫혔을 때만 작동해야 합니다.
 */
#define UV_EN_Pin GPIO_PIN_11
#define UV_EN_GPIO_Port GPIOA

/*
 * === NTC 서미스터 핀 (NTC) ===
 * 핀: PA12 (ADC 채널 16)
 * 기능: 외부 온도 측정 (아날로그 입력)
 *
 * NTC(Negative Temperature Coefficient) 서미스터는
 * 온도가 올라가면 저항이 낮아지는 특성이 있습니다.
 * 초음파 모터의 과열을 감지하는 데 사용됩니다.
 */
#define NTC_Pin GPIO_PIN_12
#define NTC_GPIO_Port GPIOA

/*
 * === UV 표시 LED 핀 (UV_IND) ===
 * 핀: PB5 (TIM3 채널 2)
 * 기능: UV-C 작동 상태 표시 LED (PWM으로 밝기 제어)
 *
 * UV-C가 작동 중일 때 사용자에게 알려줍니다.
 */
#define UV_IND_Pin GPIO_PIN_5
#define UV_IND_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */
/*
 * 사용자 정의 상수를 여기에 추가
 */
/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
