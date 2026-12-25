/* 빌드·실행: cc -std=c99 -Wall -Wextra -o /tmp/t controller.c test_controller.c && /tmp/t */
#include <stdio.h>
#include "controller.h"

static int fails, checks;
static int light;  /* 직전 주기의 조명 출력 */
static int fault; /* 고장 램프 기대값. 고장 시험이 바꾼다 */
static int lock;  /* 외출 잠금 스위치 입력. main이 잠금 시험마다 0으로 되돌린다 */

static void check(const char *fn, int line, int b, int o, int c, int d, int m, int z)
{
    ctrl_in_t in = { b, o, c, d, lock };
    ctrl_out_t out = { -1, -1, -1, -1 };
    ctrl_step(&in, &out);
    checks++;
    if (out.motor != m || out.buzzer != z) {
        fails++;
        printf("%s:%d motor=%d buzzer=%d, want %d %d\n", fn, line,
               (int)out.motor, (int)out.buzzer, m, z);
    }
    if (out.fault_led != fault) {
        fails++;
        printf("%s:%d fault_led=%d, want %d\n", fn, line, (int)out.fault_led, fault);
    }
    light = (int)out.light;         /* 모든 시험에서: 0/1만 쓰고, 움직이면 켜짐 */
    if ((light != 0 && light != 1) || (m != 0 && light != 1)) {
        fails++;
        printf("%s:%d light=%d (motor=%d)\n", fn, line, light, m);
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
    for (i = 1; i <= 299; i++) EQ(0, 0, 0, 1);
    EQ(1, 0, 0, 0); EQ(0, 0, 0, 0); /* 300번째(딱 30초)의 누름은 보통 정지 */
    EQ(1, 0, 0, 2);                 /* 시간은 새로 */
    for (i = 2; i <= 200; i++) EQ(0, 0, 0, 2);
    EQ(1, 0, 0, 0); EQ(0, 0, 0, 0);
    EQ(1, 0, 0, 1);
    for (i = 1; i <= 300; i++) EQ(0, 0, 0, 1);
    EQ(0, 1, 0, 0);                 /* 301번째라도 리밋에 닿으면 고장이 아님 */
    EQ(1, 1, 0, 2);
    for (i = 1; i <= 300; i++) EQ(0, 0, 0, 2);
    EQD(1, 0, 1, 1, 0, 0);          /* 닫힘 리밋이 감지·누름·시간보다 우선 */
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
    for (i = 3; i <= 300; i++) EQ(0, 0, 0, 2);
    for (i = 0; i <= 300; i++) EQD(i == 0, 0, 0, 1, 1, 0);
    fault = 1; EQD(0, 0, 0, 1, 0, 0);  /* 다시 연 시간도 넘으면 고장 */
    fault = 0;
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
    wait_open(3000); warn(50);
    EQ(0, 1, 0, 2); EQ(0, 1, 0, 2); EQ(0, 0, 0, 2);
    EQD(0, 0, 0, 1, 1, 0);          /* 자동으로 닫히다 감지: 다시 열고 또 잰다 */
    wait_open(3000); warn(50);      /* 열려 멈춘 주기가 0번째 */
    EQ(0, 1, 0, 2); EQ(0, 0, 0, 2);
    EQ(1, 0, 0, 0); EQ(0, 0, 0, 0); /* 누르면 정지, 마지막 방향은 닫기 */
    EQ(1, 0, 0, 1);
    EQ(0, 1, 0, 0); wait_open(2999); warn(50);  /* 버튼으로 연 경우 */
    EQ(0, 1, 0, 2);
    for (i = 1; i <= 300; i++) EQ(0, 0, 0, 2);
    fault = 1; EQ(0, 0, 0, 0);      /* 최대 구동 시간도 같다 */
    fault = 0;

    ctrl_init(); wait_open(3000); warn(50);
    EQ(0, 1, 0, 2);
    EQD(0, 1, 0, 1, 0, 0);          /* 열린 위치에서 감지: 정지 후 다시 잰다 */
    wait_open(3000); warn(50); EQ(0, 1, 0, 2);
    EQ(0, 0, 1, 0);
}

static void auto_close_cancel(void)
{
    int k;
    for (k = 1; k <= 50; k += 49) { /* 예고 첫 주기 직후와 닫기 직전(3050번째) */
        ctrl_init(); wait_open(3000); warn(k);
        EQ(1, 1, 0, 0);             /* 이 주기가 새 0번째 */
        for (int i = 1; i < 3000; i++) EQ(1, 1, 0, 0);
        warn(50); EQ(0, 1, 0, 2);
    }
    ctrl_init(); wait_open(3000); warn(5);
    EQD(1, 1, 0, 1, 0, 0);          /* 누름+감지: 취소만, 거절 경고음 없음 */
    EQD(0, 1, 0, 1, 0, 0);
    wait_open(3000); warn(1);
    EQ(1, 1, 0, 0); EQ(0, 1, 0, 0);
    EQ(1, 1, 0, 2);                 /* 취소 뒤의 누름은 평소대로 닫기 */

    ctrl_init(); wait_open(3000); warn(3);
    EQ(1, 0, 0, 0); EQ(0, 0, 0, 0); /* 예고 중 리밋이 풀린 주기의 누름도 취소 */

    ctrl_init(); wait_open(3000);   /* 예고 시작 주기의 누름은 아직 예고 중이 아님 */
    EQ(1, 1, 0, 2);
    ctrl_init(); wait_open(3000);
    EQD(1, 1, 0, 1, 0, 1);          /* 같은 주기에 감지면 거절 */
    warn(9); wait_open(2991); warn(50); EQ(0, 1, 0, 2);
}

static void auto_close_reset(void)
{
    static const int brk[3][3] = { {1, 0, 1}, {0, 0, 0}, {1, 1, 0} };
    int i;
    for (i = 0; i < 3; i++) {       /* 감지, 리밋 풀림, 스위치 이상 */
        ctrl_init(); wait_open(2999);
        EQD(0, brk[i][0], brk[i][1], brk[i][2], 0, 0);
        wait_open(3000); warn(49);
        EQD(0, brk[i][0], brk[i][1], brk[i][2], 0, 0);  /* 예고음 즉시 끔 */
        EQD(0, brk[i][0], brk[i][1], brk[i][2], 0, 0);
        wait_open(3000); warn(50); EQ(0, 1, 0, 2);
    }
    ctrl_init(); wait_open(3000); warn(10);
    EQD(0, 1, 0, 1, 0, 0);          /* 예고가 끊긴 뒤의 누름은 보통 누름 */
    EQD(1, 1, 0, 1, 0, 1);

    ctrl_init(); wait_open(3000); warn(10);
    ctrl_init(); wait_open(3000); warn(1);  /* 정전 */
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
    for (i = 0; i < 3000; i++) { lock = (i / 7) & 1; EQ(0, 1, 0, 0); }
    for (i = 0; i < 50; i++) { lock = i & 1; EQD(0, 1, 0, 0, 0, 1); }
    lock = 1; EQ(0, 1, 0, 2); EQ(0, 0, 0, 2); EQ(0, 0, 1, 0);

    ctrl_init(); wait_open(3000); warn(5);  /* 예고 중 누름은 취소 */
    EQ(1, 1, 0, 0); wait_open(2999); warn(50); EQ(0, 1, 0, 2);
}

static void want_light(const char *fn, int line, int want)
{
    checks++;
    if (light != want) {
        fails++;
        printf("%s:%d light=%d, want %d\n", fn, line, light, want);
    }
}
#define L(want) want_light(__func__, __LINE__, want)
/* n주기 동안 같은 입력, 정지·경고음 꺼짐, 조명은 want */
#define HOLD(n, o, c, d, want) \
    do { for (int i_ = 0; i_ < (n); i_++) { EQD(0, o, c, d, 0, 0); L(want); } } while (0)

/* 예고 n주기: 1초 켜고 1초 끄기 */
static void warn_blink(int n)
{
    for (int i = 0; i < n; i++) { EQD(0, 1, 0, 0, 0, 1); L((i / 10) % 2 == 0); }
}

static void light_hold(void)
{
    int i;
    boot(0, 1); L(0);
    EQ(1, 0, 1, 1); L(1); EQ(0, 0, 0, 1); L(1);
    HOLD(600, 1, 0, 0, 1);          /* 리밋으로 멈춘 주기가 0번째 */
    HOLD(2400, 1, 0, 0, 0);
    warn_blink(50);
    EQ(0, 1, 0, 2); L(1); EQ(0, 0, 0, 2); L(1);
    HOLD(600, 0, 1, 0, 1); HOLD(50, 0, 1, 0, 0);

    EQ(1, 0, 1, 1); EQ(0, 0, 0, 1);
    EQ(1, 0, 0, 0); L(1);           /* 누름으로 정지 */
    HOLD(598, 0, 0, 0, 1);
    EQ(1, 0, 0, 2); L(1);           /* 1분이 차기 직전에 다시 움직임 */
    EQD(0, 0, 0, 1, 1, 0); L(1);    /* 방향 전환 */
    HOLD(600, 1, 0, 0, 1); HOLD(5, 1, 0, 0, 0);

    boot(0, 0); EQ(1, 0, 0, 1);     /* 최대 구동 시간으로 정지 */
    for (i = 1; i <= 300; i++) EQ(0, 0, 0, 1);
    fault = 1; HOLD(600, 0, 0, 0, 1); HOLD(5, 0, 0, 0, 0);
    fault = 0;

    boot(1, 0); EQ(1, 1, 0, 2);     /* R14 순서 3으로 정지 */
    HOLD(600, 1, 0, 1, 1); HOLD(5, 1, 0, 1, 0);

    boot(0, 1); EQ(1, 0, 1, 1); EQ(0, 1, 0, 0); L(1);
    ctrl_init(); HOLD(5, 1, 0, 0, 0);  /* 정전 */
}

static void light_refused(void)
{
    int i;
    boot(1, 0);                     /* 거절은 꺼진 조명을 켜지 않음 */
    EQD(1, 1, 0, 1, 0, 1); L(0);
    for (i = 2; i <= 10; i++) { EQD(0, 1, 0, 1, 0, 1); L(0); }
    lock = 1; boot(0, 1); EQD(1, 0, 1, 0, 0, 1); L(0);
    lock = 0; boot(1, 1); EQ(1, 1, 1, 0); L(0);

    boot(0, 1); EQ(1, 0, 1, 1); EQ(0, 0, 0, 1);  /* 재던 1분은 그대로 */
    HOLD(595, 1, 0, 0, 1);
    EQD(1, 1, 0, 1, 0, 1); L(1);
    for (i = 2; i <= 5; i++) { EQD(0, 1, 0, 1, 0, 1); L(1); }
    for (i = 6; i <= 10; i++) { EQD(0, 1, 0, 1, 0, 1); L(0); }
}

static void light_cancel(void)
{
    static const int brk[3][3] = { {1, 0, 1}, {0, 0, 0}, {1, 1, 0} };
    int i, k;
    for (k = 1; k <= 50; k += 7) {  /* 켜진 때든 꺼진 때든 취소하면 꺼짐 */
        ctrl_init(); HOLD(3000, 1, 0, 0, 0); warn_blink(k);
        EQ(1, 1, 0, 0); L(0);
        HOLD(2999, 1, 0, 0, 0); warn_blink(50);  /* 다음 예고는 켜는 것부터 */
        EQ(0, 1, 0, 2); L(1);
        for (i = 0; i < 3; i++) {
            ctrl_init(); HOLD(3000, 1, 0, 0, 0); warn_blink(k);
            HOLD(700, brk[i][0], brk[i][1], brk[i][2], 0);
        }
    }
    ctrl_init(); HOLD(3000, 1, 0, 0, 0); warn_blink(3);
    EQD(0, 1, 0, 1, 0, 0); L(0);
    EQD(1, 1, 0, 1, 0, 1); L(0);    /* 취소 뒤 거절도 켜지 않음 */
    EQD(0, 1, 0, 0, 0, 1); L(0);
    EQ(1, 1, 0, 2); L(1);           /* 움직이면 다시 켜짐 */
    HOLD(600, 0, 1, 0, 1); HOLD(1, 0, 1, 0, 0);
}

/* 중간에서 dir 방향으로 돌다 고장 난 상태. 고장 주기의 버튼은 b */
static void make_fault(int dir, int b)
{
    fault = 0; lock = (dir == 2);
    boot(0, 0); EQ(1, 0, 0, dir);
    lock = 0;
    for (int i = 1; i <= 300; i++) EQ(0, 0, 0, dir);
    fault = 1; EQ(b, 0, 0, 0);
}

/* 새로 눌러 5초 유지해 푼다. 푸는 주기까지 진행한다 */
static void reset_fault(int o, int c)
{
    for (int i = 0; i < 50; i++) EQD(1, o, c, 0, 0, i < 10);
    fault = 0; EQ(1, o, c, 0);
}

static void fault_reset(void)
{
    int i, dir;
    for (dir = 1; dir <= 2; dir++) {
        make_fault(dir, 0);
        reset_fault(0, 0);
        for (i = 0; i < 100; i++) EQ(1, 0, 0, 0);  /* 계속 눌러도 움직이지 않음 */
        EQ(0, 0, 0, 0); EQ(1, 0, 0, 3 - dir);      /* 고장 났을 때의 반대로 */
    }
    make_fault(1, 1);                /* 고장 주기에 눌린 버튼은 세지 않음 */
    for (i = 0; i < 200; i++) EQ(1, 0, 0, 0);
    EQ(0, 0, 0, 0);
    for (i = 0; i < 50; i++) EQD(1, 0, 0, 0, 0, i < 10);  /* 한 주기 모자람 */
    EQ(0, 0, 0, 0); EQ(0, 0, 0, 0);
    reset_fault(0, 0);

    make_fault(2, 0); reset_fault(0, 0);  /* 잠금 중이면 방향과 관계없이 닫기 */
    lock = 1; EQ(0, 0, 0, 0); EQ(1, 0, 0, 2);
    lock = 0;

    make_fault(1, 0); fault = 0;     /* 정전 */
    boot(0, 0); EQ(1, 0, 0, 1);
}

static void fault_blocks_all(void)
{
    int i, k;
    make_fault(2, 0);
    for (k = 0; k < 32; k++) {       /* 리밋·감지·잠금 조합마다: 누르면 1초만 */
        lock = (k >> 3) & 1;
        for (i = 0; i < 15; i++)
            EQD(i < 12, k & 1, (k >> 1) & 1, (k >> 2) & 1, 0, i < 10);
    }
    lock = 0;
    EQD(1, 0, 0, 0, 0, 1);           /* 다시 누르면 1초를 새로 */
    for (i = 0; i < 4; i++) EQD(0, 0, 0, 0, 0, 1);
    for (i = 0; i < 10; i++) EQD(i == 0, 0, 0, 0, 0, 1);
    EQ(0, 0, 0, 0);
    for (i = 0; i < 4000; i++) EQ(0, 1, 0, 0);  /* 자동 닫힘도 예고도 없음 */
    L(0);
    reset_fault(1, 0); L(0);         /* 푸는 주기가 열림 대기 0번째 */
    wait_open(2999); warn(50); EQ(0, 1, 0, 2);
}

static void fault_at_open(void)
{
    int b, i;
    for (b = 0; b <= 1; b++) {       /* 닫기를 시작했으나 열린 위치를 못 벗어남 */
        boot(1, 0); EQ(1, 1, 0, 2);
        for (i = 1; i <= 300; i++) EQ(0, 1, 0, 2);
        fault = 1; EQD(0, 1, 0, b, 0, 0);
        EQ(0, 1, 0, 0);
        reset_fault(1, 0); wait_open(2999); warn(1);
    }
    boot(1, 0); EQ(1, 1, 0, 2);      /* 딱 30초에 감지되면 보통 정지 */
    for (i = 1; i <= 299; i++) EQ(0, 1, 0, 2);
    EQD(0, 1, 0, 1, 0, 0);
}

static void fault_light(void)
{
    make_fault(1, 0); L(1);
    HOLD(300, 0, 0, 0, 1);
    reset_fault(0, 0); L(1);         /* 누름도 풀림도 재던 1분을 바꾸지 않음 */
    HOLD(248, 0, 0, 0, 1); HOLD(5, 0, 0, 0, 0);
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
    lock = 0; light_hold(); light_refused(); light_cancel();
    lock = 1; light_cancel();         /* R32: 잠금 중에도 같다 */
    lock = 0; fault_reset(); fault_blocks_all(); fault_at_open(); fault_light();
    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}
