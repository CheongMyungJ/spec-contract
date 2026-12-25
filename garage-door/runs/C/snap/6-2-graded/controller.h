#ifndef CONTROLLER_H
#define CONTROLLER_H
#include <stdint.h>

/* 입력 */
typedef struct {
    int32_t btn;  /* 리모컨 버튼 상태, 0=떼어져 있음, 1=눌려 있음 */
    int32_t lim_open;  /* 열림 리밋 스위치, 1=문이 완전히 열린 위치에 있음, 0=아님 */
    int32_t lim_close;  /* 닫힘 리밋 스위치, 1=문이 완전히 닫힌 위치에 있음, 0=아님 */
    int32_t beam_blocked;  /* 문 아래쪽 적외선 감지기, 0=아무것도 없음, 1=무언가 감지됨 */
    int32_t lock_sw;  /* 외출 잠금 스위치, 0=꺼짐, 1=켜짐 */
} ctrl_in_t;

/* 출력 */
typedef struct {
    int32_t motor;  /* 문 모터 구동, 0=정지, 1=여는 방향, 2=닫는 방향 */
    int32_t buzzer;  /* 경고음, 0=꺼짐, 1=울림 */
    int32_t light;  /* 차고 조명, 0=꺼짐, 1=켜짐 */
    int32_t fault_led;  /* 고장 램프, 0=꺼짐, 1=켜짐 */
} ctrl_out_t;

/* 전원이 켜질 때 한 번 불린다. */
void ctrl_init(void);

/* 100ms마다 한 번 불린다. in은 이번 주기의 입력, out에 이번 주기의 출력을 쓴다. */
void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out);

#endif
