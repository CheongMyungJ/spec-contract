#ifndef CONTROLLER_H
#define CONTROLLER_H
#include <stdint.h>

/* 입력 */
typedef struct {
    int32_t btn_power;  /* 전원 버튼, 누르고 있는 동안 1, 아니면 0 */
    int32_t btn_espresso;  /* 에스프레소 버튼, 누르고 있는 동안 1, 아니면 0 */
    int32_t boiler_temp_dc;  /* 보일러 온도 센서 측정값, 0.1℃ 단위(930 = 93.0℃), -100~2000 */
    int32_t flow_dml;  /* 직전 100ms 동안 펌프를 지나간 물의 양, 0.1mL 단위, 0~20 */
    int32_t unit_at_home;  /* 추출 유닛 원위치 스위치, 1 = 원위치에 있음 */
    int32_t unit_at_press;  /* 추출 유닛 압착 위치 스위치, 1 = 압착 위치에 있음 */
    int32_t btn_hot_water;  /* 온수 버튼, 누르고 있는 동안 1, 아니면 0 */
    int32_t btn_steam;  /* 스팀 버튼, 누르고 있는 동안 1, 아니면 0 */
    int32_t tank_present;  /* 물통 장착 감지, 1 = 장착됨 */
    int32_t tank_level_ml;  /* 물통에 남은 물, mL, 0~1800 */
    int32_t tray_present;  /* 물받이 장착 감지, 1 = 장착됨 */
    int32_t tray_full;  /* 물받이 만수 감지, 1 = 가득 참 */
    int32_t grounds_present;  /* 찌꺼기통 장착 감지, 1 = 장착됨 */
    int32_t btn_americano;  /* 아메리카노 버튼, 누르고 있는 동안 1, 아니면 0 */
    int32_t strength;  /* 농도 다이얼 위치, 1 = 연하게, 2 = 보통, 3 = 진하게 */
    int32_t two_cup_sw;  /* 2잔 스위치, 0 = 1잔, 1 = 2잔 */
    int32_t btn_ack;  /* 확인 버튼, 누르고 있는 동안 1, 아니면 0 */
    int32_t btn_latte;  /* 라떼 버튼, 누르고 있는 동안 1, 아니면 0 */
    int32_t btn_milk_clean;  /* 우유 세척 버튼, 누르고 있는 동안 1, 아니면 0 */
    int32_t milk_present;  /* 우유통 장착 감지, 1 = 장착됨 */
    int32_t power_save_sw;  /* 절전 스위치, 0 = 꺼짐, 1 = 켜짐 */
    int32_t btn_descale;  /* 석회 제거 버튼, 누르고 있는 동안 1, 아니면 0 */
    int32_t btn_cancel;  /* 취소 버튼, 누르고 있는 동안 1, 아니면 0 */
} ctrl_in_t;

/* 출력 */
typedef struct {
    int32_t machine_state;  /* 기기 상태 표시, 0 = 꺼짐, 1 = 예열 중, 2 = 준비, 3 = 동작 중 */
    int32_t heater_on;  /* 보일러 히터, 0 = 끔, 1 = 켬 */
    int32_t grinder_on;  /* 원두 그라인더 모터, 0 = 정지, 1 = 회전 */
    int32_t unit_motor;  /* 추출 유닛 모터, 0 = 정지, 1 = 압착 방향, 2 = 원위치 방향 */
    int32_t pump_on;  /* 물 펌프, 0 = 정지, 1 = 가동 */
    int32_t valve_brew;  /* 추출 쪽 물 밸브, 0 = 닫힘, 1 = 열림 */
    int32_t valve_hot_water;  /* 온수 노즐 밸브, 0 = 닫힘, 1 = 열림 */
    int32_t valve_steam;  /* 스팀 밸브, 0 = 닫힘, 1 = 열림. 스팀은 보일러 압력으로 나오며 펌프와 무관함 */
    int32_t service_state;  /* 온수/스팀 상태 표시, 0 = 없음, 1 = 온수 나오는 중, 2 = 스팀 데우는 중, 3 = 스팀 준비, 4 = 스팀 분출 중, 5 = 추출 온도로 식히는 중 */
    int32_t need_water;  /* 물 보충 표시등, 0 = 꺼짐, 1 = 켜짐 */
    int32_t need_tray;  /* 물받이 표시등, 0 = 꺼짐, 1 = 켜짐 */
    int32_t need_grounds;  /* 찌꺼기통 비우기 표시등, 0 = 꺼짐, 1 = 켜짐 */
    int32_t drink_type;  /* 지금 만들고 있는 음료, 0 = 없음, 1 = 에스프레소, 2 = 아메리카노 */
    int32_t rinse_active;  /* 추출 쪽 헹굼 표시, 0 = 아님, 1 = 헹구는 중 */
    int32_t fault_code;  /* 고장 번호, 0 = 없음, 1 = 온도 센서 고장, 2 = 과열, 3 = 급수 이상, 4 = 추출 유닛 걸림 */
    int32_t valve_milk;  /* 우유 라인 밸브, 0 = 닫힘, 1 = 열림 */
    int32_t milk_state;  /* 우유 라인 상태 표시, 0 = 없음, 1 = 우유용 스팀 데우는 중, 2 = 우유 거품 나오는 중, 3 = 우유 라인 세척 중 */
    int32_t need_milk_clean;  /* 우유 세척 표시등, 0 = 꺼짐, 1 = 켜짐 */
    int32_t latte_active;  /* 라떼 제조 표시, 0 = 아님, 1 = 라떼 만드는 중(이때 drink_type은 0) */
    int32_t load_w;  /* 지금 켜져 있는 히터, 그라인더, 유닛 모터, 펌프의 소비 전력 합계, W, 0~1810 */
    int32_t need_descale;  /* 석회 제거 표시등, 0 = 꺼짐, 1 = 켜짐 */
    int32_t descale_state;  /* 석회 제거 진행 표시, 0 = 없음, 1 = 세정액 내보내는 중, 2 = 세정액 담가 두는 중, 3 = 새 물 기다리는 중, 4 = 새 물로 헹구는 중 */
    int32_t queue_count;  /* 예약된 잔 수, 0~2 */
} ctrl_out_t;

/* 전원이 들어올 때 한 번 불린다. */
void ctrl_init(void);

/* 100ms마다 한 번 불린다. in은 이번 주기의 입력, out에 이번 주기의 출력을 쓴다. */
void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out);

#endif
