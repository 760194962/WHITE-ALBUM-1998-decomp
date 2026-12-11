#ifndef WA_DEMO_INPUT_H
#define WA_DEMO_INPUT_H

#include <stdint.h>

/* Scripted input of the demo screens (exe 0x406c60). A script in the exe's
 * .data is (code, ms) pairs: each code is given once its turn comes, then the
 * next waits ms. Codes: 1 up, 2 down, 3 left, 4 right, 5 decide, 6 cancel,
 * 7 press (held until the next code), 8 nothing, 9 end; 0 stops the script. */
enum { WA_DEMO_UP = 1, WA_DEMO_DOWN, WA_DEMO_LEFT, WA_DEMO_RIGHT, WA_DEMO_OK,
       WA_DEMO_CANCEL, WA_DEMO_PRESS, WA_DEMO_NONE, WA_DEMO_END };

typedef struct {
    uint32_t va;     /* script */
    int      idx;    /* next pair */
    int      wait;   /* ms before the next code */
    uint32_t t0;
    int      held;   /* code 7 in force */
} WaDemoIn;

void wa_demo_in_begin(WaDemoIn *d, uint32_t va);
/* The code given this frame, or 0. */
int  wa_demo_in_step(WaDemoIn *d);

#endif
