/*******************************************************************************
 * @file    bsp.h
 * @brief   Board Support Package (BSP) - 하드웨어 제어 함수 헤더
 *
 * === BSP란? ===
 * BSP(Board Support Package)는 하드웨어를 직접 제어하는 함수들의 모음입니다.
 * 이 파일은 LED, 센서, 모터 등을 쉽게 제어할 수 있는 함수들을 정의합니다.
 *
 * === 왜 BSP를 사용하나요? ===
 * 1. 추상화: 하드웨어 세부사항을 숨기고 간단한 함수로 제공
 *    예: Set_UV_C(1) - GPIO 설정 대신 간단한 함수 호출
 *
 * 2. 유지보수: 하드웨어가 바뀌어도 BSP만 수정하면 됨
 *
 * 3. 가독성: 코드가 "무엇을 하는지" 명확하게 보여줌
 *    예: Set_Chrg_LED(500) vs __HAL_TIM_SET_COMPARE(&htim17, TIM_CHANNEL_1, 500)
 ******************************************************************************/

#pragma once  /* #ifndef/#define 대신 사용하는 중복 포함 방지 방법 */

#include "main.h"
#include "tim.h"

/*******************************************************************************
 * === ADC 채널 인덱스 정의 ===
 *
 * ADC는 여러 채널의 값을 배열에 순서대로 저장합니다.
 * 아래 상수들은 각 측정값이 배열의 어느 위치에 있는지 정의합니다.
 *
 * 사용 예:
 *   float battery_voltage = adc_voltages[ADC_VAL_IDX_VBAT_DIV];
 ******************************************************************************/

#define ADC_VAL_IDX_VBAT_DIV 0  /* 배터리 전압 (분압된 값) */
#define ADC_VAL_IDX_ISENSE 1   /* 전류 센서 값 */
#define ADC_VAL_IDX_TEMP 2     /* 내부 온도 센서 */
#define ADC_VAL_IDX_VREF 3     /* 내부 기준 전압 */
#define ADC_VAL_IDX_NTC 4      /* NTC 서미스터 (외부 온도) */

/*******************************************************************************
 * === NTC 온도 변환 매크로 ===
 *
 * NTC_TO_TEMP(x): NTC 전압을 온도로 변환하는 매크로
 *
 * @param x: NTC 서미스터의 전압 (V)
 * @return: 대략적인 온도 (°C)
 *
 * 이 공식은 특정 NTC 특성에 맞춰 조정된 선형 근사입니다.
 * 정확한 온도 측정이 필요하면 NTC의 데이터시트를 참조하여
 * Steinhart-Hart 방정식을 사용해야 합니다.
 ******************************************************************************/
#define NTC_TO_TEMP(x) (9.72763 * (3.1022 - x))

/*******************************************************************************
 * === 함수 선언 ===
 ******************************************************************************/

/**
 * @brief  상태 표시 LED 밝기 설정
 * @param  brightness: LED 밝기 (0~999)
 *         0 = 꺼짐, 999 = 최대 밝기
 *
 * PWM을 사용하여 LED의 밝기를 부드럽게 조절합니다.
 * TIM3 채널1을 사용합니다.
 */
void Set_Stat_LED(uint16_t brightness);

/**
 * @brief  충전 LED 밝기 설정
 * @param  brightness: LED 밝기 (0~999)
 *         0 = 꺼짐, 999 = 최대 밝기
 *
 * 충전 상태를 나타내는 LED의 밝기를 조절합니다.
 * TIM17 채널1을 사용합니다.
 */
void Set_Chrg_LED(uint16_t brightness);

/**
 * @brief  UV-C LED 켜기/끄기
 * @param  b: 1 = 켜기, 0 = 끄기
 *
 * UV-C LED는 자외선을 방출하여 세균을 죽입니다.
 * 주의: UV-C는 피부와 눈에 해로우므로 덮개가 닫혔을 때만 사용해야 합니다!
 */
void Set_UV_C(uint8_t b);

/**
 * @brief  UV 표시 LED 밝기 설정
 * @param  brightness: LED 밝기 (0~999)
 *
 * UV-C가 작동 중임을 사용자에게 알려주는 표시 LED입니다.
 * TIM3 채널2를 사용합니다.
 */
void Set_UV_IND(uint16_t brightness);

/**
 * @brief  초음파 클리너 주파수 설정
 * @param  pv: 프리로드 값 (타이머 주기)
 *
 * 초음파 주파수 = 클럭(16MHz) / pv
 * 예: pv=400이면 주파수 = 40kHz
 *
 * 주파수를 변화시키면 초음파 세척 효과가 향상됩니다.
 */
void Set_USC_Freq(uint16_t pv);

/**
 * @brief  초음파 클리너 켜기/끄기
 * @param  b: 1 = 켜기, 0 = 끄기
 *
 * 초음파 진동자를 구동하는 H-브리지를 제어합니다.
 * 켜면 TIM1의 PWM이 시작되고, 끄면 PWM이 정지됩니다.
 */
void Set_USC(uint8_t b);

/**
 * @brief  충전 활성화/비활성화
 * @param  b: 1 = 충전 활성화, 0 = 충전 비활성화
 *
 * 초음파 모드 사용 중에는 충전을 비활성화하여
 * 전원 간섭을 방지합니다.
 */
void Set_Charge_Enable(uint8_t b);

/**
 * @brief  초음파 출력 자동 조정
 * @param  intensity: 전류 센서 값 (A)
 *
 * 전류 값을 기반으로 초음파 출력을 자동으로 조절합니다.
 * 전류가 낮으면 진동자가 부하(물)에 닿지 않은 것으로 판단하여
 * PWM을 켜고, 전류가 높으면 PWM을 끕니다.
 *
 * 이렇게 하면 공진점 근처에서 안정적으로 동작합니다.
 */
void Update_USC(float intensity);

/**
 * @brief  Hall 센서 전원 켜기/끄기
 * @param  b: 1 = 전원 켜기, 0 = 전원 끄기
 *
 * Hall 센서는 전원을 공급해야 작동합니다.
 * 절전을 위해 필요할 때만 전원을 켭니다.
 */
void Set_Hall_Power(uint8_t b);

/**
 * @brief  NTC 온도 읽기
 * @return 온도 값 (현재 구현에서는 NTC 전압 반환)
 *
 * NTC 서미스터로 측정한 외부 온도를 반환합니다.
 */
float Get_Temperature();

/**
 * @brief  버튼 상태 읽기
 * @return GPIO_PIN_SET = 눌림, GPIO_PIN_RESET = 안눌림
 *
 * 현재 버튼이 눌려있는지 확인합니다.
 * 디바운싱은 ACIO 드라이버에서 처리합니다.
 */
GPIO_PinState Read_Button();

/**
 * @brief  Hall 센서 상태 읽기
 * @return GPIO_PIN_SET = 자석 감지됨 (덮개 닫힘)
 *         GPIO_PIN_RESET = 자석 없음 (덮개 열림)
 *
 * 덮개의 자석을 감지하여 덮개 상태를 확인합니다.
 */
GPIO_PinState Read_Hall();

/**
 * @brief  USB 연결 상태 읽기
 * @return GPIO_PIN_SET = USB 연결됨
 *         GPIO_PIN_RESET = USB 연결 안됨
 *
 * USB 전원이 공급되고 있는지 확인합니다.
 */
GPIO_PinState Read_VUSB();

/**
 * @brief  대기 모드(Standby) 진입
 *
 * MCU를 초저전력 대기 모드로 전환합니다.
 * 버튼을 누르거나 USB를 연결하면 깨어납니다.
 *
 * 대기 모드에서는:
 * - 대부분의 회로가 꺼져 전력 소비가 매우 낮음
 * - RAM 내용이 유지되지 않음 (리셋과 유사)
 * - 특정 핀(WAKEUP PIN)으로만 깨울 수 있음
 */
void Standby_Mode();
