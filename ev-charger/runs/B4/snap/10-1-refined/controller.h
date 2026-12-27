#ifndef CONTROLLER_H
#define CONTROLLER_H
#include <stdint.h>

/* 입력 */
typedef struct {
    int32_t car_a;  /* 커넥터 A에 꽂힌 차의 상태. 0 차 없음, 1 꽂혀 있으나 아직 전기를 받을 준비가 안 됨, 2 충전을 요구함, 3 다 참 */
    int32_t start_btn_a;  /* 커넥터 A의 시작 버튼. 누르고 있는 동안 1, 아니면 0 */
    int32_t stop_btn_a;  /* 커넥터 A의 정지 버튼. 누르고 있는 동안 1, 아니면 0 */
    int32_t cable_a_da;  /* 커넥터 A에 꽂힌 케이블이 버티는 전류, 0.1A, 60~320 */
    int32_t meas_a_da;  /* 커넥터 A의 차가 실제로 쓰고 있는 전류의 측정값, 0.1A, 0~400 */
    int32_t home_limit_da;  /* 집 전체(다른 전기 제품과 충전기를 합친 것)에 허용된 전류 한도, 0.1A, 0~1000 */
    int32_t home_load_da;  /* 충전기를 뺀 집 안의 다른 전기 제품이 쓰는 전류의 합, 0.1A, 0~1000. 센서가 이상하면 이 범위를 벗어난 값이 들어옴 */
    int32_t car_b;  /* 커넥터 B에 꽂힌 차의 상태. 0 차 없음, 1 꽂혀 있으나 아직 전기를 받을 준비가 안 됨, 2 충전을 요구함, 3 다 참 */
    int32_t start_btn_b;  /* 커넥터 B의 시작 버튼. 누르고 있는 동안 1, 아니면 0 */
    int32_t stop_btn_b;  /* 커넥터 B의 정지 버튼. 누르고 있는 동안 1, 아니면 0 */
    int32_t cable_b_da;  /* 커넥터 B에 꽂힌 케이블이 버티는 전류, 0.1A, 60~320 */
    int32_t meas_b_da;  /* 커넥터 B의 차가 실제로 쓰고 있는 전류의 측정값, 0.1A, 0~400 */
    int32_t clock_min;  /* 현재 시각, 자정부터 지난 분, 0~1439 */
    int32_t sched_on_a;  /* 커넥터 A의 예약 설정. 1 켜짐, 0 꺼짐 */
    int32_t sched_start_a_min;  /* 커넥터 A의 예약 시작 시각, 자정부터 지난 분, 0~1439 */
    int32_t sched_end_a_min;  /* 커넥터 A의 예약 끝 시각, 자정부터 지난 분, 0~1439. 시작 시각보다 작으면 다음 날의 시각 */
    int32_t sched_on_b;  /* 커넥터 B의 예약 설정. 1 켜짐, 0 꺼짐 */
    int32_t sched_start_b_min;  /* 커넥터 B의 예약 시작 시각, 자정부터 지난 분, 0~1439 */
    int32_t sched_end_b_min;  /* 커넥터 B의 예약 끝 시각, 자정부터 지난 분, 0~1439. 시작 시각보다 작으면 다음 날의 시각 */
    int32_t card_id;  /* 충전기에 하나 있는 카드 리더에 지금 대고 있는 카드. 0 없음, 1~50 등록된 카드의 번호, 99 등록되지 않은 카드 */
    int32_t leak_a;  /* 커넥터 A의 누설 전류 감지. 1 감지됨, 0 정상 */
    int32_t temp_a_dc;  /* 커넥터 A의 온도, 0.1도, -400~1500 */
    int32_t leak_b;  /* 커넥터 B의 누설 전류 감지. 1 감지됨, 0 정상 */
    int32_t temp_b_dc;  /* 커넥터 B의 온도, 0.1도, -400~1500 */
    int32_t reset_btn;  /* 충전기에 하나 있는 고장 리셋 버튼. 누르고 있는 동안 1, 아니면 0 */
    int32_t solar_on_a;  /* 커넥터 A의 태양광 모드 설정. 1 켜짐, 0 꺼짐 */
    int32_t solar_on_b;  /* 커넥터 B의 태양광 모드 설정. 1 켜짐, 0 꺼짐 */
    int32_t solar_spare_da;  /* 태양광 발전에서 집 안의 다른 전기 제품이 쓰고 남은 전류, 0.1A, 0~500. 차에 주는 전류는 빼지 않은 값 */
    int32_t prio_btn_a;  /* 커넥터 A의 우선 충전 버튼. 누르고 있는 동안 1, 아니면 0 */
    int32_t prio_btn_b;  /* 커넥터 B의 우선 충전 버튼. 누르고 있는 동안 1, 아니면 0 */
    int32_t saved_ok;  /* 정전 직전의 기록이 있는지. 1 있음, 0 없음(처음 켬 또는 기록이 깨짐). saved_로 시작하는 값과 outage_min은 전원이 켜진 뒤 계속 같은 값으로 들어옴 */
    int32_t outage_min;  /* 전기가 끊겨 있던 시간, 분, 0~10000. saved_ok가 1일 때만 의미가 있음 */
    int32_t saved_lamp_a;  /* 정전 직전 출력 lamp_a의 표시등 값, 0~4 */
    int32_t saved_user_a;  /* 정전 직전 출력 user_a의 카드 번호 값, 0~50 */
    int32_t saved_prio_a;  /* 정전 직전 출력 prio_a의 우선 충전 값, 0/1 */
    int32_t saved_fault_a;  /* 정전 직전 출력 fault_a의 고장 표시 값, 0~2 */
    int32_t saved_need_reset_a;  /* 정전 직전 출력 need_reset_a의 리셋 대기 값, 0/1 */
    int32_t saved_lamp_b;  /* 정전 직전 출력 lamp_b의 표시등 값, 0~4 */
    int32_t saved_user_b;  /* 정전 직전 출력 user_b의 카드 번호 값, 0~50 */
    int32_t saved_prio_b;  /* 정전 직전 출력 prio_b의 우선 충전 값, 0/1 */
    int32_t saved_fault_b;  /* 정전 직전 출력 fault_b의 고장 표시 값, 0~2 */
    int32_t saved_need_reset_b;  /* 정전 직전 출력 need_reset_b의 리셋 대기 값, 0/1 */
    int32_t service_key;  /* 정비 열쇠. 1 돌려져 있음, 0 아님 */
    int32_t test_btn_a;  /* 커넥터 A의 시험 버튼. 누르고 있는 동안 1, 아니면 0 */
    int32_t test_btn_b;  /* 커넥터 B의 시험 버튼. 누르고 있는 동안 1, 아니면 0 */
} ctrl_in_t;

/* 출력 */
typedef struct {
    int32_t relay_a;  /* 커넥터 A의 전원 릴레이. 1 붙음(전기가 통함), 0 떨어짐 */
    int32_t offer_a_da;  /* 커넥터 A의 차에 써도 된다고 알려 주는 최대 전류, 0.1A, 0~320. 0은 전류를 주지 않음 */
    int32_t lamp_a;  /* 커넥터 A의 표시등. 0 꺼짐, 1 차가 꽂혀 있음, 2 충전 중, 3 완료, 4 기다리는 중 */
    int32_t relay_b;  /* 커넥터 B의 전원 릴레이. 1 붙음(전기가 통함), 0 떨어짐 */
    int32_t offer_b_da;  /* 커넥터 B의 차에 써도 된다고 알려 주는 최대 전류, 0.1A, 0~320. 0은 전류를 주지 않음 */
    int32_t lamp_b;  /* 커넥터 B의 표시등. 0 꺼짐, 1 차가 꽂혀 있음, 2 충전 중, 3 완료, 4 기다리는 중 */
    int32_t card_msg;  /* 카드 리더의 안내. 0 없음, 1 카드를 받아들임, 2 카드를 거절함 */
    int32_t lock_a;  /* 커넥터 A의 잠금 장치. 1 잠김(차에서 뺄 수 없음), 0 풀림 */
    int32_t user_a;  /* 커넥터 A에 인증되어 있는 카드의 번호, 1~50. 0은 없음 */
    int32_t lock_b;  /* 커넥터 B의 잠금 장치. 1 잠김(차에서 뺄 수 없음), 0 풀림 */
    int32_t user_b;  /* 커넥터 B에 인증되어 있는 카드의 번호, 1~50. 0은 없음 */
    int32_t fault_a;  /* 커넥터 A의 고장 표시. 0 없음, 1 누설, 2 과열 */
    int32_t need_reset_a;  /* 커넥터 A가 사람의 리셋을 기다리는 상태인지. 1 기다림, 0 아님 */
    int32_t fault_b;  /* 커넥터 B의 고장 표시. 0 없음, 1 누설, 2 과열 */
    int32_t need_reset_b;  /* 커넥터 B가 사람의 리셋을 기다리는 상태인지. 1 기다림, 0 아님 */
    int32_t prio_a;  /* 커넥터 A에 우선 충전이 걸려 있는지. 1 걸림, 0 아님 */
    int32_t prio_b;  /* 커넥터 B에 우선 충전이 걸려 있는지. 1 걸림, 0 아님 */
    int32_t service_on;  /* 정비 모드인지. 1 정비 모드, 0 아님 */
    int32_t test_on_a;  /* 커넥터 A에서 시험 전류를 내보내는 중인지. 1 시험 중, 0 아님 */
    int32_t test_on_b;  /* 커넥터 B에서 시험 전류를 내보내는 중인지. 1 시험 중, 0 아님 */
} ctrl_out_t;

/* 전원이 들어올 때 한 번 불린다. */
void ctrl_init(void);

/* 100ms마다 한 번 불린다. in은 이번 주기의 입력, out에 이번 주기의 출력을 쓴다. */
void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out);

#endif
