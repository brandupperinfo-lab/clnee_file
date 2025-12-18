/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    stm32g0xx_it.h
  * @brief   인터럽트 핸들러 헤더 파일
  *
  * ============================================================================
  *                              인터럽트란 무엇인가?
  * ============================================================================
  *
  * 인터럽트(Interrupt)는 MCU가 하던 일을 잠시 멈추고
  * 급한 이벤트를 처리한 후 원래 작업으로 돌아가는 메커니즘입니다.
  *
  * 【인터럽트 없이 버튼 감지】
  *
  *   메인 루프:
  *   while(1) {
  *       버튼 확인      ← 계속 확인해야 함 (폴링)
  *       다른 작업
  *       버튼 확인      ← 또 확인
  *       다른 작업
  *       ...
  *   }
  *   → CPU가 계속 버튼을 확인해야 해서 비효율적
  *
  * 【인터럽트로 버튼 감지】
  *
  *   메인 루프:                    인터럽트:
  *   while(1) {                   버튼 눌림!
  *       다른 작업 ─────────────→ │
  *       다른 작업                │ 인터럽트 핸들러 실행
  *       다른 작업 ←─────────────│
  *       다른 작업
  *   }
  *   → CPU는 다른 일을 하다가 버튼이 눌리면 자동으로 처리
  *
  * 【인터럽트의 종류】
  *
  * 1. 시스템 예외 (Exception):
  *    - NMI: 마스크 불가능 인터럽트 (최우선)
  *    - HardFault: 심각한 오류 발생
  *    - SysTick: 1ms마다 발생 (시스템 틱)
  *
  * 2. 주변장치 인터럽트:
  *    - DMA1_Channel1: DMA 전송 완료
  *    - TIM14: 타이머 오버플로우 (10ms마다)
  *
  * ============================================================================
  *                       인터럽트 핸들러 명명 규칙
  * ============================================================================
  *
  * STM32의 인터럽트 핸들러 이름은 정해져 있습니다:
  * - [이벤트이름]_Handler() 또는 [이벤트이름]_IRQHandler()
  * - 예: SysTick_Handler, DMA1_Channel1_IRQHandler
  *
  * 이 이름을 틀리면 인터럽트가 동작하지 않습니다!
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
#ifndef __STM32G0xx_IT_H
#define __STM32G0xx_IT_H

#ifdef __cplusplus
extern "C" {
#endif

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* ============================================================================
 *                        인터럽트 핸들러 함수 선언
 * ============================================================================ */

/**
 * @brief NMI (Non-Maskable Interrupt) 핸들러
 *
 * 마스크(비활성화) 할 수 없는 최우선 인터럽트입니다.
 * 클럭 보안 시스템(CSS) 오류 등에서 발생합니다.
 *
 * 이 인터럽트가 발생하면 심각한 문제이므로
 * 보통 무한 루프에서 대기합니다.
 */
void NMI_Handler(void);

/**
 * @brief 하드 폴트(Hard Fault) 핸들러
 *
 * 복구 불가능한 오류가 발생했을 때 호출됩니다:
 * - 잘못된 메모리 접근
 * - 0으로 나누기
 * - 정의되지 않은 명령어 실행
 * - 스택 오버플로우
 *
 * 디버깅 시 이 함수에서 멈추면 코드에 심각한 버그가 있는 것입니다.
 */
void HardFault_Handler(void);

/**
 * @brief SVC (Supervisor Call) 핸들러
 *
 * 소프트웨어 인터럽트입니다.
 * RTOS(실시간 운영체제)에서 시스템 콜에 사용됩니다.
 * 이 프로젝트에서는 사용하지 않습니다.
 */
void SVC_Handler(void);

/**
 * @brief PendSV (Pendable Service) 핸들러
 *
 * 지연 가능한 시스템 서비스 요청입니다.
 * RTOS에서 컨텍스트 스위칭에 사용됩니다.
 * 이 프로젝트에서는 사용하지 않습니다.
 */
void PendSV_Handler(void);

/**
 * @brief SysTick (System Tick) 핸들러
 *
 * 1ms마다 발생하는 시스템 타이머 인터럽트입니다.
 *
 * 하는 일:
 * 1. HAL_IncTick() 호출 → HAL 라이브러리 타이밍 업데이트
 * 2. Tick_Update() 호출 → ADC 변환 시작
 *
 * 이 인터럽트는 HAL_Delay() 함수가 동작하는 데 필수입니다.
 */
void SysTick_Handler(void);

/**
 * @brief DMA1 채널 1 인터럽트 핸들러
 *
 * DMA1 채널 1의 전송이 완료되면 호출됩니다.
 * ADC → 메모리 전송 완료를 알립니다.
 *
 * 내부적으로:
 * 1. HAL_DMA_IRQHandler() 호출
 * 2. HAL 라이브러리가 HAL_ADC_ConvCpltCallback() 호출
 * 3. main.c의 콜백에서 ADC 데이터 처리
 */
void DMA1_Channel1_IRQHandler(void);

/**
 * @brief TIM14 타이머 인터럽트 핸들러
 *
 * TIM14가 10ms마다 오버플로우할 때 호출됩니다.
 *
 * 내부적으로:
 * 1. HAL_TIM_IRQHandler() 호출
 * 2. HAL 라이브러리가 HAL_TIM_PeriodElapsedCallback() 호출
 * 3. main.c의 콜백에서:
 *    - ACIO_Update() 호출 (버튼 입력 처리)
 *    - next_tick = 1 설정 (Task 업데이트 트리거)
 */
void TIM14_IRQHandler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

#ifdef __cplusplus
}
#endif

#endif /* __STM32G0xx_IT_H */
