/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    dma.h
  * @brief   DMA(직접 메모리 접근) 설정 헤더 파일
  *
  * ============================================================================
  *                              DMA란 무엇인가?
  * ============================================================================
  *
  * DMA = Direct Memory Access (직접 메모리 접근)
  *
  * CPU의 개입 없이 데이터를 전송하는 하드웨어 기능입니다.
  *
  * 【DMA 없이 데이터 전송】
  *
  * CPU가 모든 작업을 직접 처리:
  *
  *   ADC 변환 완료
  *        ↓
  *   CPU: ADC 레지스터에서 값 읽기
  *        ↓
  *   CPU: 메모리에 값 저장
  *        ↓
  *   (반복 5번 - 5개 채널)
  *        ↓
  *   CPU: 다른 작업 계속
  *
  *   → CPU가 바쁘게 일해야 함
  *
  * 【DMA 사용시 데이터 전송】
  *
  * DMA가 자동으로 처리:
  *
  *   ADC 변환 완료
  *        ↓
  *   DMA: ADC → 메모리 자동 전송
  *   (CPU는 다른 일 가능!)
  *        ↓
  *   모든 전송 완료 시 인터럽트
  *        ↓
  *   CPU: 결과 확인
  *
  *   → CPU는 자유롭게 다른 작업 가능
  *
  * 【DMA의 장점】
  *
  * 1. CPU 부하 감소: CPU가 다른 작업에 집중 가능
  * 2. 빠른 전송: 하드웨어가 직접 처리하므로 오버헤드 최소
  * 3. 저전력: CPU가 쉬는 동안에도 전송 가능
  *
  * 【이 프로젝트에서 DMA 사용】
  *
  * ADC1 → DMA1_Channel1 → adc_data[] 배열
  *
  * ADC가 5개 채널(배터리, 전류, 온도 등)을 변환하면
  * DMA가 자동으로 결과를 adc_data[] 배열에 저장합니다.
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
#ifndef __DMA_H__
#define __DMA_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* DMA memory to memory transfer handles -------------------------------------*/

/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

/**
 * @brief DMA 컨트롤러 초기화
 *
 * DMA1 컨트롤러의 클럭을 활성화하고 인터럽트를 설정합니다.
 *
 * 설정 내용:
 * - DMA1 클럭 활성화
 * - DMA1_Channel1 인터럽트 활성화 (ADC 전송 완료 알림용)
 *
 * 중요: 이 함수는 ADC 초기화 전에 호출되어야 합니다.
 *       DMA가 준비되지 않으면 ADC가 DMA를 사용할 수 없습니다.
 */
void MX_DMA_Init(void);

/* USER CODE BEGIN Prototypes */

/* USER CODE END Prototypes */

#ifdef __cplusplus
}
#endif

#endif /* __DMA_H__ */

