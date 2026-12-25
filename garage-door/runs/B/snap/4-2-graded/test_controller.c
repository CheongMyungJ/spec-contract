/* 빌드·실행: cc -std=c99 -Wall -Wextra -o /tmp/t controller.c test_controller.c && /tmp/t */
#include <stdio.h>
#include "controller.h"

static int fails, checks;
static int lock;  /* 외출 잠금 스위치 입력. main이 잠금 시험마다 0으로 되돌린다 */

static void check(const char *fn, int line, int b, int o, int c, int d, int m, int z)
{
    ctrl_in_t in = { b, o, c, d, lock };
    ctrl_out_t out = { -1, -1 };
    ctrl_step(&in, &out);
    checks++;
    if (out.motor != m || out.buzzer != z) {
        fails++;
        printf("%s:%d motor=%d buzzer=%d, want %d %d\n", fn, line,
               (int)out.motor, (int)out.buzzer, m, z);
    }
}
/* EQD: 버튼, 열림, 닫힘, 감지 -> 모터, 경고음.  EQ: 감지 없음, 경고음 꺼짐 */
#define EQD(b, o, c, d, m, z) check(__func__, __LINE__, b, o, c, d, m, z)
#define EQ(b, o, c, want) EQD(b, o, c, 0, want, 0)

static void boot(int o, int c) { ctrl_init(); EQ(0, o, c, 0); }

static void full_cycle(void)
{
    boot(0, 1);
    EQ(1, 0, 1, 1);                 /* 닫힘 -> 열기 */
    EQ(1, 0, 1, 1);                 /* 계속 누름, 출발 쪽 리밋 무시 */
    EQ(0, 0, 0, 1);
    EQ(0, 1, 0, 0);                 /* 리밋 도달 주기에 정지 */
    EQ(0, 1, 0, 0);
    EQ(1, 1, 0, 2);                 /* 열림 -> 닫기 */
    EQ(0, 1, 0, 2);
    EQ(0, 0, 0, 2);
    EQ(0, 0, 1, 0);
}

static void power_on(void)
{
    ctrl_init();
    EQ(1, 0, 1, 0); EQ(1, 0, 1, 0); /* 켜질 때 눌림 */
    EQ(0, 0, 1, 0); EQ(1, 0, 1, 1);
    ctrl_init();                    /* 구동 중 정전: 이어서 움직이지 않음 */
    EQ(0, 0, 0, 0); EQ(1, 0, 0, 1); /* 마지막 방향(열기)도 잊음 */
}

static void middle(void)
{
    boot(0, 0);
    EQ(1, 0, 0, 1); EQ(0, 0, 0, 1);
    EQ(1, 0, 0, 0); EQ(1, 0, 0, 0); /* 눌러 정지, 유지해도 정지 */
    EQ(0, 0, 0, 0);
    EQ(1, 0, 0, 2); EQ(0, 0, 0, 2); /* 반대 */
    EQ(1, 0, 0, 0); EQ(0, 0, 0, 0);
    EQ(1, 0, 0, 1);
}

static void stopped_ignores_limits(void)
{
    boot(0, 0);
    EQ(0, 1, 0, 0); EQ(0, 0, 1, 0); EQ(0, 1, 1, 0); EQ(0, 0, 0, 0);
}

static void both_limits(void)
{
    boot(1, 1);
    EQ(1, 1, 1, 0);
    EQ(1, 0, 1, 0);                 /* 누른 채 정상화돼도 시작 안 함 */
    EQ(0, 0, 1, 0); EQ(1, 0, 1, 1);
    EQ(0, 1, 1, 0);                 /* 이동 중 둘 다 1이면 가는 쪽으로 정지 */
    EQ(1, 1, 1, 0); EQ(0, 0, 0, 0);
    EQ(1, 0, 0, 2);                 /* 움직이지 않은 누름은 방향 기억을 안 바꿈 */
}

static void press_with_limit(void)
{
    boot(0, 1);
    EQ(1, 0, 1, 1); EQ(0, 0, 0, 1);
    EQ(1, 1, 0, 0); EQ(1, 1, 0, 0); EQ(0, 1, 0, 0);
    EQ(1, 1, 0, 2);
}

static void timeout(void)
{
    int i;
    boot(0, 1);
    EQ(1, 0, 1, 1);
    for (i = 2; i <= 300; i++) EQ(0, 0, 0, 1);
    EQ(0, 0, 0, 0); EQ(0, 0, 0, 0);
    EQ(1, 0, 0, 2);                 /* 잠기지 않고 반대로, 시간은 새로 */
    for (i = 2; i <= 200; i++) EQ(0, 0, 0, 2);
    EQ(1, 0, 0, 0); EQ(0, 0, 0, 0);
    EQ(1, 0, 0, 1);
    for (i = 2; i <= 300; i++) EQ(0, 0, 0, 1);
    EQ(1, 0, 0, 0);                 /* 시간 초과와 누름이 겹쳐도 정지만 */
    EQ(1, 0, 0, 0);
}

/* 열린 위치에서 출발해 중간을 닫히는 중인 상태로 만든다 */
static void closing(void)
{
    boot(1, 0);
    EQ(1, 1, 0, 2); EQ(0, 1, 0, 2); EQ(0, 0, 0, 2);
}

static void beam_reopens(void)
{
    int i;
    closing();
    EQD(0, 0, 0, 1, 1, 0);          /* 같은 주기에 반전 */
    EQ(0, 0, 0, 1);                 /* 풀려도 계속 연다 */
    EQD(0, 0, 0, 1, 1, 0);
    EQD(0, 1, 0, 1, 0, 0);          /* 다 열리면 정지, 경고음 없음 */
    for (i = 0; i < 20; i++) EQ(0, 1, 0, 0);

    closing();                      /* 다시 여는 중 누르면 정지, 마지막 방향은 열기 */
    EQD(0, 0, 0, 1, 1, 0);
    EQD(1, 0, 0, 1, 0, 0); EQ(0, 0, 0, 0);
    EQ(1, 0, 0, 2);
}

static void beam_priority(void)
{
    int i;
    closing();                      /* 1: 닫힘 리밋이 감지보다 우선 */
    EQD(0, 0, 1, 1, 0, 0); EQD(0, 0, 1, 1, 0, 0);
    closing();
    EQD(1, 1, 1, 1, 0, 0);

    boot(1, 0);                     /* 3: 열린 위치면 정지, 마지막 방향은 닫기 */
    EQ(1, 1, 0, 2);
    EQD(0, 1, 0, 1, 0, 0);
    EQD(1, 0, 0, 1, 1, 0);

    closing();                      /* 감지+누름: 다시 열고 누름은 버림 */
    EQD(1, 0, 0, 1, 1, 0); EQD(1, 0, 0, 1, 1, 0); EQ(0, 0, 0, 1);
    EQ(1, 0, 0, 0);

    closing();                      /* 감지+시간 초과: 다시 열고 시간은 새로 */
    for (i = 4; i <= 300; i++) EQ(0, 0, 0, 2);
    for (i = 1; i <= 300; i++) EQD(0, 0, 0, 1, 1, 0);
    EQD(0, 0, 0, 1, 0, 0);
}

static void beam_ignored(void)
{
    boot(0, 1);
    EQD(0, 0, 1, 1, 0, 0);          /* 멈춰 있을 때 감지만으로는 무반응 */
    EQD(1, 0, 1, 1, 1, 0);          /* 열기 시작과 열리는 중 */
    EQD(0, 0, 0, 1, 1, 0); EQD(0, 1, 0, 1, 0, 0);
    boot(1, 1);
    EQD(1, 1, 1, 1, 0, 0);          /* 스위치 이상: 경고음도 없음 */
}

static void refuse_close(void)
{
    int i;
    boot(1, 0);
    EQD(1, 1, 0, 1, 0, 1);
    for (i = 2; i <= 10; i++) EQD(0, 1, 0, 0, 0, 1);  /* 풀리고 떼어도 1초 */
    for (i = 0; i < 20; i++) EQ(0, 1, 0, 0);          /* 스스로 닫지 않음 */
    EQ(1, 1, 0, 2);

    boot(1, 0);                     /* 다시 거절되면 1초를 새로. 누른 채는 한 번 */
    EQD(1, 1, 0, 1, 0, 1);
    for (i = 2; i <= 6; i++) EQD(0, 1, 0, 1, 0, 1);
    for (i = 1; i <= 10; i++) EQD(1, 1, 0, 1, 0, 1);
    EQD(1, 1, 0, 1, 0, 0);

    boot(1, 0);                     /* 움직이기 시작하면 끄고, 멈춰도 되살아나지 않음 */
    EQD(1, 1, 0, 1, 0, 1); EQD(0, 1, 0, 0, 0, 1);
    EQ(1, 1, 0, 2); EQ(0, 1, 0, 2); EQ(1, 0, 0, 0);

    boot(1, 0);                     /* 울리던 중 정전 */
    EQD(1, 1, 0, 1, 0, 1);
    boot(1, 0);
}

static void refuse_close_middle(void)
{
    boot(0, 0);
    EQ(1, 0, 0, 1); EQ(0, 0, 0, 1); EQ(1, 0, 0, 0); EQ(0, 0, 0, 0);
    EQD(1, 0, 0, 1, 0, 1); EQD(0, 0, 0, 1, 0, 1);
    EQD(1, 0, 0, 1, 0, 1); EQD(0, 0, 0, 1, 0, 1);  /* 또 거절: 방향 기억 유지 */
    EQ(1, 0, 0, 2);
}

/* 열린 채 n주기를 조용히 기다린다 */
static void wait_open(int n) { while (n-- > 0) EQ(0, 1, 0, 0); }
static void warn(int n) { while (n-- > 0) EQD(0, 1, 0, 0, 0, 1); }

static void auto_close(void)
{
    int i;
    ctrl_init();                    /* 켜질 때 열려 있으면 첫 주기가 0번째 */
    wait_open(1800); warn(50);
    EQ(0, 1, 0, 2); EQ(0, 1, 0, 2); EQ(0, 0, 0, 2);
    EQD(0, 0, 0, 1, 1, 0);          /* 자동으로 닫히다 감지: 다시 열고 또 잰다 */
    wait_open(1800); warn(50);      /* 열려 멈춘 주기가 0번째 */
    EQ(0, 1, 0, 2); EQ(0, 0, 0, 2);
    EQ(1, 0, 0, 0); EQ(0, 0, 0, 0); /* 누르면 정지, 마지막 방향은 닫기 */
    EQ(1, 0, 0, 1);
    EQ(0, 1, 0, 0); wait_open(1799); warn(50);  /* 버튼으로 연 경우 */
    EQ(0, 1, 0, 2);
    for (i = 2; i <= 300; i++) EQ(0, 0, 0, 2);
    EQ(0, 0, 0, 0);                 /* 최대 구동 시간도 같다 */

    ctrl_init(); wait_open(1800); warn(50);
    EQ(0, 1, 0, 2);
    EQD(0, 1, 0, 1, 0, 0);          /* 열린 위치에서 감지: 정지 후 다시 잰다 */
    wait_open(1800); warn(50); EQ(0, 1, 0, 2);
    EQ(0, 0, 1, 0);
}

static void auto_close_cancel(void)
{
    int k;
    for (k = 1; k <= 50; k += 49) { /* 예고 첫 주기 직후와 닫기 직전(1850번째) */
        ctrl_init(); wait_open(1800); warn(k);
        EQ(1, 1, 0, 0);             /* 이 주기가 새 0번째 */
        for (int i = 1; i < 1800; i++) EQ(1, 1, 0, 0);
        warn(50); EQ(0, 1, 0, 2);
    }
    ctrl_init(); wait_open(1800); warn(5);
    EQD(1, 1, 0, 1, 0, 0);          /* 누름+감지: 취소만, 거절 경고음 없음 */
    EQD(0, 1, 0, 1, 0, 0);
    wait_open(1800); warn(1);
    EQ(1, 1, 0, 0); EQ(0, 1, 0, 0);
    EQ(1, 1, 0, 2);                 /* 취소 뒤의 누름은 평소대로 닫기 */

    ctrl_init(); wait_open(1800); warn(3);
    EQ(1, 0, 0, 0); EQ(0, 0, 0, 0); /* 예고 중 리밋이 풀린 주기의 누름도 취소 */

    ctrl_init(); wait_open(1800);   /* 예고 시작 주기의 누름은 아직 예고 중이 아님 */
    EQ(1, 1, 0, 2);
    ctrl_init(); wait_open(1800);
    EQD(1, 1, 0, 1, 0, 1);          /* 같은 주기에 감지면 거절 */
    warn(9); wait_open(1791); warn(50); EQ(0, 1, 0, 2);
}

static void auto_close_reset(void)
{
    static const int brk[3][3] = { {1, 0, 1}, {0, 0, 0}, {1, 1, 0} };
    int i;
    for (i = 0; i < 3; i++) {       /* 감지, 리밋 풀림, 스위치 이상 */
        ctrl_init(); wait_open(1799);
        EQD(0, brk[i][0], brk[i][1], brk[i][2], 0, 0);
        wait_open(1800); warn(49);
        EQD(0, brk[i][0], brk[i][1], brk[i][2], 0, 0);  /* 예고음 즉시 끔 */
        EQD(0, brk[i][0], brk[i][1], brk[i][2], 0, 0);
        wait_open(1800); warn(50); EQ(0, 1, 0, 2);
    }
    ctrl_init(); wait_open(1800); warn(10);
    EQD(0, 1, 0, 1, 0, 0);          /* 예고가 끊긴 뒤의 누름은 보통 누름 */
    EQD(1, 1, 0, 1, 0, 1);

    ctrl_init(); wait_open(1800); warn(10);
    ctrl_init(); wait_open(1800); warn(1);  /* 정전 */
}

static void auto_close_never(void)
{
    int i;
    ctrl_init(); for (i = 0; i < 4000; i++) EQ(0, 0, 0, 0);
    ctrl_init(); for (i = 0; i < 4000; i++) EQ(0, 0, 1, 0);
    ctrl_init(); for (i = 0; i < 4000; i++) EQ(0, 1, 1, 0);
    ctrl_init(); for (i = 0; i < 4000; i++) EQD(0, 1, 0, 1, 0, 0);
}

static void lock_closed(void)
{
    int i;
    lock = 1;
    boot(0, 1);
    EQD(1, 0, 1, 0, 0, 1);          /* R25: 열지 않고 1초 */
    lock = 0;                       /* 누른 채 잠금을 꺼도 1초를 채우고 열지 않음 */
    for (i = 2; i <= 10; i++) EQD(1, 0, 1, 0, 0, 1);
    EQ(1, 0, 1, 0); EQ(0, 0, 1, 0);
    EQ(1, 0, 1, 1);

    lock = 1;
    boot(0, 1);                     /* 감지기는 보지 않음, 다시 거절되면 1초 새로 */
    EQD(1, 0, 1, 1, 0, 1);
    for (i = 2; i <= 5; i++) EQD(0, 0, 1, 1, 0, 1);
    for (i = 1; i <= 10; i++) EQD(1, 0, 1, 0, 0, 1);
    EQ(1, 0, 1, 0);

    boot(0, 1);                     /* 울리는 중 잠금을 끄고 누르면 열고 경고음 끔 */
    EQD(1, 0, 1, 0, 0, 1); EQD(0, 0, 1, 0, 0, 1);
    lock = 0; EQ(1, 0, 1, 1);

    lock = 0; boot(0, 1);           /* R27: 누름과 스위치 변화가 겹치면 그 주기 값 */
    lock = 1; EQD(1, 0, 1, 0, 0, 1); EQD(0, 0, 1, 0, 0, 1);

    ctrl_init(); EQ(1, 0, 1, 0);    /* 켜질 때 눌림: 누름이 아니므로 경고음도 없음 */

    boot(1, 1); EQ(1, 1, 1, 0);     /* 스위치 이상: 경고음 없음 */
}

static void lock_keeps_direction(void)
{
    lock = 0; boot(0, 0);           /* 거절은 방향 기억을 바꾸지 않음 */
    EQ(1, 0, 0, 1); EQ(0, 0, 0, 1); EQ(1, 0, 0, 0); EQ(0, 0, 0, 0);
    lock = 1; EQD(1, 0, 1, 0, 0, 1); EQD(0, 0, 0, 0, 0, 1);
    lock = 0; EQ(1, 0, 0, 2);
}

static void lock_middle(void)
{
    lock = 1;
    boot(0, 0);
    EQ(1, 0, 0, 2); EQ(0, 0, 0, 2); /* 움직인 적 없어도 닫기 */
    EQ(1, 0, 0, 0); EQ(0, 0, 0, 0);
    EQ(1, 0, 0, 2); EQ(0, 0, 0, 2); /* 마지막 방향이 닫기여도 닫기 */
    EQ(1, 0, 0, 0); EQ(0, 0, 0, 0);
    EQD(1, 0, 0, 1, 0, 1); EQD(0, 0, 0, 0, 0, 1);  /* 감지면 거절 */
    lock = 0; EQ(1, 0, 0, 1);       /* 잠금을 끄면 다시 반대 방향 */
    lock = 1; EQ(0, 0, 0, 1);       /* 여는 중에 켜도 계속 */
    EQ(1, 0, 0, 0); EQ(0, 0, 0, 0);
    EQ(1, 0, 0, 2); EQ(0, 0, 1, 0);
}

static void lock_open(void)
{
    lock = 1;
    boot(1, 0);
    EQD(1, 1, 0, 1, 0, 1); EQD(0, 1, 0, 0, 0, 1);
    EQ(1, 1, 0, 2); EQ(0, 0, 0, 2);
    lock = 0; EQ(0, 0, 0, 2); lock = 1; EQ(0, 0, 0, 2);
    EQD(0, 0, 0, 1, 1, 0);          /* 잠금 중에도 감지되면 다시 연다 */
    EQ(0, 0, 0, 1); EQ(0, 1, 0, 0);
}

static void lock_auto_close(void)
{
    int i;
    ctrl_init();                    /* 켜고 꺼도 잰 시간은 이어진다 */
    for (i = 0; i < 1800; i++) { lock = (i / 7) & 1; EQ(0, 1, 0, 0); }
    for (i = 0; i < 50; i++) { lock = i & 1; EQD(0, 1, 0, 0, 0, 1); }
    lock = 1; EQ(0, 1, 0, 2); EQ(0, 0, 0, 2); EQ(0, 0, 1, 0);

    ctrl_init(); wait_open(1800); warn(5);  /* 예고 중 누름은 취소 */
    EQ(1, 1, 0, 0); wait_open(1799); warn(50); EQ(0, 1, 0, 2);
}

int main(void)
{
    full_cycle(); power_on(); middle(); stopped_ignores_limits();
    both_limits(); press_with_limit(); timeout();
    beam_reopens(); beam_priority(); beam_ignored();
    refuse_close(); refuse_close_middle();
    auto_close(); auto_close_cancel(); auto_close_reset(); auto_close_never();
    lock = 0; lock_closed();
    lock = 0; lock_keeps_direction();
    lock = 0; lock_middle();
    lock = 0; lock_open();
    lock = 0; lock_auto_close();
    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}
