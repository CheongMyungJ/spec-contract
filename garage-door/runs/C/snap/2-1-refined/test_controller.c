/* cc -std=c99 -Wall -Wextra -o test_controller controller.c test_controller.c && ./test_controller */
#include <stdio.h>
#include <stdlib.h>
#include "controller.h"

static int fails, checks;
static int step(int b, int o, int c)
{
    ctrl_in_t in; ctrl_out_t out;
    in.btn = b; in.lim_open = o; in.lim_close = c; out.motor = -1;
    ctrl_step(&in, &out);
    return (int)out.motor;
}
static void eq(int got, int want, int line)
{
    checks++;
    if (got != want) { fails++; printf("line %d: got %d want %d\n", line, got, want); }
}
#define T(b, o, c, want) eq(step(b, o, c), want, __LINE__)
#define N(n, b, o, c, want) do { int i_; for (i_ = 0; i_ < (n); i_++) T(b, o, c, want); } while (0)

static void scenarios(void)
{
    /* 닫힘 -> 열림 -> 닫힘 전 과정. 출발 리밋이 남아도, 계속 눌러도 유지 */
    ctrl_init(); T(0,0,1,0); T(1,0,1,1); N(5,1,0,1,1); N(100,0,0,0,1); T(0,1,0,0); N(5,0,1,0,0);
    T(1,1,0,2); N(5,1,1,0,2); N(100,0,0,0,2); T(0,0,1,0); N(5,0,0,1,0); T(1,0,1,1);
    /* 켤 때 눌린 버튼 무시, 중간에서 첫 누름은 열림 */
    ctrl_init(); N(5,1,0,0,0); T(0,0,0,0); T(1,0,0,1);
    /* 켠 직후 열린 문 */
    ctrl_init(); T(0,1,0,0); T(1,1,0,2);
    /* 중간 정지: 누르고 있어도 정지, 오래 지나도 반대 방향 */
    ctrl_init(); T(0,0,1,0); T(1,0,1,1); T(0,0,0,1); T(1,0,0,0); N(3,1,0,0,0); N(1000,0,0,0,0);
    T(1,0,0,2); T(0,0,0,2); T(1,0,0,0); T(0,0,0,0); T(1,0,0,1);
    /* 누름과 끝 도달이 겹침: 정지만 */
    T(0,0,0,1); T(1,1,0,0); N(5,1,1,0,0); T(0,1,0,0); T(1,1,0,2);
    T(0,0,0,2); T(1,0,1,0); N(5,0,0,1,0); T(1,0,1,1);
    /* 출발 직후 멈춰 리밋이 남음: 직전 방향보다 리밋 우선 */
    T(0,0,1,1); T(1,0,1,0); T(0,0,1,0); T(1,0,1,1);
    ctrl_init(); T(0,1,0,0); T(1,1,0,2); T(0,1,0,2); T(1,1,0,0); T(0,1,0,0); T(1,1,0,2);
    /* 두 리밋 고장: 누름 버림, 풀려도 정지 */
    T(0,1,1,0); T(1,1,1,0); T(1,0,1,0); T(0,0,1,0); T(1,0,1,1); T(0,1,1,0);
    /* 30초 제한: 정확히 300주기 켜짐, 이후 반대 방향, 매번 처음부터 */
    ctrl_init(); T(0,0,0,0); T(1,0,0,1); N(299,0,0,0,1); N(5,0,0,0,0);
    T(1,0,0,2); N(299,1,0,0,2); T(1,0,0,0); T(1,0,0,0); T(0,0,0,0);
    T(1,0,0,1); N(199,0,0,0,1); T(1,0,0,0); T(0,0,0,0); T(1,0,0,2); N(299,0,0,0,2); T(0,0,0,0);
    /* 구동 중 재초기화 */
    T(1,0,0,1); ctrl_init(); T(1,0,0,0); T(0,0,0,0); T(1,0,0,1);
}

/* 긴 무작위 입력으로 매 주기 DOOR 계약을 표로 대조. 상태는 출력에서만 복원한다. */
static void contracts(void)
{
    int bp = 1, pm = 0, dir = 0, run = 0, b = 0, o = 0, c = 0, m, n, rate = 1;
    long hit[14] = {0};
    long i;
    ctrl_init();
    srand(1);
#define C(id, cond, ok) do { if (cond) { hit[id]++; checks++; if (!(ok)) { \
        if (fails++ < 20) printf("DOOR-%03d step %ld\n", id, i); } } } while (0)
    for (i = 0; i < 5000000; i++) {
        int press;
        if (i % 2000 == 0) rate = (i / 2000) % 2 ? 4 : 700;   /* 바쁜 구간과 한가한 구간 */
        if (rand() % rate == 0) b = !b;
        if (rand() % rate == 0) o = rand() % 3 == 0;
        if (rand() % rate == 0) c = rand() % 3 == 0;
        press = b && !bp;
        m = step(b, o, c);
        C(1, !pm && c && !o && press, m == 1);
        C(2, !pm && o && !c && press, m == 2);
        C(3, !pm && !o && !c && dir == 1 && press, m == 2);
        C(4, !pm && !o && !c && dir == 2 && press, m == 1);
        C(5, !pm && !o && !c && dir == 0 && press, m == 1);
        C(6, pm && press, m == 0);
        C(7, pm == 1 && o, m == 0);
        C(8, pm == 2 && c, m == 0);
        C(9, o && c, m == 0);
        C(10, pm && run >= 300, m == 0);
        C(11, !pm && !press, m == 0);
        C(12, pm == 1 && !o && !c && run < 300 && !press, m == 1);
        C(12, pm == 1 && !o && c && run < 300 && !press, m == 1);
        C(13, pm == 2 && !c && !o && run < 300 && !press, m == 2);
        C(13, pm == 2 && !c && o && run < 300 && !press, m == 2);
        bp = b; pm = m;
        if (m) { dir = m; run++; } else run = 0;
        if (rand() % 5000 == 0) { ctrl_init(); bp = 1; pm = dir = run = 0; }
    }
    for (n = 1; n <= 13; n++) if (!hit[n]) { fails++; printf("DOOR-%03d never exercised\n", n); }
    printf("DOOR-010 hits: %ld\n", hit[10]);
}

int main(void)
{
    scenarios();
    contracts();
    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}
