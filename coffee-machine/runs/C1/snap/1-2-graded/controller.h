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
} ctrl_in_t;

/* 출력 */
typedef struct {
    int32_t machine_state;  /* 기기 상태 표시, 0 = 꺼짐, 1 = 예열 중, 2 = 준비, 3 = 동작 중 */
    int32_t heater_on;  /* 보일러 히터, 0 = 끔, 1 = 켬 */
    int32_t grinder_on;  /* 원두 그라인더 모터, 0 = 정지, 1 = 회전 */
    int32_t unit_motor;  /* 추출 유닛 모터, 0 = 정지, 1 = 압착 방향, 2 = 원위치 방향 */
    int32_t pump_on;  /* 물 펌프, 0 = 정지, 1 = 가동 */
    int32_t valve_brew;  /* 추출 쪽 물 밸브, 0 = 닫힘, 1 = 열림 */
} ctrl_out_t;

/* 전원이 들어올 때 한 번 불린다. */
void ctrl_init(void);

/* 100ms마다 한 번 불린다. in은 이번 주기의 입력, out에 이번 주기의 출력을 쓴다. */
void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out);

#endif
