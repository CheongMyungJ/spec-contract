/* gcc -std=c99 -Wall -Wextra -o test_controller test_controller.c controller.c && ./test_controller */
#include <stdio.h>
#include "controller.h"

static int fails, checks;

static void step(int line, int btn, int lo, int lc, int want)
{
    ctrl_in_t in = { btn, lo, lc };
    ctrl_out_t out = { -1 };
    ctrl_step(&in, &out);
    checks++;
    if (out.motor != want) {
        fails++;
        printf("FAIL line %d: motor=%d want=%d\n", line, (int)out.motor, want);
    }
}
#define S(b, lo, lc, want) step(__LINE__, b, lo, lc, want)

int main(void)
{
    int i;

    /* 닫힘 -> 열림 -> 닫힘 전체 왕복, 길게 눌러도 한 번만 인정 */
    ctrl_init();
    S(0,0,1,0); S(1,0,1,1); S(1,0,1,1); S(1,0,0,1);
    for (i = 0; i < 50; i++) S(1,0,0,1);
    S(1,1,0,0); S(1,1,0,0); S(0,1,0,0);
    S(1,1,0,2); S(0,1,0,2); S(0,0,0,2); S(0,0,1,0); S(0,0,1,0);

    /* 여는 중 정지 -> 닫힘, 닫는 중 정지 -> 열림 */
    S(1,0,1,1); S(0,0,0,1); S(1,0,0,0); S(1,0,0,0); S(0,0,0,0);
    S(1,0,0,2); S(0,0,0,2); S(1,0,0,0); S(0,0,0,0); S(1,0,0,1);

    /* 도착과 누름이 동시: 정지, 다음 누름에 반대로 */
    S(0,0,0,1); S(1,1,0,0); S(0,1,0,0); S(1,1,0,2);
    S(0,0,0,2); S(1,0,1,0); S(0,0,1,0); S(1,0,1,1);

    /* 출발 직후 리밋을 벗어나기 전에 정지: 다시 열림 */
    S(0,0,1,1); S(1,0,1,0); S(0,0,1,0); S(1,0,1,1);

    /* 정지 후 리밋이 풀려도 저절로 움직이지 않음 */
    S(0,1,0,0); S(0,0,0,0); S(0,0,0,0); S(1,0,0,2);

    /* 전원 투입: 이동 중이었어도 정지, 중간 위치 첫 누름은 열림 */
    ctrl_init();
    S(0,0,0,0); S(1,0,0,1);
    /* 버튼이 눌린 채 전원 투입 */
    ctrl_init();
    S(1,0,1,0); S(1,0,1,0); S(0,0,1,0); S(1,0,1,1);
    /* 열린 상태로 전원 투입 */
    ctrl_init();
    S(0,1,0,0); S(1,1,0,2);

    /* 리밋 둘 다 켜짐: 이동 중이면 정지, 정지 중이면 출발 안 함 */
    S(0,1,1,0); S(1,1,1,0); S(0,1,1,0);

    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}
