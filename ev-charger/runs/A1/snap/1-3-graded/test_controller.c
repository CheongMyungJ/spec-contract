/* gcc -std=c99 -Wall -Wextra -o test_controller test_controller.c controller.c && ./test_controller */
#include <stdio.h>
#include <stdlib.h>
#include "controller.h"

static int fails, checks;
static ctrl_out_t o;

static void step(int car, int start, int stop, int cable, int meas)
{
    ctrl_in_t in = { car, start, stop, cable, meas };
    ctrl_step(&in, &o);
}
static void expect(int line, int relay, int offer, int lamp)
{
    checks++;
    if (o.relay_a != relay || o.offer_a_da != offer || o.lamp_a != lamp) {
        fails++;
        printf("line %d: got %d/%d/%d want %d/%d/%d\n", line, (int)o.relay_a,
               (int)o.offer_a_da, (int)o.lamp_a, relay, offer, lamp);
    }
}
#define T(car, st, sp, cab, meas, r, of, l) \
    do { step(car, st, sp, cab, meas); expect(__LINE__, r, of, l); } while (0)

static void begin(void) { ctrl_init(); T(0,0,0,200,0, 0,0,0); }
static void charge(void) { begin(); T(2,0,0,200,0, 0,0,1); T(2,1,0,200,0, 1,200,2); T(2,0,0,200,190, 1,200,2); }

int main(void)
{
    int i;
    /* 정상 충전, 완료, 완료 유지, 뽑기, 다음 차 */
    charge();
    T(3,0,0,200,0, 0,0,3); T(2,0,0,200,0, 0,0,3); T(1,0,0,200,0, 0,0,3);
    T(2,1,0,200,0, 1,200,2);
    T(0,0,0,200,0, 0,0,0); T(2,0,0,200,0, 0,0,1);
    /* 정지: 즉시, 떼어도 재시작 없음, 다시 누르면 시작 */
    charge();
    T(2,0,1,200,190, 0,0,1); T(2,0,0,200,0, 0,0,1); T(2,1,0,200,0, 1,200,2);
    /* 시작을 누른 채 정지 */
    T(2,1,1,200,0, 0,0,1); T(2,1,1,200,0, 0,0,1); T(2,1,0,200,0, 1,200,2);
    T(2,1,1,200,0, 0,0,1); T(2,1,0,200,0, 1,200,2); T(2,0,0,200,0, 1,200,2);
    /* 정지 중에 시작을 뗐거나, 정지로 멈춘 것이 아니면 정지를 떼도 시작하지 않음 */
    T(2,1,1,200,0, 0,0,1); T(2,0,1,200,0, 0,0,1); T(2,0,0,200,0, 0,0,1);
    T(2,1,1,200,0, 0,0,1); T(2,1,0,200,0, 0,0,1);
    /* 준비 안 된 차: 기다렸다 시작, 도중 준비 해제, 기다리는 중 정지 */
    begin();
    T(1,1,0,160,0, 0,0,4); T(1,0,0,160,0, 0,0,4); T(2,0,0,160,0, 1,160,2);
    /* 충전 중 요구를 거두면 바로 취소, 다시 눌러야 시작 */
    T(1,0,0,160,0, 0,0,1); T(2,0,0,160,0, 0,0,1); T(2,1,0,160,0, 1,160,2);
    T(2,0,0,50,0, 0,0,4); T(1,0,0,160,0, 0,0,1); T(2,0,0,160,0, 0,0,1);
    /* 기다리는 중 정지 */
    T(1,1,0,160,0, 0,0,4); T(1,0,1,160,0, 0,0,1); T(2,0,0,160,0, 0,0,1);
    /* 60초 안에 준비되면 충전, 넘으면 취소, 다시 누르면 새로 60초 */
    begin();
    T(1,1,0,160,0, 0,0,4);
    for (i = 0; i < 599; i++) T(1,0,0,160,0, 0,0,4);
    T(2,0,0,160,0, 1,160,2);
    begin();
    T(1,1,0,160,0, 0,0,4);
    for (i = 0; i < 599; i++) T(1,0,0,160,0, 0,0,4);
    for (i = 0; i < 50; i++) T(1,0,0,160,0, 0,0,1);
    T(2,0,0,160,0, 0,0,1); T(1,1,0,160,0, 0,0,4);
    for (i = 0; i < 599; i++) T(1,0,0,160,0, 0,0,4);
    T(2,0,0,160,0, 1,160,2);
    /* 꽂기 전부터, 전원 켜기 전부터 누르고 있던 버튼 */
    begin();
    T(0,1,0,200,0, 0,0,0); T(2,1,0,200,0, 0,0,1);
    ctrl_init(); T(2,1,0,200,0, 0,0,1); T(2,0,0,200,0, 0,0,1); T(2,1,0,200,0, 1,200,2);
    /* 케이블 한계 */
    T(2,0,0,60,0, 1,60,2); T(2,0,0,320,0, 1,320,2); T(2,0,0,400,0, 1,320,2);
    T(2,0,0,59,0, 0,0,4); T(2,0,0,130,0, 1,130,2);
    /* 과전류: 5초 넘게 이어지면 끊고 저절로 재시작하지 않음 */
    charge();
    for (i = 0; i < 50; i++) T(2,0,0,200,211, 1,200,2);
    T(2,0,0,200,210, 1,200,2);
    for (i = 0; i < 50; i++) T(2,0,0,200,211, 1,200,2);
    T(2,0,0,200,211, 0,0,1); T(2,0,0,200,0, 0,0,1); T(2,1,0,200,0, 1,200,2);
    charge();
    for (i = 0; i < 50; i++) T(2,0,0,320,331, 1,320,2);
    T(2,0,0,320,331, 0,0,1);
    /* 무작위 입력에서 항상 지켜야 할 것 */
    srand(1); ctrl_init();
    for (i = 0; i < 1000000; i++) {
        int car = rand()%8 ? 2 : rand()%4, stop = rand()%10 == 0, cab = rand()%340;
        step(car, rand()%2, stop, cab, rand()%401);
        checks++;
        if (o.relay_a ? (stop || car != 2 || o.offer_a_da < 60 || o.offer_a_da > cab ||
                         o.offer_a_da > 320 || o.lamp_a != 2)
                      : (o.offer_a_da != 0 || o.lamp_a == 2)) { fails++; printf("random %d\n", i); break; }
    }
    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}
