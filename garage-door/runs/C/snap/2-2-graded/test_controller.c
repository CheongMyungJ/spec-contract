/* cc -std=c99 -Wall -Wextra -o test_controller controller.c test_controller.c && ./test_controller */
#include <stdio.h>
#include <stdlib.h>
#include "controller.h"

static int fails, checks;
static int beam, buzz;   /* 다음 step에 넣을 감지 입력, 마지막 step의 경고음 출력 */
static int step(int b, int o, int c)
{
    ctrl_in_t in; ctrl_out_t out;
    in.btn = b; in.lim_open = o; in.lim_close = c; in.beam_blocked = beam;
    out.motor = -1; out.buzzer = -1;
    ctrl_step(&in, &out);
    buzz = (int)out.buzzer;
    return (int)out.motor;
}
static void eq(int got, int want, int line)
{
    checks++;
    if (got != want) { fails++; printf("line %d: got %d want %d\n", line, got, want); }
}
#define T(b, o, c, want) eq(step(b, o, c), want, __LINE__)
/* 감지와 경고음까지: B(감지, 버튼, 열림, 닫힘, motor, buzzer) */
#define B(d, b, o, c, want, bz) do { beam = (d); T(b, o, c, want); eq(buzz, bz, __LINE__); beam = 0; } while (0)
#define BN(n, d, b, o, c, want, bz) do { int j_; for (j_ = 0; j_ < (n); j_++) B(d, b, o, c, want, bz); } while (0)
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

static void beam_scenarios(void)
{
    /* 닫히는 중 한 주기만 감지: 바로 열림으로, 풀려도 끝까지, 경고음 없음 */
    ctrl_init(); B(0,0,1,0,0,0); B(0,1,1,0,2,0); BN(50,0,0,0,0,2,0); B(1,0,0,0,1,0);
    BN(100,0,0,0,0,1,0); B(0,0,1,0,0,0); BN(5,0,0,1,0,0,0);
    /* 버튼을 계속 누르고 있어도 다시 열림 */
    B(0,1,1,0,2,0); BN(5,0,1,0,0,2,0); B(1,1,0,0,1,0);
    /* 다시 열리는 중 누르면 정지. 감지 중이면 다음 누름은 경고음, 풀리면 닫힘 */
    B(1,0,0,0,1,0); B(1,1,0,0,0,0); B(1,0,0,0,0,0); B(1,1,0,0,0,1); BN(9,1,0,0,0,0,1);
    B(1,0,0,0,0,0); BN(5,0,0,0,0,0,0); B(0,1,0,0,2,0);
    /* 감지와 누름이 겹치면 정지, 다음 누름은 감지 중이어도 열림. 열리는 중 감지는 무시 */
    B(0,0,0,0,2,0); B(1,1,0,0,0,0); BN(3,1,0,0,0,0,0); B(1,1,0,0,1,0); BN(50,1,0,0,0,1,0); B(1,0,1,0,0,0);
    /* 열린 문: 경고음만 정확히 10주기 (계속 눌러도), 풀려도 저절로 닫히지 않음 */
    BN(3,1,0,1,0,0,0); BN(10,1,1,1,0,0,1); BN(5,1,1,1,0,0,0); BN(5,0,0,1,0,0,0);
    /* 6번째 주기에 다시 누르면 6~15번째까지 울림 */
    BN(4,1,1,1,0,0,1); B(1,0,1,0,0,1); BN(10,1,1,1,0,0,1); B(1,1,1,0,0,0); B(0,0,1,0,0,0);
    /* 울리는 중 감지가 풀리고 문이 닫히기 시작해도 합쳐서 10주기 */
    B(1,1,1,0,0,1); B(0,0,1,0,0,1); BN(8,0,1,1,0,2,1); B(0,1,1,0,2,0);
    /* 열린 끝에서 막 닫히다 감지: 정지만 */
    B(1,0,1,0,0,0); BN(5,0,0,1,0,0,0); B(0,1,1,0,2,0);
    /* 닫힘 리밋과 감지가 겹침: 정지. 감지 중에도 닫힌 문은 열림 */
    B(0,0,0,0,2,0); B(1,0,0,1,0,0); B(1,0,0,1,0,0); B(1,1,0,1,1,0);
    /* 두 리밋 고장: 감지 중 눌러도 경고음 없음. 닫히던 중이어도 정지 */
    B(1,0,1,1,0,0); B(1,1,1,1,0,0); B(1,0,1,1,0,0);
    B(0,0,1,0,0,0); B(0,1,1,0,2,0); B(0,0,0,0,2,0); B(1,0,1,1,0,0);
    /* 25초 닫히다 감지: 그때부터 300주기 열림 */
    ctrl_init(); B(0,0,1,0,0,0); B(0,1,1,0,2,0); BN(249,0,0,0,0,2,0); BN(300,1,0,0,0,1,0); BN(3,1,0,0,0,0,0);
    /* 정확히 300주기 닫힌 다음 주기에 감지: 정지가 아니라 다시 열림 */
    ctrl_init(); B(0,0,1,0,0,0); B(0,1,1,0,2,0); BN(299,0,0,0,0,2,0); B(1,0,0,0,1,0); BN(299,0,0,0,0,1,0); B(0,0,0,0,0,0);
    /* 울리는 중 재초기화 */
    B(1,0,1,0,0,0); B(1,1,1,0,0,1); ctrl_init(); B(1,1,1,0,0,0); B(1,0,1,0,0,0); B(1,1,1,0,0,1);
}

/* 긴 무작위 입력으로 매 주기 DOOR 계약을 표로 대조. 상태는 출력에서만 복원한다. */
static void contracts(void)
{
    int bp = 1, pm = 0, dir = 0, run = 0, left = 0, d = 0, b = 0, o = 0, c = 0, m, n, rate = 1;
    long hit[27] = {0};
    long i;
    ctrl_init();
    srand(1);
#define C(id, cond, ok) do { if (cond) { hit[id]++; checks++; if (!(ok)) { \
        if (fails++ < 20) printf("DOOR-%03d step %ld\n", id, i); } } } while (0)
    for (i = 0; i < 5000000; i++) {
        int press, cp;
        if (i % 2000 == 0) rate = (i / 2000) % 2 ? 4 : 700;   /* 바쁜 구간과 한가한 구간 */
        if (rand() % rate == 0) b = !b;
        if (rand() % rate == 0) o = rand() % 3 == 0;
        if (rand() % rate == 0) c = rand() % 3 == 0;
        if (rand() % rate == 0) d = rand() % 3 == 0;
        press = b && !bp;
        cp = !pm && press && !c && (o || dir == 1);
        beam = d;
        m = step(b, o, c);
        C(1, !pm && c && !o && press, m == 1);
        C(2, !pm && o && !c && !d && press, m == 2);
        C(3, !pm && !o && !c && !d && dir == 1 && press, m == 2);
        C(4, !pm && !o && !c && dir == 2 && press, m == 1);
        C(5, !pm && !o && !c && dir == 0 && press, m == 1);
        C(6, pm && press, m == 0);
        C(7, pm == 1 && o, m == 0);
        C(8, pm == 2 && c, m == 0);
        C(9, o && c, m == 0);
        C(10, pm && run >= 300 && (!d || pm == 1), m == 0);
        C(11, !pm && !press, m == 0);
        C(12, pm == 1 && !o && !c && run < 300 && !press, m == 1);
        C(12, pm == 1 && !o && c && run < 300 && !press, m == 1);
        C(13, pm == 2 && !c && !d && !o && run < 300 && !press, m == 2);
        C(13, pm == 2 && !c && !d && o && run < 300 && !press, m == 2);
        C(20, pm == 2 && !o && !c && !press && d, m == 1);
        C(21, pm == 2 && o && d, m == 0);
        C(22, d && cp, m == 0);
        if (d && cp) left = 10; else if (left) left--;
        C(23, d && cp, buzz == 1);
        C(24, !(d && cp), buzz == (left > 0));
        C(25, 1, buzz == (left > 0));
        C(26, pm == 2 && m == 1, d);
        if (m) { dir = m; run = (pm && pm != m) ? 1 : run + 1; } else run = 0;
        bp = b; pm = m;
        if (rand() % 5000 == 0) { ctrl_init(); bp = 1; pm = dir = run = left = 0; }
    }
    beam = 0;
    for (n = 1; n <= 26; n++) if ((n < 14 || n > 19) && !hit[n])   /* 14~19는 내부 상태 */ { fails++; printf("DOOR-%03d never exercised\n", n); }
    printf("DOOR-010 hits: %ld\n", hit[10]);
}

int main(void)
{
    scenarios();
    beam_scenarios();
    contracts();
    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}
