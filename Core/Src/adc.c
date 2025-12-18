/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    adc.c
  * @brief   ADC(아날로그-디지털 변환기) 설정 및 초기화 파일
  *
  * ============================================================================
  *                              이 파일의 역할
  * ============================================================================
  *
  * 이 파일은 ADC(아날로그-디지털 변환기)를 설정하는 코드입니다.
  * STM32CubeMX 도구에서 자동으로 생성되며, 사용자가 수정할 수 있는
  * "USER CODE" 영역이 있습니다.
  *
  * 【ADC 설정 흐름】
  *
  * 1. MX_ADC1_Init() 호출 (main.c에서)
  *    ↓
  * 2. ADC의 기본 설정 (클럭, 해상도 등)
  *    ↓
  * 3. 측정할 채널 추가 (배터리 전압, 전류, 온도 등)
  *    ↓
  * 4. HAL_ADC_Init() 내부에서 HAL_ADC_MspInit() 자동 호출
  *    ↓
  * 5. GPIO 핀 설정 및 DMA 연결
  *    ↓
  * 6. ADC 사용 준비 완료!
  *
  * 【DMA와 ADC의 연동】
  *
  * DMA(Direct Memory Access)를 사용하면:
  * - CPU가 개입하지 않고 ADC 결과를 자동으로 메모리에 저장
  * - 여러 채널을 연속으로 변환해도 CPU는 다른 일을 할 수 있음
  *
  *   ADC 변환 완료
  *         ↓
  *   DMA가 자동으로 결과값을 메모리 배열에 저장
  *         ↓
  *   모든 채널 변환 완료 시 인터럽트 발생
  *         ↓
  *   HAL_ADC_ConvCpltCallback() 호출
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
#include "adc.h"

/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
 * @brief ADC1 핸들 (Handle)
 *
 * ADC 주변장치를 제어하기 위한 구조체입니다.
 * 모든 ADC 관련 함수는 이 핸들을 통해 ADC에 접근합니다.
 */
ADC_HandleTypeDef hadc1;

/**
 * @brief ADC1용 DMA 핸들
 *
 * ADC 변환 결과를 자동으로 메모리에 전송하기 위한 DMA 설정입니다.
 * DMA 채널 1을 사용합니다.
 */
DMA_HandleTypeDef hdma_adc1;

/**
 * @brief ADC1 초기화 함수
 *
 * ADC1의 모든 설정을 초기화합니다.
 * 이 함수는 main.c의 초기화 과정에서 호출됩니다.
 */
void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  /* 채널 설정을 위한 임시 구조체 */
  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /* =========================================================================
   * ADC 전역 설정 (Global Configuration)
   * =========================================================================
   * ADC 전체에 적용되는 기본 설정들입니다.
   */

  /* 사용할 ADC 인스턴스 지정 (이 MCU에는 ADC1만 있음) */
  hadc1.Instance = ADC1;

  /* -------------------------------------------------------------------------
   * 클럭 설정 (Clock Prescaler)
   * -------------------------------------------------------------------------
   * ADC_CLOCK_SYNC_PCLK_DIV2: PCLK(주변장치 클럭)를 2로 나눈 속도 사용
   *
   * 왜 클럭을 나누나?
   * - ADC는 정확한 변환을 위해 적절한 클럭 속도가 필요
   * - 너무 빠르면 변환 정확도가 떨어짐
   * - 너무 느리면 변환 시간이 오래 걸림
   */
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV2;

  /* -------------------------------------------------------------------------
   * 해상도 설정 (Resolution)
   * -------------------------------------------------------------------------
   * ADC_RESOLUTION_12B: 12비트 해상도 (0 ~ 4095)
   *
   * 해상도 옵션:
   * - 12비트: 0~4095 (가장 정밀, 변환 시간 가장 김)
   * - 10비트: 0~1023
   * - 8비트: 0~255
   * - 6비트: 0~63 (가장 빠름, 정밀도 낮음)
   */
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;

  /* -------------------------------------------------------------------------
   * 데이터 정렬 (Data Alignment)
   * -------------------------------------------------------------------------
   * ADC_DATAALIGN_RIGHT: 오른쪽 정렬
   *
   * 12비트 값을 16비트 레지스터에 저장할 때:
   * - 오른쪽 정렬: [0000] [xxxx xxxx xxxx] → 값 그대로 사용
   * - 왼쪽 정렬:   [xxxx xxxx xxxx] [0000] → 값을 16배로 읽음
   */
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;

  /* -------------------------------------------------------------------------
   * 스캔 모드 (Scan Conversion Mode)
   * -------------------------------------------------------------------------
   * ADC_SCAN_SEQ_FIXED: 고정 순서로 채널들을 순차 스캔
   *
   * 여러 채널(배터리, 전류, 온도 등)을 순서대로 변환
   * 한 번의 시작 명령으로 모든 채널을 연속 변환
   */
  hadc1.Init.ScanConvMode = ADC_SCAN_SEQ_FIXED;

  /* -------------------------------------------------------------------------
   * 변환 완료 선택 (End of Conversion Selection)
   * -------------------------------------------------------------------------
   * ADC_EOC_SEQ_CONV: 전체 시퀀스 변환 완료 시 플래그 설정
   *
   * 모든 채널 변환이 끝나면 완료 신호 발생
   */
  hadc1.Init.EOCSelection = ADC_EOC_SEQ_CONV;

  /* -------------------------------------------------------------------------
   * 저전력 모드 설정
   * -------------------------------------------------------------------------
   * LowPowerAutoWait: DISABLE - 변환 완료 후 자동 대기 안 함
   * LowPowerAutoPowerOff: DISABLE - 자동 전원 차단 안 함
   *
   * 이 프로젝트에서는 저전력 모드를 사용하지 않음
   */
  hadc1.Init.LowPowerAutoWait = DISABLE;
  hadc1.Init.LowPowerAutoPowerOff = DISABLE;

  /* -------------------------------------------------------------------------
   * 연속 변환 모드 (Continuous Conversion Mode)
   * -------------------------------------------------------------------------
   * DISABLE: 한 번 변환 후 정지 (필요할 때마다 수동 시작)
   *
   * ENABLE로 하면: 계속 자동으로 반복 변환
   */
  hadc1.Init.ContinuousConvMode = DISABLE;

  /* 변환 횟수: 1 (각 트리거당 1회 시퀀스 변환) */
  hadc1.Init.NbrOfConversion = 1;

  /* -------------------------------------------------------------------------
   * 불연속 모드 (Discontinuous Mode)
   * -------------------------------------------------------------------------
   * ENABLE: 불연속 모드 활성화
   *
   * 불연속 모드란?
   * - 한 번에 모든 채널을 변환하지 않고 나눠서 변환
   * - 이 설정에서는 각 채널을 개별적으로 변환
   */
  hadc1.Init.DiscontinuousConvMode = ENABLE;

  /* -------------------------------------------------------------------------
   * 외부 트리거 설정
   * -------------------------------------------------------------------------
   * ADC_SOFTWARE_START: 소프트웨어(프로그램)에서 변환 시작
   *
   * 다른 옵션: 타이머, 외부 핀 등으로 자동 시작 가능
   */
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;

  /* -------------------------------------------------------------------------
   * DMA 연속 요청
   * -------------------------------------------------------------------------
   * DISABLE: 각 변환마다 DMA 요청 (연속 아님)
   */
  hadc1.Init.DMAContinuousRequests = DISABLE;

  /* -------------------------------------------------------------------------
   * 오버런 동작 (Overrun Behavior)
   * -------------------------------------------------------------------------
   * ADC_OVR_DATA_OVERWRITTEN: 새 데이터가 이전 데이터를 덮어씀
   *
   * 오버런: 이전 데이터를 읽기 전에 새 데이터가 들어오는 상황
   */
  hadc1.Init.Overrun = ADC_OVR_DATA_OVERWRITTEN;

  /* -------------------------------------------------------------------------
   * 샘플링 시간 (Sampling Time)
   * -------------------------------------------------------------------------
   * ADC_SAMPLETIME_39CYCLES_5: 39.5 ADC 클럭 사이클 동안 샘플링
   *
   * 샘플링 시간이란?
   * - ADC가 입력 전압을 읽는 데 걸리는 시간
   * - 길수록 정확하지만 변환 속도가 느려짐
   * - 고임피던스 소스(NTC 등)는 더 긴 시간 필요
   */
  hadc1.Init.SamplingTimeCommon1 = ADC_SAMPLETIME_39CYCLES_5;

  /* 오버샘플링 모드: 비활성화 */
  hadc1.Init.OversamplingMode = DISABLE;

  /* 트리거 주파수 모드: 고속 */
  hadc1.Init.TriggerFrequencyMode = ADC_TRIGGER_FREQ_HIGH;

  /* ADC 초기화 실행 - 실패 시 Error_Handler() 호출 */
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /* =========================================================================
   * ADC 채널 설정 (Channel Configuration)
   * =========================================================================
   * 측정할 각 채널(핀)을 하나씩 등록합니다.
   */

  /* -------------------------------------------------------------------------
   * 채널 4: 배터리 전압 (VBAT_DIV, PA4)
   * -------------------------------------------------------------------------
   * 배터리 전압을 분압기를 통해 측정합니다.
   *
   * 분압기 동작:
   * 배터리 8.4V → 저항 분압 → MCU 핀에 약 2.1V 입력
   *
   * ADC 값으로 배터리 전압 계산:
   * 배터리전압 = (ADC값 / 4095) × 3.3V × 분압비
   */
  sConfig.Channel = ADC_CHANNEL_4;
  sConfig.Rank = ADC_RANK_CHANNEL_NUMBER;  /* 채널 번호 순서로 변환 */
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /* -------------------------------------------------------------------------
   * 채널 5: 전류 센서 (ISENSE, PA5)
   * -------------------------------------------------------------------------
   * 충전/방전 전류를 측정합니다.
   *
   * 전류 센서 동작:
   * - 전류가 흐르면 션트 저항에서 전압 발생
   * - 이 전압을 증폭하여 ADC로 측정
   * - 전류 = (ADC전압 - 기준전압) / 감도
   */
  sConfig.Channel = ADC_CHANNEL_5;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /* -------------------------------------------------------------------------
   * 내부 채널: MCU 온도 센서 (TEMPSENSOR)
   * -------------------------------------------------------------------------
   * MCU 칩 내부의 온도를 측정합니다.
   *
   * 이 센서는 칩에 내장되어 있어서 별도 회로 불필요.
   * 과열 보호 등에 사용할 수 있습니다.
   *
   * 온도 계산 공식 (데이터시트 참조):
   * 온도 = ((ADC값 - CAL30) / (CAL130-CAL30)) × (130-30) + 30
   */
  sConfig.Channel = ADC_CHANNEL_TEMPSENSOR;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /* -------------------------------------------------------------------------
   * 내부 채널: 내부 기준 전압 (VREFINT)
   * -------------------------------------------------------------------------
   * MCU 내부의 정밀한 기준 전압을 측정합니다.
   *
   * 왜 필요한가?
   * - 실제 VDD(공급 전압)는 배터리 상태에 따라 변함
   * - VREFINT는 항상 일정 (약 1.2V)
   * - 이 값으로 실제 VDD를 역산하여 정확한 전압 측정 가능
   *
   * 실제 VDD 계산:
   * VDD = 3.0V × (VREFINT_CAL / VREFINT_ADC)
   */
  sConfig.Channel = ADC_CHANNEL_VREFINT;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /* -------------------------------------------------------------------------
   * 채널 16: NTC 온도 센서 (NTC_Pin, PA12)
   * -------------------------------------------------------------------------
   * 외부 NTC 서미스터로 온도를 측정합니다.
   *
   * NTC(Negative Temperature Coefficient):
   * - 온도가 올라가면 저항이 내려가는 소자
   * - 저항 변화를 전압으로 변환하여 온도 측정
   *
   * 회로 구성:
   * VDD -- [풀업저항] -- [NTC] -- GND
   *                    ↑
   *                 ADC 측정점
   */
  sConfig.Channel = ADC_CHANNEL_16;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
 * @brief ADC MSP(MCU Support Package) 초기화
 *
 * HAL_ADC_Init() 내부에서 자동으로 호출됩니다.
 * 하드웨어 레벨의 초기화를 담당합니다:
 * - 클럭 활성화
 * - GPIO 핀 설정
 * - DMA 설정 및 연결
 *
 * @param adcHandle 초기화할 ADC의 핸들
 *
 * MSP(MCU Support Package)란?
 * - HAL 라이브러리에서 하드웨어 종속적인 초기화를 분리한 것
 * - 사용자가 하드웨어에 맞게 수정할 수 있도록 별도 함수로 제공
 */
void HAL_ADC_MspInit(ADC_HandleTypeDef* adcHandle)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(adcHandle->Instance==ADC1)
  {
  /* USER CODE BEGIN ADC1_MspInit 0 */

  /* USER CODE END ADC1_MspInit 0 */

    /* -----------------------------------------------------------------------
     * 클럭 활성화
     * -----------------------------------------------------------------------
     * __HAL_RCC_xxx_CLK_ENABLE(): 해당 주변장치의 클럭을 켬
     *
     * 왜 클럭을 켜야 하나?
     * - 전력 절약을 위해 기본적으로 주변장치 클럭은 꺼져 있음
     * - 클럭이 없으면 주변장치가 동작하지 않음
     */
    __HAL_RCC_ADC_CLK_ENABLE();   /* ADC 클럭 활성화 */
    __HAL_RCC_GPIOA_CLK_ENABLE(); /* GPIOA 클럭 활성화 (ADC 핀들이 GPIOA에 있음) */

    /* -----------------------------------------------------------------------
     * GPIO 핀 설정 (아날로그 입력 모드)
     * -----------------------------------------------------------------------
     * ADC1 GPIO 핀 매핑:
     * - PA4 → ADC1 채널 4 (VBAT_DIV, 배터리 전압)
     * - PA5 → ADC1 채널 5 (ISENSE, 전류 센서)
     * - PA12 → ADC1 채널 16 (NTC, 온도 센서)
     */
    GPIO_InitStruct.Pin = VBAT_DIV_Pin|ISENSE_Pin|NTC_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;  /* 아날로그 모드 (ADC 입력용) */
    GPIO_InitStruct.Pull = GPIO_NOPULL;       /* 풀업/풀다운 없음 (아날로그 측정에 영향 줌) */
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    /* -----------------------------------------------------------------------
     * DMA 설정 (Direct Memory Access)
     * -----------------------------------------------------------------------
     * DMA를 사용하면 CPU 개입 없이 ADC 결과를 메모리에 저장
     */

    /* DMA 채널 1을 ADC1에 할당 */
    hdma_adc1.Instance = DMA1_Channel1;

    /* DMA 요청 소스: ADC1 */
    hdma_adc1.Init.Request = DMA_REQUEST_ADC1;

    /* 전송 방향: 주변장치(ADC) → 메모리 */
    hdma_adc1.Init.Direction = DMA_PERIPH_TO_MEMORY;

    /* 주변장치 주소 증가: 비활성화 (ADC 데이터 레지스터는 하나) */
    hdma_adc1.Init.PeriphInc = DMA_PINC_DISABLE;

    /* 메모리 주소 증가: 활성화 (배열의 다음 요소로 이동) */
    hdma_adc1.Init.MemInc = DMA_MINC_ENABLE;

    /* 데이터 크기: 16비트 (ADC는 12비트지만 16비트 정렬) */
    hdma_adc1.Init.PeriphDataAlignment = DMA_PDATAALIGN_HALFWORD;
    hdma_adc1.Init.MemDataAlignment = DMA_MDATAALIGN_HALFWORD;

    /* DMA 모드: 일반 (한 번 전송 후 정지) */
    hdma_adc1.Init.Mode = DMA_NORMAL;

    /* 우선순위: 낮음 (다른 DMA와 충돌 시 우선순위) */
    hdma_adc1.Init.Priority = DMA_PRIORITY_LOW;

    /* DMA 초기화 */
    if (HAL_DMA_Init(&hdma_adc1) != HAL_OK)
    {
      Error_Handler();
    }

    /* ADC와 DMA 연결
     * __HAL_LINKDMA(): ADC 핸들과 DMA 핸들을 서로 연결
     * 이렇게 하면 HAL_ADC_Start_DMA() 호출 시 자동으로 DMA 사용
     */
    __HAL_LINKDMA(adcHandle,DMA_Handle,hdma_adc1);

  /* USER CODE BEGIN ADC1_MspInit 1 */

  /* USER CODE END ADC1_MspInit 1 */
  }
}

/**
 * @brief ADC MSP 해제 (De-initialization)
 *
 * ADC를 비활성화할 때 호출됩니다.
 * 초기화의 반대 작업을 수행합니다:
 * - 클럭 비활성화
 * - GPIO 핀 해제
 * - DMA 해제
 *
 * @param adcHandle 해제할 ADC의 핸들
 *
 * 언제 사용하나?
 * - 저전력 모드 진입 시
 * - 주변장치를 더 이상 사용하지 않을 때
 * - 리소스 정리가 필요할 때
 */
void HAL_ADC_MspDeInit(ADC_HandleTypeDef* adcHandle)
{

  if(adcHandle->Instance==ADC1)
  {
  /* USER CODE BEGIN ADC1_MspDeInit 0 */

  /* USER CODE END ADC1_MspDeInit 0 */

    /* ADC 클럭 비활성화 */
    __HAL_RCC_ADC_CLK_DISABLE();

    /* GPIO 핀 해제
     * 핀들을 기본 상태(리셋 상태)로 되돌림
     */
    HAL_GPIO_DeInit(GPIOA, VBAT_DIV_Pin|ISENSE_Pin|NTC_Pin);

    /* DMA 해제 */
    HAL_DMA_DeInit(adcHandle->DMA_Handle);
  /* USER CODE BEGIN ADC1_MspDeInit 1 */

  /* USER CODE END ADC1_MspDeInit 1 */
  }
}

/* USER CODE BEGIN 1 */

/* USER CODE END 1 */
