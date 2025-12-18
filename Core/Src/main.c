/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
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
 * [프로젝트 개요 - 초보자를 위한 설명]
 *
 * 이 프로젝트는 "UV-C 살균 + 초음파 클리너(USC)" 휴대용 기기의 펌웨어입니다.
 *
 * === 하드웨어 구성 ===
 * - MCU(마이크로컨트롤러): STM32G030F6PX
 *   → 작은 컴퓨터 칩으로, 이 기기의 "두뇌" 역할을 합니다.
 *   → 모든 센서를 읽고, LED를 제어하고, 살균/세척 기능을 관리합니다.
 *
 * - UV-C LED: 자외선을 방출하여 세균을 죽이는 LED
 * - 초음파 진동자(USC): 초음파 진동으로 물건을 세척하는 장치
 * - Hall 센서: 자석을 감지하여 덮개가 열렸는지/닫혔는지 확인
 * - 버튼: 사용자가 기기를 조작하는 입력 장치
 * - 충전 회로: 배터리 충전 상태를 관리
 * - 상태 LED: 기기 상태를 사용자에게 보여주는 표시등
 *
 * === 주요 기능 ===
 * 1. UV-C 살균 모드: 덮개가 닫혔을 때 UV-C LED로 살균
 * 2. 초음파 세척 모드: USB 연결 시 초음파로 세척
 * 3. 배터리 충전 관리: 충전 상태 표시 및 관리
 * 4. 절전 모드: 일정 시간 미사용 시 대기 모드 진입
 *
 * === 코드 구조 ===
 * - main.c: 메인 프로그램 (시작점, 초기화, 메인 루프)
 * - task.c: 각 기능별 태스크 (충전, 청소, 전원 관리)
 * - bsp.c: 하드웨어 제어 함수들 (LED, 센서, 모터 제어)
 * - acio_driver.c: 버튼 입력 처리 (클릭, 길게 누르기 감지)
 * - adc.c: 아날로그 값 측정 (배터리 전압, 온도 등)
 * - tim.c: 타이머 설정 (PWM으로 LED 밝기, 초음파 주파수)
 * - gpio.c: GPIO 핀 설정 (입력/출력 핀 초기화)
 * - dma.c: DMA 설정 (CPU 도움 없이 데이터 전송)
 * - stm32g0xx_it.c: 인터럽트 핸들러 (이벤트 발생 시 처리)
 ******************************************************************************/

/* Includes ------------------------------------------------------------------*/
#include "main.h"      /* 메인 헤더 파일 - 핀 정의와 공통 설정 포함 */
#include "adc.h"       /* ADC(아날로그-디지털 변환기) 관련 함수 */
#include "dma.h"       /* DMA(직접 메모리 접근) 관련 함수 */
#include "tim.h"       /* 타이머 관련 함수 */
#include "gpio.h"      /* GPIO(입출력 핀) 관련 함수 */

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "task.h"          /* 태스크(작업) 관리 함수들 */
#include "acio_driver.h"   /* 버튼 입력 처리 드라이버 */
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
/*
 * typedef는 새로운 데이터 타입을 정의할 때 사용합니다.
 * 현재 이 프로젝트에서는 사용자 정의 타입이 없습니다.
 */
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/*
 * #define은 상수나 매크로를 정의합니다.
 * 예: #define LED_ON 1
 */
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
/*
 * 매크로는 코드 조각을 이름으로 대체하는 것입니다.
 * 예: #define MAX(a,b) ((a) > (b) ? (a) : (b))
 */
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/*
 * === 전역 변수 설명 ===
 * 전역 변수는 프로그램 어디서든 접근할 수 있는 변수입니다.
 */

/* USER CODE BEGIN PV */

/*
 * volatile: 이 키워드는 "이 변수가 예기치 않게 바뀔 수 있다"고 컴파일러에게 알립니다.
 *           인터럽트에서 변경되는 변수는 volatile로 선언해야 합니다.
 *
 * GPIO_PinState: 핀의 상태를 나타내는 타입 (GPIO_PIN_SET=1 또는 GPIO_PIN_RESET=0)
 */
volatile GPIO_PinState b;  /* 테스트용 변수 (현재 미사용) */

/*
 * extern: "이 변수는 다른 파일에 정의되어 있다"는 의미
 * acio_init_flag: ACIO 드라이버 초기화 완료 여부 (1=완료, 0=미완료)
 */
extern uint8_t acio_init_flag;

/*
 * ADC_HandleTypeDef: ADC를 제어하기 위한 구조체
 * hadc1: ADC1 장치의 핸들(제어권)
 */
extern ADC_HandleTypeDef hadc1;

/*
 * === ADC 측정값 배열 ===
 * ADC는 아날로그 전압을 디지털 숫자로 변환합니다.
 * 12비트 ADC이므로 0~4095 범위의 값을 반환합니다.
 *
 * adc_values[5]: 5개 채널의 원시 ADC 값
 *   [0] VBAT_DIV: 배터리 전압 (저항 분배기로 낮춘 값)
 *   [1] ISENSE:   전류 센서 값 (초음파 모터 전류)
 *   [2] TEMP:     MCU 내부 온도 센서
 *   [3] VREF:     내부 기준 전압 (정확한 전압 계산용)
 *   [4] NTC:      NTC 서미스터 (외부 온도 센서)
 */
volatile uint16_t adc_values[5];

/*
 * adc_voltages[5]: ADC 값을 실제 전압(V)으로 변환한 값
 * 계산 공식: 전압 = (ADC값 / 4096) × 기준전압
 */
volatile float adc_voltages[5];

/*
 * temperature: MCU 내부 온도 (섭씨)
 * 내부 온도 센서로 측정한 칩의 온도입니다.
 */
volatile float temperature;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/*
 * 함수 프로토타입: 함수를 사용하기 전에 "이런 함수가 있다"고 미리 선언하는 것
 * 컴파일러가 함수 호출을 검증할 수 있게 합니다.
 */
void SystemClock_Config(void);  /* 시스템 클럭(CPU 속도) 설정 함수 */

/* USER CODE BEGIN PFP */
void Tick_Update();          /* 1ms마다 호출되는 주기적 업데이트 함수 */
extern void ACIO_Update();   /* 버튼 입력 상태 업데이트 함수 (acio_driver.c에 정의) */
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  *         애플리케이션 진입점 - 프로그램이 시작되는 곳
  * @retval int - 반환값 (임베디드에서는 사용되지 않음)
  */
int main(void)
{
  /*
   * main() 함수는 프로그램의 시작점입니다.
   * MCU에 전원이 들어오면 이 함수가 실행됩니다.
   */

  /* USER CODE BEGIN 1 */
  /*
   * 가장 먼저 실행되는 사용자 코드 영역
   * HAL_Init() 전에 필요한 초기화를 여기에 작성
   */
  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /*
   * === HAL_Init() ===
   * HAL(Hardware Abstraction Layer) 라이브러리를 초기화합니다.
   * - Flash 인터페이스 설정
   * - SysTick 타이머 설정 (1ms 인터럽트)
   * - NVIC(인터럽트 컨트롤러) 우선순위 설정
   *
   * 이 함수를 호출해야 HAL 라이브러리의 모든 함수를 사용할 수 있습니다.
   */
  HAL_Init();

  /* USER CODE BEGIN Init */
  /*
   * === 전원 관리 플래그 초기화 ===
   * MCU가 대기 모드(Standby)에서 깨어났을 때를 처리합니다.
   *
   * __HAL_PWR_CLEAR_FLAG(PWR_FLAG_SB):
   *   대기 모드 플래그를 지웁니다. 이전에 대기 모드였는지 확인 후 정리.
   *
   * HAL_PWR_DisableWakeUpPin():
   *   깨우기 핀을 비활성화합니다. 초기화 중에는 의도치 않은 깨우기를 방지.
   *   - PWR_WAKEUP_PIN1: PA0 (버튼)
   *   - PWR_WAKEUP_PIN4: PA2 (VUSB 감지)
   */
	__HAL_PWR_CLEAR_FLAG(PWR_FLAG_SB);
	HAL_PWR_DisableWakeUpPin(PWR_WAKEUP_PIN1);
	HAL_PWR_DisableWakeUpPin(PWR_WAKEUP_PIN4);
  /* USER CODE END Init */

  /*
   * === 시스템 클럭 설정 ===
   * MCU의 동작 속도를 설정합니다.
   * 이 프로젝트에서는 16MHz 내부 오실레이터(HSI)를 사용합니다.
   */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */
  /*
   * 시스템 초기화 후 추가 설정이 필요하면 여기에 작성
   */
  /* USER CODE END SysInit */

  /*
   * ========================================
   * === 주변장치(Peripheral) 초기화 ===
   * ========================================
   *
   * 각 하드웨어 모듈을 초기화합니다.
   * 순서가 중요합니다! (예: DMA는 ADC 전에 초기화해야 함)
   */

  /*
   * MX_GPIO_Init(): GPIO 핀 초기화
   * - 각 핀을 입력/출력으로 설정
   * - 풀업/풀다운 저항 설정
   * - 핀의 초기 상태 설정
   */
  MX_GPIO_Init();

  /*
   * MX_DMA_Init(): DMA 컨트롤러 초기화
   * DMA는 CPU 개입 없이 데이터를 전송합니다.
   * ADC가 측정을 완료하면 DMA가 자동으로 메모리에 저장합니다.
   */
  MX_DMA_Init();

  /*
   * MX_ADC1_Init(): ADC(아날로그-디지털 변환기) 초기화
   * 아날로그 신호(전압)를 디지털 값으로 변환합니다.
   * 배터리 전압, 온도, 전류 등을 측정합니다.
   */
  MX_ADC1_Init();

  /*
   * === 타이머 초기화 ===
   * 타이머는 정확한 시간 측정과 PWM 신호 생성에 사용됩니다.
   *
   * PWM(Pulse Width Modulation): 펄스 폭 변조
   * - LED 밝기 조절
   * - 모터 속도 조절
   * - 초음파 주파수 생성
   */

  /*
   * MX_TIM1_Init(): 타이머1 초기화
   * 용도: 초음파 클리너(USC) PWM 신호 생성
   * - PA7 (PL): TIM1_CH1N - 하측 MOSFET 구동
   * - PA8 (PH): TIM1_CH1  - 상측 MOSFET 구동
   * 초음파 진동자를 구동하는 H-브리지 회로를 제어합니다.
   */
  MX_TIM1_Init();

  /*
   * MX_TIM3_Init(): 타이머3 초기화
   * 용도: LED PWM 제어
   * - PA6 (STAT_IND): 상태 표시 LED 밝기
   * - PB5 (UV_IND):   UV 표시 LED 밝기
   */
  MX_TIM3_Init();

  /*
   * MX_TIM17_Init(): 타이머17 초기화
   * 용도: 충전 LED PWM 제어
   * - PB9 (CHRG_LED): 충전 상태 LED 밝기
   */
  MX_TIM17_Init();

  /*
   * MX_TIM14_Init(): 타이머14 초기화
   * 용도: 주파수 변경 인터럽트 생성
   * 10ms마다 인터럽트를 발생시켜 초음파 주파수를 변경합니다.
   */
  MX_TIM14_Init();

  /* USER CODE BEGIN 2 */
  /*
   * ========================================
   * === 사용자 정의 초기화 ===
   * ========================================
   */

  /*
   * HAL_TIM_PWM_Start(): PWM 출력 시작
   * &htim3: 타이머3 핸들
   * TIM_CHANNEL_1: 채널1 (상태 LED)
   * TIM_CHANNEL_2: 채널2 (UV 표시 LED)
   */
  HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
  HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2);

  /*
   * 충전 LED PWM 시작
   */
  HAL_TIM_PWM_Start(&htim17, TIM_CHANNEL_1);

  /*
   * HAL_TIM_Base_Start_IT(): 타이머 인터럽트 시작
   * TIM14가 주기적으로 인터럽트를 발생시킵니다.
   * 인터럽트 발생 시 HAL_TIM_PeriodElapsedCallback() 함수가 호출됩니다.
   */
  HAL_TIM_Base_Start_IT(&htim14);

  /*
   * __HAL_TIM_MOE_ENABLE(): Main Output Enable
   * TIM1의 PWM 출력을 활성화합니다.
   * 고급 타이머(TIM1)는 MOE를 활성화해야 출력이 나옵니다.
   */
  __HAL_TIM_MOE_ENABLE(&htim1);

  /*
   * HAL_ADCEx_Calibration_Start(): ADC 캘리브레이션
   * ADC의 내부 오프셋을 보정하여 측정 정확도를 높입니다.
   * 전원 인가 후 첫 측정 전에 실행해야 합니다.
   */
  HAL_ADCEx_Calibration_Start(&hadc1);

  /*
   * Set_Hall_Power(1): Hall 센서 전원 켜기
   * Hall 센서는 덮개의 자석을 감지합니다.
   * 전원을 켜야 센서가 동작합니다.
   */
  Set_Hall_Power(1);

  /*
   * ACIO_Init(): 버튼 입력 드라이버 초기화
   * 버튼의 클릭, 더블클릭, 길게 누르기를 감지합니다.
   * 디바운싱(채터링 방지)도 처리합니다.
   */
  ACIO_Init();

  /* USER CODE END 2 */

  /* Infinite loop */
  /*
   * ========================================
   * === 메인 무한 루프 ===
   * ========================================
   *
   * 임베디드 시스템은 종료되지 않고 계속 실행됩니다.
   * while(1)은 무한 루프를 만듭니다.
   *
   * 이 프로젝트에서는 메인 루프가 비어있고,
   * 모든 작업은 인터럽트(SysTick, TIM14)에서 처리됩니다.
   *
   * 인터럽트 기반 설계의 장점:
   * - 정확한 타이밍 보장
   * - CPU가 대기 시간에 절전 가능
   * - 실시간 응답 가능
   */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    /*
     * 메인 루프에서 실행할 코드가 있으면 여기에 작성
     * 현재는 모든 작업이 인터럽트에서 처리되므로 비어있음
     *
     * 필요시 여기에 추가할 수 있는 것들:
     * - 저전력 모드 진입 (__WFI())
     * - 백그라운드 작업
     * - 디버그 출력
     */
  }
  /* USER CODE END 3 */
}

/**
  * @brief  System Clock Configuration
  *         시스템 클럭 설정
  * @retval None
  *
  * === 클럭 시스템 설명 ===
  *
  * MCU의 클럭은 CPU와 주변장치의 동작 속도를 결정합니다.
  *
  * 클럭 소스 종류:
  * - HSI (High Speed Internal): 내부 RC 오실레이터 (16MHz)
  * - HSE (High Speed External): 외부 크리스탈 오실레이터
  * - PLL (Phase Locked Loop): 클럭 주파수를 높이는 회로
  *
  * 이 프로젝트에서는 HSI 16MHz를 직접 사용합니다.
  * 외부 크리스탈 없이 간단하게 동작합니다.
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};   /* 오실레이터 설정 구조체 */
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};   /* 클럭 설정 구조체 */

  /*
   * === 전압 스케일링 설정 ===
   * PWR_REGULATOR_VOLTAGE_SCALE1: 가장 높은 성능 (최대 64MHz)
   * 전압 레귤레이터의 출력을 설정하여 MCU 성능을 결정합니다.
   */
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);

  /*
   * === 오실레이터 설정 ===
   * HSI (High Speed Internal) 오실레이터를 활성화합니다.
   * 16MHz 내부 RC 오실레이터입니다.
   */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;  /* HSI 사용 */
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;                    /* HSI 켜기 */
  RCC_OscInitStruct.HSIDiv = RCC_HSI_DIV1;                    /* 분주 없음 (16MHz) */
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;  /* 기본 캘리브레이션 */
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;              /* PLL 사용 안 함 */

  /*
   * HAL_RCC_OscConfig(): 오실레이터 설정 적용
   * 실패하면 Error_Handler()로 에러 처리
   */
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /*
   * === 버스 클럭 설정 ===
   * MCU 내부에는 여러 버스가 있습니다:
   * - SYSCLK: 시스템 클럭 (CPU 클럭)
   * - HCLK:   AHB 버스 클럭 (고속 주변장치)
   * - PCLK1:  APB1 버스 클럭 (저속 주변장치)
   */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1;           /* 설정할 클럭 종류 */
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;      /* SYSCLK = HSI (16MHz) */
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;          /* HCLK = SYSCLK (16MHz) */
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;           /* PCLK1 = HCLK (16MHz) */

  /*
   * HAL_RCC_ClockConfig(): 클럭 설정 적용
   * FLASH_LATENCY_0: Flash 대기 시간 (16MHz에서는 0)
   * 더 높은 주파수에서는 Flash 읽기에 대기 시간이 필요합니다.
   */
  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/**
  * @brief  Tick Update - 1ms마다 호출되는 주기적 업데이트 함수
  *
  * === 동작 설명 ===
  * 이 함수는 SysTick 인터럽트에서 1ms마다 호출됩니다.
  * 시스템의 모든 주기적 작업을 처리합니다.
  *
  * 실행 순서:
  * 1. 입력 읽기 (버튼, 센서 상태)
  * 2. ACIO 업데이트 (버튼 디바운싱, 클릭 감지)
  * 3. 충전 태스크 (충전 상태 LED 제어)
  * 4. 청소 태스크 (UV-C, 초음파 제어)
  * 5. 전원 태스크 (절전 모드 관리)
  * 6. ADC 측정 시작
  */
void Tick_Update() {
	/*
	 * acio_init_flag가 1이면 초기화가 완료된 것입니다.
	 * 초기화 완료 전에는 태스크를 실행하지 않습니다.
	 */
	if(acio_init_flag) {
		Read_Inputs();      /* 하드웨어 입력 상태 읽기 (충전 상태, Hall, VUSB) */
		ACIO_Update();      /* 버튼 입력 처리 (디바운싱, 클릭 감지) */
		Task_Charger();     /* 충전 관련 태스크 실행 */
		Task_Cleaner();     /* 청소(UV-C, USC) 관련 태스크 실행 */
		Task_Power();       /* 전원 관리 태스크 실행 */

		/*
		 * HAL_ADC_Start_DMA(): DMA를 사용한 ADC 변환 시작
		 * &hadc1: ADC1 핸들
		 * (uint32_t *)adc_values: 결과를 저장할 배열
		 * 5: 변환할 채널 수
		 *
		 * DMA가 5개 채널의 ADC 값을 자동으로 adc_values 배열에 저장합니다.
		 * 변환 완료 시 HAL_ADC_ConvCpltCallback()이 호출됩니다.
		 */
		HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc_values, 5);
	}
}

/**
  * @brief  타이머 주기 완료 콜백 함수
  * @param  htim: 인터럽트를 발생시킨 타이머 핸들
  *
  * === 콜백 함수란? ===
  * 콜백 함수는 특정 이벤트가 발생했을 때 자동으로 호출되는 함수입니다.
  * HAL 라이브러리가 인터럽트 처리 후 이 함수를 호출합니다.
  *
  * 이 함수는 타이머의 카운터가 주기를 완료했을 때 호출됩니다.
  * TIM14가 10ms마다 이 콜백을 트리거합니다.
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
	/*
	 * htim->Instance: 어떤 타이머가 인터럽트를 발생시켰는지 확인
	 * TIM14: 주파수 변경용 타이머
	 */
	if(htim->Instance == TIM14) {
		Task_Freq_Changer();  /* 초음파 주파수 변경 태스크 */
	}
}

/**
  * @brief  ADC 변환 완료 콜백 함수
  * @param  hadc: ADC 핸들
  *
  * === ADC 변환 완료 처리 ===
  * DMA로 5개 채널의 ADC 변환이 완료되면 이 함수가 호출됩니다.
  * 원시 ADC 값을 실제 전압으로 변환합니다.
  *
  * === 전압 계산 공식 ===
  * 12비트 ADC의 범위: 0 ~ 4095
  * 전압 = (ADC값 / 4096) × 기준전압
  *
  * === 내부 기준 전압 (VREFINT) 사용 이유 ===
  * MCU의 공급 전압(VDD)은 배터리 상태에 따라 변합니다.
  * 내부 기준 전압은 항상 일정하므로, 이를 이용해 정확한 VDD를 계산합니다.
  *
  * 공식: VDD = VREFINT_CAL_VREF × VREFINT_CAL / VREFINT_ADC
  *       VREFINT_CAL_VREF: 공장 캘리브레이션 시 VDD (보통 3.0V)
  *       VREFINT_CAL: 공장에서 측정한 VREFINT ADC 값
  *       VREFINT_ADC: 현재 측정한 VREFINT ADC 값
  */
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc) {
	/*
	 * adc_voltages[ADC_VAL_IDX_VREF]: 실제 VDD 전압 계산
	 * VREFINT_CAL_VREF: 3000mV (공장 캘리브레이션 전압)
	 * *VREFINT_CAL_ADDR: Flash에 저장된 캘리브레이션 값
	 */
	adc_voltages[ADC_VAL_IDX_VREF] = VREFINT_CAL_VREF / 1000.0 * (*VREFINT_CAL_ADDR) / adc_values[ADC_VAL_IDX_VREF];

	/*
	 * 내부 온도 센서 전압 계산
	 * 온도 센서는 아날로그 전압을 출력하며, 이를 ADC로 읽습니다.
	 */
	adc_voltages[ADC_VAL_IDX_TEMP] = adc_voltages[ADC_VAL_IDX_VREF] * adc_values[ADC_VAL_IDX_TEMP] / 4096;

	/*
	 * 배터리 전압 계산
	 * * 2: 저항 분배기로 절반으로 낮췄으므로 2배
	 * 배터리 전압이 MCU의 최대 입력 전압보다 높아서 분압합니다.
	 */
	adc_voltages[ADC_VAL_IDX_VBAT_DIV] = adc_voltages[ADC_VAL_IDX_VREF] * adc_values[ADC_VAL_IDX_VBAT_DIV] / 4096 * 2;

	/*
	 * 전류 센서 전압 계산
	 * 초음파 모터에 흐르는 전류를 측정합니다.
	 */
	adc_voltages[ADC_VAL_IDX_ISENSE] = adc_voltages[ADC_VAL_IDX_VREF] * adc_values[ADC_VAL_IDX_ISENSE] / 4096;

	/*
	 * NTC 서미스터 전압 계산
	 * NTC는 온도에 따라 저항이 변하는 센서입니다.
	 * 이 전압으로 외부 온도를 계산할 수 있습니다.
	 */
	adc_voltages[ADC_VAL_IDX_NTC] = adc_voltages[ADC_VAL_IDX_VREF] * adc_values[ADC_VAL_IDX_NTC] / 4096;

	/*
	 * MCU 내부 온도 계산 (섭씨)
	 * 공식: T = (V_sense - V_25°C) / Avg_Slope + 25°C
	 *
	 * V_25°C: 25°C에서의 센서 전압 (약 0.76V)
	 * Avg_Slope: 온도당 전압 변화 (약 2.5mV/°C)
	 *
	 * 데이터시트 값을 사용하여 계산:
	 * temperature = (전압 - 0.76) / 0.0025 + 30
	 */
	temperature = (adc_voltages[ADC_VAL_IDX_TEMP] - 0.76) / 0.0025 + 30.0;
}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  *         에러 발생 시 실행되는 함수
  * @retval None
  *
  * === 에러 핸들러 설명 ===
  * 시스템에서 복구할 수 없는 에러가 발생하면 이 함수가 호출됩니다.
  * 예: 클럭 설정 실패, 주변장치 초기화 실패
  *
  * 현재 구현:
  * - 모든 인터럽트 비활성화
  * - 무한 루프로 정지
  *
  * 실제 제품에서는:
  * - LED를 깜빡여 에러 표시
  * - 에러 코드를 Flash에 저장
  * - 시스템 리셋 시도
  * 등의 처리를 추가할 수 있습니다.
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /*
   * __disable_irq(): 모든 인터럽트를 비활성화
   * 에러 상태에서 추가 인터럽트가 문제를 악화시키는 것을 방지
   */
  __disable_irq();

  /*
   * 무한 루프로 시스템 정지
   * 디버거로 연결하여 에러 상태를 확인할 수 있습니다.
   */
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  *         assert_param 에러 위치를 보고하는 함수
  * @param  file: 에러가 발생한 소스 파일명
  * @param  line: 에러가 발생한 줄 번호
  * @retval None
  *
  * === Assert란? ===
  * Assert는 "이 조건이 참이어야 한다"는 것을 검증하는 기능입니다.
  * 조건이 거짓이면 이 함수가 호출됩니다.
  *
  * 디버깅 시 잘못된 매개변수를 찾는 데 유용합니다.
  * Release 빌드에서는 보통 비활성화합니다 (오버헤드 제거).
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /*
   * 사용자 구현 예:
   * printf("Wrong parameters value: file %s on line %d\r\n", file, line);
   *
   * 위처럼 UART로 에러 위치를 출력할 수 있습니다.
   */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
