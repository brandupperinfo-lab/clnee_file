/**
 * @file acio_driver.c
 * @brief ACIO 버튼 입력 드라이버 구현 파일
 *
 * ============================================================================
 *                              이 파일의 역할
 * ============================================================================
 *
 * 이 파일은 버튼 입력을 처리하는 코드입니다.
 *
 * 【주요 기능】
 *
 * 1. 버튼 디바운싱 (Debouncing)
 *    - 버튼의 기계적 떨림을 필터링
 *    - 30ms 동안 안정된 신호만 인식
 *
 * 2. 짧은 클릭 감지
 *    - 버튼을 짧게 눌렀다 뗀 것을 감지
 *    - 청소 시작/정지에 사용
 *
 * 3. 긴 누름(롱프레스) 감지
 *    - 버튼을 1초 이상 누르고 있는 것을 감지
 *    - 전원 ON/OFF에 사용
 *
 * 【버튼 이벤트 흐름】
 *
 *    사용자가 버튼 누름
 *           ↓
 *    ACIO_Update()가 주기적으로 상태 확인
 *           ↓
 *    디바운싱 처리 (30ms 대기)
 *           ↓
 *    ┌─────────────────────────────────────┐
 *    │ 버튼을 얼마나 오래 눌렀나?          │
 *    ├─────────────────────────────────────┤
 *    │ 짧게 (<300ms)    │ 길게 (≥1초)     │
 *    │       ↓          │       ↓          │
 *    │ Click_Callback   │ Long_Callback    │
 *    │ 또는             │                  │
 *    │ After_Release    │                  │
 *    └─────────────────────────────────────┘
 *           ↓
 *    button_short_wait 또는 button_long_wait 플래그 설정
 *           ↓
 *    Task들이 플래그를 확인하고 동작 수행
 *
 * ============================================================================
 */

#include "acio_driver.h"

/* ============================================================================
 *                              전역 변수 선언
 * ============================================================================ */

/**
 * @brief 로직 입력 핸들 (Logic Input Handle)
 *
 * 버튼의 현재 상태를 읽는 함수를 담고 있는 구조체입니다.
 * - get_state: 버튼 상태를 읽는 함수 포인터
 *
 * "핸들(Handle)"이란?
 * - 어떤 자원(여기서는 버튼)을 제어하기 위한 정보를 담은 구조체
 * - 마치 문 손잡이(handle)처럼, 이것을 통해 버튼에 접근함
 */
LogicInput_HandleTypeDef hli_button;

/**
 * @brief N번째 입력 컨트롤러 핸들
 *
 * 버튼 입력의 모든 상태를 관리하는 구조체입니다.
 * - 디바운싱 상태
 * - 눌린 시간 카운터
 * - 연속 클릭 횟수
 * - 콜백 함수들
 *
 * "Nth"는 N번째를 의미 (1st, 2nd, ... nth)
 * - 싱글클릭, 더블클릭 등 연속 클릭을 감지하기 위함
 */
NthInputController_HandleTypeDef hnic_button;

/**
 * @brief 짧은 클릭 대기 플래그
 *
 * volatile 키워드 설명:
 * - 이 변수가 프로그램의 다른 곳(인터럽트 등)에서 변경될 수 있음을 알림
 * - 컴파일러가 이 변수를 최적화하지 않도록 함
 * - 항상 메모리에서 직접 값을 읽어옴
 *
 * 값의 의미:
 * - 0: 짧은 클릭 없음
 * - 1: 짧은 클릭 발생! (다른 코드에서 처리 후 0으로 리셋)
 */
volatile uint8_t button_short_wait = 0;

/**
 * @brief 긴 누름 대기 플래그
 *
 * 값의 의미:
 * - 0: 긴 누름 없음
 * - 1: 긴 누름 발생! (1초 이상 눌림, 다른 코드에서 처리 후 0으로 리셋)
 */
volatile uint8_t button_long_wait = 0;

/**
 * @brief ACIO 초기화 완료 플래그
 *
 * - 0: 아직 초기화 안됨
 * - 1: 초기화 완료됨
 *
 * 다른 코드에서 ACIO가 준비되었는지 확인할 때 사용
 */
uint8_t acio_init_flag = 0;

/* ============================================================================
 *                              함수 구현부
 * ============================================================================ */

/**
 * @brief ACIO 드라이버 초기화
 *
 * 버튼 입력 시스템을 설정하고 시작합니다.
 * 이 함수는 시스템 시작 시 한 번만 호출됩니다.
 */
void ACIO_Init() {
	/* -------------------------------------------------------------------------
	 * 1단계: 로직 입력 핸들 설정
	 * -------------------------------------------------------------------------
	 * 버튼 상태를 읽는 함수를 지정합니다.
	 * 나중에 컨트롤러가 버튼 상태를 알고 싶을 때 이 함수를 호출합니다.
	 */
	hli_button.get_state = ACIO_Read_Button;

	/* -------------------------------------------------------------------------
	 * 2단계: 컨트롤러 설정값 지정
	 * -------------------------------------------------------------------------
	 */
	NthInputController_ConfigTypeDef cfgnic;

	/* 디바운스 시간: 30 tick (약 30ms)
	 * - 버튼을 누른 후 30ms 동안 안정되어야 "진짜 눌림"으로 인식
	 * - 이보다 짧은 신호는 노이즈로 무시
	 */
	cfgnic.debounce_tick = 30;

	/* 이벤트 간격: 10 tick (약 10ms)
	 * - 롱프레스 중 콜백을 호출하는 간격
	 * - 10ms마다 Long_Callback이 호출됨
	 */
	cfgnic.event_interval_tick = 10;

	/* 최대 연속 클릭 횟수: 2회
	 * - 싱글클릭(1회)과 더블클릭(2회)까지 감지
	 * - 트리플클릭 이상은 더블클릭으로 처리됨
	 */
	cfgnic.max_nth = 2;

	/* 버튼 입력 핸들 연결
	 * - 이 컨트롤러가 어떤 버튼을 관리할지 지정
	 */
	cfgnic.hli = &hli_button;

	/* -------------------------------------------------------------------------
	 * 3단계: 콜백 함수 등록
	 * -------------------------------------------------------------------------
	 * 각 이벤트가 발생했을 때 호출될 함수를 지정합니다.
	 */
	NthInputController_CallbackTypeDef cbnic;

	/* 클릭 콜백: 버튼을 눌렀다 뗐을 때 */
	cbnic.nth_clicked = ACIO_Button_Click_Callback;

	/* 롱프레스 콜백: 버튼을 오래 누르고 있을 때 (주기적 호출) */
	cbnic.nth_long_pressed = ACIO_Button_Long_Callback;

	/* 릴리즈 후 콜백: 버튼에서 손을 뗀 직후 */
	cbnic.nth_after_released = ACIO_Button_After_Release_Callback;

	/* -------------------------------------------------------------------------
	 * 4단계: 컨트롤러에 설정과 콜백 적용 후 초기화
	 * -------------------------------------------------------------------------
	 */
	ACIO_NthInputController_SetConfig(&hnic_button, &cfgnic);
	ACIO_NthInputController_SetCallback(&hnic_button, &cbnic);
	ACIO_NthInputController_Init(&hnic_button);

	/* 초기화 완료 표시 */
	acio_init_flag = 1;
}

/**
 * @brief ACIO 상태 업데이트
 *
 * 버튼 상태를 확인하고 이벤트를 처리합니다.
 * 이 함수는 메인 루프에서 계속 호출되어야 합니다.
 *
 * 내부에서 하는 일:
 * 1. 버튼의 현재 상태 읽기 (ACIO_Read_Button 호출)
 * 2. 디바운싱 로직 실행
 * 3. 눌린 시간 카운트
 * 4. 조건 충족 시 콜백 함수 호출
 */
void ACIO_Update() {
	ACIO_NthInputController_Update(&hnic_button);
}

/**
 * @brief 버튼 상태 읽기
 *
 * GPIO에서 버튼 핀의 물리적 상태를 읽어서 반환합니다.
 *
 * @return ACIO_InputState 버튼의 현재 상태
 *         - ACIO_INPUTSTATE_PRESSED: 버튼이 눌려있음 (GPIO_PIN_SET)
 *         - ACIO_INPUTSTATE_RELEASED: 버튼이 눌려있지 않음 (GPIO_PIN_RESET)
 *
 * 참고: Read_Button()은 bsp.c에 정의된 함수로,
 *       실제로 GPIO 핀을 읽어오는 역할을 합니다.
 */
ACIO_InputState ACIO_Read_Button() {
	/* 삼항 연산자 설명:
	 * 조건 ? 참일때값 : 거짓일때값
	 *
	 * Read_Button()이 GPIO_PIN_SET(1, 눌림)을 반환하면 PRESSED 반환
	 * 그렇지 않으면 RELEASED 반환
	 */
	return Read_Button() == GPIO_PIN_SET ? ACIO_INPUTSTATE_PRESSED : ACIO_INPUTSTATE_RELEASED;
}

/**
 * @brief 버튼 클릭 콜백 함수
 *
 * 버튼을 클릭(짧게 눌렀다 뗌)했을 때 자동으로 호출됩니다.
 *
 * @param nth 연속 클릭 횟수
 *            - nth=1: 싱글클릭
 *            - nth=2: 더블클릭
 *
 * 동작: 싱글클릭(nth=1)일 때 button_short_wait 플래그를 1로 설정합니다.
 *       이 플래그는 Task들이 확인하여 청소 시작/정지 등의 동작을 수행합니다.
 */
void ACIO_Button_Click_Callback(unsigned char nth) {
	if(nth == 1) {
		/* 싱글클릭 감지 → 짧은 클릭 플래그 설정 */
		button_short_wait = 1;
	}
}

/**
 * @brief 버튼 롱프레스 콜백 함수
 *
 * 버튼을 오래 누르고 있을 때 주기적으로 호출됩니다.
 * (event_interval_tick=10ms 간격으로 호출)
 *
 * @param nth  연속 클릭 횟수
 * @param iter 롱프레스 반복 횟수
 *             - 10ms마다 1씩 증가
 *             - iter=100이면 1000ms(1초) 동안 누른 것
 *
 * 동작: 1초 이상(iter >= 100) 눌렀을 때 button_long_wait 플래그를 1로 설정합니다.
 *       이 플래그는 Task_Power가 확인하여 전원 ON/OFF를 수행합니다.
 */
void ACIO_Button_Long_Callback(unsigned char nth, unsigned short iter) {
	if(nth == 1 && iter >= 100) {
		/* 1초 이상 길게 누름 감지 → 긴 누름 플래그 설정 */
		button_long_wait = 1;
	}
}

/**
 * @brief 버튼 릴리즈 후 콜백 함수
 *
 * 버튼에서 손을 뗀 직후 호출됩니다.
 *
 * @param nth  연속 클릭 횟수
 * @param iter 버튼을 누르고 있던 시간 (10ms 단위)
 *             - iter < 30이면 300ms 미만 동안 눌렀던 것
 *
 * 동작: 짧은 시간(300ms 미만) 눌렀다 뗀 경우,
 *       Click_Callback에서 처리되지 않았을 수 있으므로
 *       여기서도 짧은 클릭으로 처리합니다.
 *
 * 왜 이 콜백이 필요한가?
 * - Click_Callback은 "눌렀다 뗐을 때" 호출되지만,
 *   타이밍에 따라 호출되지 않을 수 있음
 * - 이 콜백은 "뗐을 때" 확실히 호출되므로 백업 역할을 함
 */
void ACIO_Button_After_Release_Callback(unsigned char nth, unsigned short iter) {
	if(nth == 1 && iter < 30) {
		/* 300ms 미만의 짧은 누름 → 짧은 클릭으로 처리 */
		button_short_wait = 1;
	}

}
