/* 빌드·실행: cc -std=c99 -Wall -Wextra -o /tmp/t controller.c test_controller.c && /tmp/t */
#include <stdio.h>
#include "controller.h"

static int fails, checks;

static int step(int b, int o, int c)
{
    ctrl_in_t in = { b, o, c };
    ctrl_out_t out = { -1 };
    ctrl_step(&in, &out);
    return out.motor;
}
#define EQ(b, o, c, want) do { int g_ = step(b, o, c); checks++; \
    if (g_ != (want)) { fails++; \
        printf("%s:%d motor=%d, want %d\n", __func__, __LINE__, g_, want); } } while (0)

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

int main(void)
{
    full_cycle(); power_on(); middle(); stopped_ignores_limits();
    both_limits(); press_with_limit(); timeout();
    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}
