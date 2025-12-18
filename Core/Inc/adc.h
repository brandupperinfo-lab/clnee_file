/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    adc.h
  * @brief   ADC(아날로그-디지털 변환기) 설정 헤더 파일
  *
  * ============================================================================
  *                              ADC란 무엇인가?
  * ============================================================================
  *
  * ADC = Analog-to-Digital Converter (아날로그-디지털 변환기)
  *
  * 【아날로그 vs 디지털】
  *
  * 아날로그(Analog):
  * - 연속적인 값 (예: 0V ~ 3.3V 사이의 모든 값)
  * - 실제 세상의 대부분의 물리량 (온도, 전압, 밝기 등)
  *
  * 디지털(Digital):
  * - 이산적인 값 (예: 0 또는 1, 또는 0~4095 같은 정수)
  * - 컴퓨터/MCU가 처리할 수 있는 형태
  *
  * 【ADC의 역할】
  *
  * 센서에서 나오는 아날로그 전압을 MCU가 이해할 수 있는 숫자로 변환
  *
  *   아날로그 전압         ADC          디지털 값
  *   0V ~ 3.3V    →    [변환]    →    0 ~ 4095
  *
  *   예시:
  *   - 0V → 0
  *   - 1.65V (절반) → 2048
  *   - 3.3V → 4095
  *
  * 【이 프로젝트에서 ADC로 측정하는 것들】
  *
  * 채널 4 (PA4, VBAT_DIV):
  *   - 배터리 전압 측정
  *   - 분압기로 전압을 낮춰서 측정 (배터리 8.4V → 분압 후 약 2.1V)
  *
  * 채널 5 (PA5, ISENSE):
  *   - 전류 센서 측정
  *   - 충전/방전 전류를 측정
  *
  * 채널 16 (PA12, NTC):
  *   - NTC 서미스터로 온도 측정
  *   - NTC = 온도가 올라가면 저항이 내려가는 소자
  *
  * 내부 채널 (TEMPSENSOR):
  *   - MCU 내부 온도 센서
  *
  * 내부 채널 (VREFINT):
  *   - 내부 기준 전압 (정확한 전압 계산에 사용)
  *
  * 【12비트 해상도】
  *
  * 이 ADC는 12비트 해상도입니다:
  * - 2^12 = 4096 단계로 전압을 구분
  * - 0 ~ 4095 사이의 값을 반환
  * - 정밀도: 3.3V / 4096 ≈ 0.8mV 단위로 구분 가능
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
#ifndef __ADC_H__
#define __ADC_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/**
 * @brief ADC1 핸들 (Handle)
 *
 * ADC 주변장치를 제어하기 위한 구조체입니다.
 * HAL 라이브러리의 ADC 함수들은 이 핸들을 통해 ADC에 접근합니다.
 *
 * 핸들에 저장된 정보:
 * - Instance: 어떤 ADC를 사용하는지 (ADC1)
 * - Init: 초기화 설정값들
 * - DMA_Handle: DMA 연결 정보
 * - 등등...
 */
extern ADC_HandleTypeDef hadc1;

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

/**
 * @brief ADC1 초기화 함수
 *
 * ADC1을 초기화하고 측정할 채널들을 설정합니다.
 *
 * 설정되는 항목:
 * - 클럭: PCLK의 1/2 속도로 ADC 클럭 설정
 * - 해상도: 12비트 (0~4095)
 * - 데이터 정렬: 오른쪽 정렬
 * - 스캔 모드: 순차 스캔 (여러 채널을 순서대로 변환)
 * - 트리거: 소프트웨어 시작 (프로그램에서 명령으로 시작)
 * - DMA: 변환 결과를 자동으로 메모리에 저장
 *
 * 설정되는 채널:
 * - 채널 4: 배터리 전압
 * - 채널 5: 전류 센서
 * - 채널 TEMPSENSOR: MCU 내부 온도
 * - 채널 VREFINT: 내부 기준 전압
 * - 채널 16: NTC 온도 센서
 */
void MX_ADC1_Init(void);

/* USER CODE BEGIN Prototypes */

/* USER CODE END Prototypes */

#ifdef __cplusplus
}
#endif

#endif /* __ADC_H__ */

