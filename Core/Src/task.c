/*******************************************************************************
 * @file    task.c
 * @brief   태스크(Task) 관리 모듈 - 상태 머신 기반 기능 제어 구현
 *
 * === 이 파일의 역할 ===
 * 이 파일은 기기의 주요 기능을 상태 머신으로 구현합니다.
 * 각 태스크는 1ms마다 호출되어 현재 상태에 따른 동작을 수행합니다.
 *
 * === 상태 머신 구현 패턴 ===
 * 모든 태스크는 동일한 패턴을 따릅니다:
 *
 * void Task_Example() {
 *     switch(현재상태) {
 *         case 상태1:
 *             // 상태1에서 할 일
 *             // 조건에 따라 다른 상태로 전이
 *             break;
 *         case 상태2:
 *             ...
 *     }
 * }
 ******************************************************************************/

#include "task.h"

/*******************************************************************************
 * === extern 변수 (다른 파일에서 정의된 변수) ===
 ******************************************************************************/

/*
 * 버튼 입력 플래그 (acio_driver.c에서 정의)
 * button_short_wait: 짧게 누르기 감지됨
 * button_long_wait: 길게 누르기 감지됨
 */
extern uint8_t button_short_wait;
extern uint8_t button_long_wait;

/*
 * ADC 측정값 (main.c에서 정의)
 * adc_values: 원시 ADC 값 (0~4095)
 * adc_voltages: 전압으로 변환된 값 (V)
 */
extern uint16_t adc_values[5];
extern float adc_voltages[5];

/*
 * 초음파 저부하 카운터 (bsp.c에서 정의)
 * 초음파 진동자가 부하 없이 동작한 시간을 추적
 */
extern int32_t usc_underload_counter;

/*
 * ADC 핸들 (adc.c에서 정의)
 * ADC 캘리브레이션에 사용
 */
extern ADC_HandleTypeDef hadc1;

/*******************************************************************************
 * === 전역 변수 (이 파일에서 정의) ===
 ******************************************************************************/

/*
 * 각 태스크의 현재 상태를 저장하는 변수
 * 프로그램 시작 시 모두 INIT 상태로 초기화됨
 */
TASK_STATE_CHARGER s_chrg = TASK_CHARGER_INIT;       /* 충전 태스크 상태 */
TASK_STATE_CLEANER s_cln = TASK_CLEANER_INIT;        /* 청소 태스크 상태 */
TASK_STATE_POWER s_pwr = TASK_POWER_INIT;            /* 전원 태스크 상태 */
TASK_STATE_FREQ_CHANGER s_fchn = TASK_FREQ_CHANGER_INIT; /* 주파수 변경 태스크 상태 */

/*
 * 하드웨어 입력 상태 변수
 * Read_Inputs()에서 업데이트됨
 */
uint8_t charger_state;       /* 충전 IC 상태 (0: 충전중/미연결, 1: 충전완료) */
GPIO_PinState hall_state;    /* Hall 센서 (RESET: 덮개열림, SET: 덮개닫힘) */
GPIO_PinState vusb_state;    /* USB 전원 (RESET: 미연결, SET: 연결됨) */

/*
 * 초음파 주파수 관련 변수
 */
volatile uint16_t usc_freq = 400;  /* 현재 초음파 주파수 (타이머 프리로드 값) */
int32_t usc_cost = USC_COST;       /* 남은 초음파 사용 시간 (ms) */

/*******************************************************************************
 * === 입력 읽기 함수 ===
 ******************************************************************************/

/**
 * @brief  하드웨어 입력 상태 읽기
 *
 * 1ms마다 호출되어 센서와 입력 상태를 업데이트합니다.
 *
 * === 충전 상태 판단 ===
 * 충전 IC(예: TP4056)의 상태 핀:
 * - LOW (RESET): 충전 중
 * - HIGH (SET): 충전 완료 또는 미연결
 *
 * 삼항 연산자 설명:
 * (조건) ? 참일때값 : 거짓일때값
 *
 * GPIO_PIN_RESET == 0x01 ? 이면 charger_state = 0x01 (충전 중)
 */
void Read_Inputs() {
	/* 충전 상태 읽기: LOW면 1, HIGH면 0 */
	charger_state = HAL_GPIO_ReadPin(CHRG_STAT_1_GPIO_Port, CHRG_STAT_1_Pin) == GPIO_PIN_RESET ? 0x01 : 0x00;

	/* Hall 센서 상태 읽기 (덮개 감지) */
	hall_state = Read_Hall();

	/* USB 전원 상태 읽기 */
	vusb_state = Read_VUSB();
}

/*******************************************************************************
 * === 충전 태스크 ===
 ******************************************************************************/

/**
 * @brief  충전 태스크 - 충전 상태에 따른 LED 제어
 *
 * === 상태별 동작 ===
 *
 * INIT: 초기 상태 판단
 *   - charger=0, vusb=0 → IDLE (USB 미연결)
 *   - charger=1, vusb=1 → STANDBY (충전 완료)
 *   - charger=0, vusb=1 → CHARGING (충전 중)
 *
 * IDLE: USB 미연결 상태
 *   - LED 꺼짐
 *   - USB 연결 대기
 *
 * CHARGING: 충전 중
 *   - LED "숨쉬기" 효과 (밝아졌다 어두워지는 반복)
 *   - 충전 완료되면 STANDBY로 전이
 *
 * STANDBY: 충전 완료
 *   - LED 최대 밝기 유지
 *
 * === static 변수 ===
 * static: 함수가 끝나도 값이 유지됨
 * dir: 밝기 변화 방향 (1=증가, 0=감소)
 * val: 현재 LED 밝기 (0~999)
 */
void Task_Charger() {
	static volatile uint8_t dir = 1;   /* 밝기 변화 방향 */
	static volatile uint16_t val = 0;  /* 현재 밝기 값 */


	/*
	 * switch-case: 현재 상태에 따라 다른 코드 실행
	 * switch(변수) { case 값1: ... break; case 값2: ... break; }
	 */
	switch(s_chrg) {
		/*
		 * INIT 상태: 초기화
		 * 시스템 시작 시 현재 충전 상태를 확인하고 적절한 상태로 전이
		 */
		case TASK_CHARGER_INIT:
			if(charger_state == 0 && vusb_state == 0) s_chrg = TASK_CHARGER_IDLE_ENTRY;
			else if(charger_state == 1 && vusb_state == 1) s_chrg = TASK_CHARGER_STANDBY_ENTRY;
			else if(charger_state == 0 && vusb_state == 1) s_chrg = TASK_CHARGER_CHARGING_ENTRY;
			break;

		/*
		 * IDLE_ENTRY 상태: 대기 상태로 진입
		 * LED를 부드럽게 끔 (페이드 아웃)
		 * val이 0이 될 때까지 1ms마다 1씩 감소
		 */
		case TASK_CHARGER_IDLE_ENTRY:
			if(val > 0) --val;           /* val = val - 1 */
			else s_chrg = TASK_CHARGER_IDLE;  /* val이 0이면 IDLE로 전이 */
			Set_Chrg_LED(val);           /* LED 밝기 적용 */
			break;

		/*
		 * IDLE 상태: USB 미연결 대기
		 * LED는 꺼진 상태, USB 연결을 감지하면 상태 전이
		 */
		case TASK_CHARGER_IDLE:
			if(charger_state == 1 && vusb_state == 1) s_chrg = TASK_CHARGER_STANDBY_ENTRY;
			else if(charger_state == 0 && vusb_state == 1) s_chrg = TASK_CHARGER_CHARGING_ENTRY;
			break;

		/*
		 * CHARGING_ENTRY 상태: 충전 상태로 진입
		 * 숨쉬기 효과를 위해 방향을 초기화
		 */
		case TASK_CHARGER_CHARGING_ENTRY:
			dir = 1;  /* 밝아지는 방향으로 시작 */
			s_chrg = TASK_CHARGER_CHARGING;
			break;

		/*
		 * CHARGING 상태: 충전 중
		 * LED가 0→999→0→999... 반복 (숨쉬기 효과)
		 *
		 * dir=1: 밝아지는 중 (val 증가)
		 * dir=0: 어두워지는 중 (val 감소)
		 */
		case TASK_CHARGER_CHARGING:
			if(dir == 1) {
				if(val < 999) ++val;     /* 밝기 증가 */
				else dir = 0;            /* 최대치 도달하면 방향 전환 */
			}
			else {
				if(val > 0) --val;       /* 밝기 감소 */
				else dir = 1;            /* 최소치 도달하면 방향 전환 */
			}
			Set_Chrg_LED(val);

			/* 상태 변화 확인 */
			if(charger_state == 0 && vusb_state == 0) s_chrg = TASK_CHARGER_IDLE_ENTRY;
			else if(charger_state == 1 && vusb_state == 1) s_chrg = TASK_CHARGER_STANDBY_ENTRY;
			break;

		/*
		 * STANDBY_ENTRY 상태: 충전 완료 상태로 진입
		 * LED를 부드럽게 켬 (페이드 인)
		 */
		case TASK_CHARGER_STANDBY_ENTRY:
			if(val < 999) ++val;
			else s_chrg = TASK_CHARGER_STANDBY;
			Set_Chrg_LED(val);
			break;

		/*
		 * STANDBY 상태: 충전 완료
		 * LED 최대 밝기 유지, USB 분리 또는 재충전 시작 감지
		 */
		case TASK_CHARGER_STANDBY:
			if(charger_state == 0 && vusb_state == 0) s_chrg = TASK_CHARGER_IDLE_ENTRY;
			else if(charger_state == 0 && vusb_state == 1) s_chrg = TASK_CHARGER_CHARGING_ENTRY;
			break;
	}
}

/*******************************************************************************
 * === 청소 태스크 ===
 ******************************************************************************/

/**
 * @brief  청소 태스크 - UV-C 살균 및 초음파 세척 제어
 *
 * === 청소 모드 결정 로직 ===
 *
 * 버튼을 누르면:
 * 1. USB 연결 + 30초 이상 쿨다운 → 초음파 세척 모드
 * 2. 덮개 닫힘 → UV-C 살균 모드
 * 3. 그 외 → 조건 미충족 (깜빡임 후 종료)
 *
 * === 안전 기능 ===
 * - UV-C: 덮개 열림 → 즉시 중지
 * - UV-C: 배터리 3.5V 이하 → 중지
 * - USC: NTC 온도 이상 → 중지
 * - USC: USB 분리 → 중지
 * - USC: 사용 시간 소진 → 중지
 *
 * === static 지역 변수 ===
 * ind_val: UV 표시 LED 밝기
 * stat_val: 상태 표시 LED 밝기
 * timer: 청소 타이머 (밀리초)
 * counter: 깜빡임 카운터
 * stat_dir: 상태 LED 밝기 변화 방향
 */
void Task_Cleaner() {
	static uint16_t ind_val = 0;    /* UV 표시 LED 밝기 */
	static uint16_t stat_val = 0;   /* 상태 표시 LED 밝기 */
	static int32_t timer = 0;       /* 청소 타이머 */
	static uint16_t counter = 0;    /* 깜빡임 카운터 */
	static uint8_t stat_dir = 1;    /* LED 밝기 방향 */
	static uint16_t scan_tick = 0;  /* 주파수 스캔 틱 (미사용) */

	/*
	 * 초음파 쿨다운 카운터 증가
	 * USC가 동작하지 않을 때만 usc_cost가 회복됩니다.
	 * 이는 초음파 진동자의 과열을 방지합니다.
	 */
	if(usc_cost < USC_COST && s_cln != TASK_CLEANER_CLEAN_USC) ++usc_cost;

	switch(s_cln) {
		/*
		 * INIT 상태: 초기화
		 * 충전 활성화하고 대기 상태로 전이
		 */
		case TASK_CLEANER_INIT:
			Set_Charge_Enable(1);      /* 충전 활성화 */
			s_cln = TASK_CLEANER_IDLE;
			break;

		/*
		 * IDLE 상태: 대기
		 * 버튼 입력을 기다림
		 * - 짧게 누르기 → 청소 시작
		 * - 길게 누르기 → 배터리 확인
		 */
		case TASK_CLEANER_IDLE:
			Set_Charge_Enable(1);  /* 대기 중에는 충전 활성화 */

			if(button_short_wait == 1) {
				/* 짧게 누르기: 청소 시작 */
				s_cln = TASK_CLEANER_CLEAN_ENTRY;
				HAL_ADCEx_Calibration_Start(&hadc1);  /* ADC 재캘리브레이션 */
				button_short_wait = 0;  /* 플래그 클리어 */
				button_long_wait = 0;
			}
			else if(button_long_wait == 1) {
				/* 길게 누르기: 배터리 확인 */
				s_cln = TASK_CLEANER_BATT_CHECK;
				button_short_wait = 0;
				button_long_wait = 0;
			}
			break;

		/*
		 * CLEAN_ENTRY 상태: 청소 모드 결정
		 *
		 * 조건 우선순위:
		 * 1. USB 연결 + 쿨다운 완료 → 초음파 모드
		 * 2. 덮개 닫힘 → UV-C 모드
		 * 3. 그 외 → 조건 미충족
		 */
		case TASK_CLEANER_CLEAN_ENTRY:
			if(vusb_state == GPIO_PIN_SET && usc_cost > (30 * 1000)) {
				/*
				 * 초음파 세척 모드 진입 조건:
				 * - USB 연결됨
				 * - 30초 이상 쿨다운 완료 (과열 방지)
				 */
				s_cln = TASK_CLEANER_CLEAN_USC;
				timer = 5 * 60 * 1000;  /* 5분 타이머 */
				stat_dir = 1;
				scan_tick = 0;
			}
			else if(hall_state == GPIO_PIN_RESET) {
				/*
				 * UV-C 살균 모드 진입 조건:
				 * - 덮개가 닫혀있음 (자석 감지 안됨 = 안전)
				 *
				 * 주의: hall_state RESET = 덮개 닫힘
				 *       (Hall 센서 특성에 따라 반전될 수 있음)
				 */
				s_cln = TASK_CLEANER_CLEAN_UV;
				timer = 5 * 60 * 1000;  /* 5분 타이머 */
				stat_dir = 1;
				ind_val = 999;   /* UV 표시 LED 최대 */
				stat_val = 999;  /* 상태 LED 최대 */
				Set_UV_C(1);     /* UV-C LED 켜기 */
			}
			else {
				/*
				 * 청소 조건 미충족
				 * LED 5번 깜빡이고 종료
				 */
				counter = 5;
				timer = 100;
				s_cln = TASK_CLEANER_CLEAN_DONE;
			}
			break;

		/*
		 * CLEAN_UV 상태: UV-C 살균 진행 중
		 *
		 * 종료 조건:
		 * - 버튼 누름 (사용자 중지)
		 * - 타이머 만료 (5분)
		 * - 덮개 열림 (안전)
		 * - 배터리 저전압 (3.5V 이하)
		 */
		case TASK_CLEANER_CLEAN_UV:
			if(button_short_wait == 1 || timer == 0 || hall_state == GPIO_PIN_SET || adc_voltages[ADC_VAL_IDX_VBAT_DIV] < 3.5) {
				/* 종료 조건 충족 */
				counter = 5;
				timer = 100;
				s_cln = TASK_CLEANER_CLEAN_DONE;
			}
			else {
				--timer;  /* 타이머 감소 */
			}
			break;

		/*
		 * CLEAN_USC 상태: 초음파 세척 진행 중
		 *
		 * 동작:
		 * - 충전 비활성화 (전원 간섭 방지)
		 * - 전류 피드백으로 초음파 출력 조절
		 * - 상태 LED 숨쉬기 효과
		 * - 덮개 닫히면 UV-C도 함께 켜기
		 */
		case TASK_CLEANER_CLEAN_USC:
			Set_Charge_Enable(0);  /* 충전 비활성화 */

			/*
			 * 전류 피드백 기반 초음파 제어
			 * adc_voltages[ADC_VAL_IDX_ISENSE]: 전류 센서 전압
			 */
			Update_USC(adc_voltages[ADC_VAL_IDX_ISENSE]);

			/* 상태 LED 숨쉬기 효과 (3배 빠른 속도) */
			if(stat_dir == 1) {
				if(stat_val < 999) stat_val += 3;
				else stat_dir = 0;
			}
			else {
				if(stat_val > 0) stat_val -= 3;
				else stat_dir = 1;
			}

			/*
			 * 덮개 감지에 따른 UV-C 제어
			 * 덮개가 닫히면 UV-C도 함께 켜서 이중 세척
			 */
			if(hall_state == GPIO_PIN_RESET) {
				ind_val = 999;
				Set_UV_C(1);   /* UV-C 켜기 */
			}
			else {
				ind_val = 0;
				Set_UV_C(0);   /* UV-C 끄기 */
			}

			/*
			 * 종료 조건 확인
			 * - NTC 온도 이상 (전압 0.80V 이하 = 고온)
			 * - 버튼 누름
			 * - USB 분리
			 * - 사용 시간 소진
			 */
			if(adc_voltages[ADC_VAL_IDX_NTC] < 0.80 || button_short_wait == 1 || vusb_state == GPIO_PIN_RESET || usc_cost == 0) {
				counter = 5;
				timer = 100;
				Update_USC(0.9);  /* 높은 전류로 USC 끄기 신호 */
				s_cln = TASK_CLEANER_CLEAN_DONE;
			}
			else {
				--timer;
				--usc_cost;  /* 사용 시간 감소 */
			}

			break;

		/*
		 * CLEAN_DONE 상태: 청소 완료
		 * - 모든 출력 끄기
		 * - LED 깜빡임으로 완료 표시
		 */
		case TASK_CLEANER_CLEAN_DONE:
			Set_Charge_Enable(1);  /* 충전 재활성화 */
			ind_val = 0;
			Set_USC(0);   /* 초음파 끄기 */
			Set_UV_C(0);  /* UV-C 끄기 */

			if(timer == 0) {
				/*
				 * LED 깜빡임 (100ms 간격)
				 * counter & 0x01: counter가 홀수면 1, 짝수면 0
				 */
				if(--counter & 0x01) {
					stat_val = 999;  /* LED 켜기 */
				}
				else {
					stat_val = 0;    /* LED 끄기 */
				}
				timer = 100;
			}
			else --timer;

			/* 깜빡임 완료 후 대기 상태로 */
			if(counter == 0) {
				s_cln = TASK_CLEANER_IDLE;
				button_short_wait = 0;
				button_long_wait = 0;
			}
			break;

		/*
		 * BATT_CHECK 상태: 배터리 확인
		 * (현재는 즉시 IDLE로 복귀, 추후 기능 추가 가능)
		 */
		case TASK_CLEANER_BATT_CHECK:
			s_cln = TASK_CLEANER_IDLE;
			break;
	}

	/* 매 호출마다 LED 밝기 적용 */
	Set_Stat_LED(stat_val);
	Set_UV_IND(ind_val);
}

/*******************************************************************************
 * === 전원 태스크 ===
 ******************************************************************************/

/**
 * @brief  전원 관리 태스크 - 절전 모드 관리
 *
 * === 동작 원리 ===
 * 10초간 활동이 없으면 대기 모드로 진입합니다.
 *
 * "활동"의 정의:
 * - 충전 중 (IDLE 아님)
 * - 청소 중 (IDLE 아님)
 * - 초음파 쿨다운 중 (usc_cost < USC_COST)
 *
 * 활동이 감지되면 타이머가 리셋됩니다.
 */
void Task_Power() {
	static uint16_t timer = 0;  /* 절전 타이머 (ms) */

	switch(s_pwr) {
		/*
		 * INIT 상태: 초기화
		 * 10초(10000ms) 타이머 설정
		 */
		case TASK_POWER_INIT:
			timer = 10000;
			s_pwr = TASK_POWER_WFIDLE;
			break;

		/*
		 * WFIDLE 상태: 대기 중
		 * - 활동이 있으면 타이머 리셋
		 * - 타이머가 0이 되면 절전 모드 진입
		 */
		case TASK_POWER_WFIDLE:
			if(timer > 0) {
				/*
				 * 활동 감지 시 타이머 리셋
				 * - 충전 태스크가 IDLE가 아니면 (충전 중)
				 * - 청소 태스크가 IDLE가 아니면 (청소 중)
				 * - 초음파 쿨다운 중이면
				 */
				if(s_chrg != TASK_CHARGER_IDLE || s_cln != TASK_CLEANER_IDLE || usc_cost != USC_COST) {
					timer = 10000;  /* 10초로 리셋 */
				}
				--timer;
			}
			else {
				/* 타이머 만료: 절전 모드로 전이 */
				s_pwr = TASK_POWER_STANDBY;
			}
			break;

		/*
		 * STANDBY 상태: 절전 모드 진입
		 * Standby_Mode()를 호출하면 MCU가 대기 모드로 진입합니다.
		 * 깨어나면 리셋되어 main()부터 다시 시작합니다.
		 */
		case TASK_POWER_STANDBY:
			Standby_Mode();  /* 대기 모드 진입 (bsp.c) */
			break;
	}
}

/*******************************************************************************
 * === 주파수 변경 태스크 ===
 ******************************************************************************/

/**
 * @brief  주파수 변경 태스크 - 초음파 주파수 스윕
 *
 * 이 태스크는 TIM14 인터럽트에서 10ms마다 호출됩니다.
 * (다른 태스크는 SysTick에서 1ms마다 호출)
 *
 * === 주파수 스윕의 효과 ===
 *
 * 1. 공진점 유지: 온도/부하 변화에도 효율적 동작
 * 2. 세척 효과 향상: 다양한 주파수가 다양한 크기의 기포 생성
 * 3. 균일한 세척: 특정 주파수에서만 강한 세척 방지
 *
 * === 주파수 계산 ===
 * PWM 주파수 = 16MHz / ar_value
 *
 * ar_init = 381 → 약 42kHz
 * 범위: 371~391 → 약 41~43kHz
 */
void Task_Freq_Changer() {
	/*
	 * const: 상수 선언 (값이 변하지 않음)
	 *
	 * 주석 처리된 값들은 다른 진동자용 테스트 값입니다.
	 * 사용하는 초음파 진동자에 맞게 조정해야 합니다.
	 */
	const uint16_t ar_init = 381;   /* 중심 주파수 */
//	const uint16_t ar_init = 492;  /* 대체 값 1 */
//	const uint16_t ar_init = 532;  /* 대체 값 2 */
	const uint16_t ar_max = ar_init + 10;  /* 상한 */
	const uint16_t ar_min = ar_init - 10;  /* 하한 */

	switch(s_fchn) {
		/*
		 * INIT 상태: 초기화
		 * 중심 주파수로 시작
		 */
		case TASK_FREQ_CHANGER_INIT:
			usc_freq = ar_init;
			s_fchn = TASK_FREQ_CHANGER_RISING;
			Set_USC_Freq(usc_freq);
			break;

		/*
		 * RISING 상태: 주파수 상승 중
		 * 매 호출(10ms)마다 주파수 값 1 증가
		 * 상한 도달 시 하강으로 전환
		 */
		case TASK_FREQ_CHANGER_RISING:
			if(++usc_freq >= ar_max) {  /* 증가 후 상한 확인 */
				s_fchn = TASK_FREQ_CHANGER_FALLING;
			}
			Set_USC_Freq(usc_freq);
			break;

		/*
		 * FALLING 상태: 주파수 하강 중
		 * 매 호출(10ms)마다 주파수 값 1 감소
		 * 하한 도달 시 상승으로 전환
		 */
		case TASK_FREQ_CHANGER_FALLING:
			if(--usc_freq <= ar_min) {  /* 감소 후 하한 확인 */
				s_fchn = TASK_FREQ_CHANGER_RISING;
			}
			Set_USC_Freq(usc_freq);
			break;
	}
}
