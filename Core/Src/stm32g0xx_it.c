/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    stm32g0xx_it.c
  * @brief   인터럽트 서비스 루틴 (ISR) 구현 파일
  *
  * ============================================================================
  *                              이 파일의 역할
  * ============================================================================
  *
  * 모든 인터럽트 핸들러가 이 파일에 정의되어 있습니다.
  * MCU에서 인터럽트가 발생하면 해당하는 핸들러 함수가 자동으로 호출됩니다.
  *
  * 【인터럽트 처리 흐름】
  *
  *   하드웨어 이벤트 발생 (예: 타이머 오버플로우)
  *              ↓
  *   CPU가 현재 작업 중단
  *              ↓
  *   해당 인터럽트 핸들러 함수로 점프
  *              ↓
  *   핸들러 함수 실행 (가능한 짧게!)
  *              ↓
  *   원래 작업으로 복귀
  *
  * 【중요한 규칙】
  *
  * 1. 인터럽트 핸들러는 가능한 짧아야 합니다!
  *    - 긴 작업은 플래그만 설정하고 메인 루프에서 처리
  *    - 예: next_tick = 1 (플래그 설정만)
  *
  * 2. 인터럽트 핸들러 안에서 하면 안 되는 것:
  *    - HAL_Delay() 사용 금지 (SysTick에 의존하는데 인터럽트 내부라 멈춤)
  *    - 복잡한 계산이나 루프 금지
  *    - printf 같은 느린 출력 금지
  *
  * 【이 프로젝트의 인터럽트 목록】
  *
  * ┌─────────────────┬────────────┬──────────────────────────────┐
  * │   인터럽트       │   주기     │   용도                        │
  * ├─────────────────┼────────────┼──────────────────────────────┤
  * │ SysTick         │ 1ms        │ HAL 타이밍, ADC 시작          │
  * │ DMA1_Channel1   │ 필요시     │ ADC 변환 완료 처리            │
  * │ TIM14           │ 10ms       │ 버튼 스캔, Task 업데이트       │
  * └─────────────────┴────────────┴──────────────────────────────┘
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
#include "main.h"
#include "stm32g0xx_it.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN TD */

/* USER CODE END TD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */
/**
 * @brief 틱 업데이트 함수 (main.c에 정의됨)
 *
 * SysTick 인터럽트에서 1ms마다 호출됩니다.
 * ADC 변환을 주기적으로 시작하는 역할을 합니다.
 */
extern void Tick_Update();
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/* ============================================================================
 *                        외부 변수 선언 (다른 파일에서 정의됨)
 * ============================================================================ */

/**
 * ADC1용 DMA 핸들 (adc.c에서 정의됨)
 * DMA 인터럽트 처리에 필요합니다.
 */
extern DMA_HandleTypeDef hdma_adc1;

/**
 * TIM14 핸들 (tim.c에서 정의됨)
 * 타이머 인터럽트 처리에 필요합니다.
 */
extern TIM_HandleTypeDef htim14;

/* USER CODE BEGIN EV */

/* USER CODE END EV */

/******************************************************************************/
/*           Cortex-M0+ 프로세서 예외 핸들러 (시스템 레벨)                     */
/******************************************************************************/

/**
 * @brief NMI (Non-Maskable Interrupt) 핸들러
 *
 * 마스크 불가능 인터럽트입니다.
 * 클럭 보안 시스템(CSS) 오류 시 발생할 수 있습니다.
 *
 * 이 인터럽트는 비활성화할 수 없으므로 항상 처리됩니다.
 * 발생하면 심각한 문제이므로 무한 루프로 대기합니다.
 */
void NMI_Handler(void)
{
  /* USER CODE BEGIN NonMaskableInt_IRQn 0 */

  /* USER CODE END NonMaskableInt_IRQn 0 */
  /* USER CODE BEGIN NonMaskableInt_IRQn 1 */
  while (1)
  {
    /* 여기서 멈추면 클럭이나 시스템에 심각한 문제 발생 */
  }
  /* USER CODE END NonMaskableInt_IRQn 1 */
}

/**
 * @brief 하드 폴트 핸들러
 *
 * 복구 불가능한 심각한 오류 발생 시 호출됩니다.
 *
 * 발생 원인:
 * - NULL 포인터 접근
 * - 배열 범위 초과 접근
 * - 0으로 나누기
 * - 스택 오버플로우
 * - 잘못된 함수 포인터 호출
 *
 * 디버깅 팁:
 * 1. 디버거로 이 함수에서 멈추면 Call Stack 확인
 * 2. 어떤 코드에서 이 함수로 왔는지 추적
 * 3. 해당 코드의 메모리 접근 확인
 */
void HardFault_Handler(void)
{
  /* USER CODE BEGIN HardFault_IRQn 0 */

  /* USER CODE END HardFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_HardFault_IRQn 0 */
    /* 여기서 멈추면 코드에 심각한 버그 존재!
     * 디버거로 이 함수에 도달하기 전 코드를 확인하세요. */
    /* USER CODE END W1_HardFault_IRQn 0 */
  }
}

/**
 * @brief SVC 핸들러 (Supervisor Call)
 *
 * 소프트웨어 인터럽트입니다.
 * SVC 명령어로 트리거됩니다.
 *
 * 주로 RTOS에서 시스템 콜에 사용됩니다.
 * 이 베어메탈(RTOS 없는) 프로젝트에서는 사용하지 않습니다.
 */
void SVC_Handler(void)
{
  /* USER CODE BEGIN SVC_IRQn 0 */

  /* USER CODE END SVC_IRQn 0 */
  /* USER CODE BEGIN SVC_IRQn 1 */

  /* USER CODE END SVC_IRQn 1 */
}

/**
 * @brief PendSV 핸들러 (Pendable Service)
 *
 * 지연 가능한 시스템 서비스 요청입니다.
 * 가장 낮은 우선순위의 예외입니다.
 *
 * RTOS에서 컨텍스트 스위칭(태스크 전환)에 사용됩니다.
 * 이 베어메탈 프로젝트에서는 사용하지 않습니다.
 */
void PendSV_Handler(void)
{
  /* USER CODE BEGIN PendSV_IRQn 0 */

  /* USER CODE END PendSV_IRQn 0 */
  /* USER CODE BEGIN PendSV_IRQn 1 */

  /* USER CODE END PendSV_IRQn 1 */
}

/**
 * @brief SysTick 핸들러 (System Tick Timer)
 *
 * 1ms마다 발생하는 시스템 타이머 인터럽트입니다.
 * 시스템의 "심장박동" 중 하나입니다.
 *
 * 【하는 일】
 *
 * 1. HAL_IncTick():
 *    - HAL 라이브러리의 내부 틱 카운터를 1 증가
 *    - HAL_Delay(), HAL_GetTick() 함수가 이 값을 사용
 *    - 이 함수가 없으면 HAL_Delay()가 영원히 기다림!
 *
 * 2. Tick_Update():
 *    - main.c에 정의된 사용자 함수
 *    - 일정 주기마다 ADC 변환 시작
 *    - ADC 데이터 수집 타이밍 관리
 */
void SysTick_Handler(void)
{
  /* USER CODE BEGIN SysTick_IRQn 0 */

  /* USER CODE END SysTick_IRQn 0 */

  /* HAL 라이브러리 틱 카운터 증가 (필수!) */
  HAL_IncTick();

  /* USER CODE BEGIN SysTick_IRQn 1 */
  /* ADC 변환 시작 타이밍 관리 */
  Tick_Update();
  /* USER CODE END SysTick_IRQn 1 */
}

/******************************************************************************/
/*                   STM32G0xx 주변장치 인터럽트 핸들러                        */
/******************************************************************************/

/**
 * @brief DMA1 채널 1 인터럽트 핸들러
 *
 * DMA1 채널 1의 전송 완료/에러 시 호출됩니다.
 * 이 채널은 ADC1에서 메모리로 데이터를 전송합니다.
 *
 * 【호출 흐름】
 *
 * ADC 변환 완료 → DMA가 데이터 전송 → 전송 완료 인터럽트
 *                                           ↓
 *                           이 핸들러 함수 호출
 *                                           ↓
 *                           HAL_DMA_IRQHandler() 호출
 *                                           ↓
 *                    HAL 내부에서 HAL_ADC_ConvCpltCallback() 호출
 *                                           ↓
 *                           main.c의 콜백에서 데이터 처리
 */
void DMA1_Channel1_IRQHandler(void)
{
  /* USER CODE BEGIN DMA1_Channel1_IRQn 0 */

  /* USER CODE END DMA1_Channel1_IRQn 0 */

  /* HAL DMA 인터럽트 처리
   * 내부적으로 전송 완료, 절반 완료, 에러를 구분하여 처리
   * 전송 완료 시 HAL_ADC_ConvCpltCallback() 호출 */
  HAL_DMA_IRQHandler(&hdma_adc1);

  /* USER CODE BEGIN DMA1_Channel1_IRQn 1 */

  /* USER CODE END DMA1_Channel1_IRQn 1 */
}

/**
 * @brief TIM14 타이머 인터럽트 핸들러
 *
 * TIM14 타이머가 10ms마다 오버플로우할 때 호출됩니다.
 * 시스템의 10ms 주기 작업을 트리거합니다.
 *
 * 【호출 흐름】
 *
 * TIM14 카운터가 10000에 도달 → 오버플로우 인터럽트
 *                                    ↓
 *                    이 핸들러 함수 호출
 *                                    ↓
 *                    HAL_TIM_IRQHandler() 호출
 *                                    ↓
 *         HAL 내부에서 HAL_TIM_PeriodElapsedCallback() 호출
 *                                    ↓
 *                    main.c의 콜백에서:
 *                    - ACIO_Update() → 버튼 입력 처리
 *                    - next_tick = 1 → 메인 루프에 알림
 *
 * 【왜 10ms인가?】
 *
 * - 버튼 디바운싱에 적합한 주기
 * - 사람이 느끼기에 충분히 빠른 반응
 * - CPU 부하가 적은 주기
 */
void TIM14_IRQHandler(void)
{
  /* USER CODE BEGIN TIM14_IRQn 0 */

  /* USER CODE END TIM14_IRQn 0 */

  /* HAL 타이머 인터럽트 처리
   * 내부적으로 어떤 이벤트인지 확인 후 적절한 콜백 호출 */
  HAL_TIM_IRQHandler(&htim14);

  /* USER CODE BEGIN TIM14_IRQn 1 */

  /* USER CODE END TIM14_IRQn 1 */
}

/* USER CODE BEGIN 1 */

/* USER CODE END 1 */
