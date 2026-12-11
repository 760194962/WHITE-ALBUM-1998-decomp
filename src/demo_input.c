/* Scripted input of the demo screens (exe 0x406c60): see demo_input.h. */
#include "demo_input.h"
#include "wa.h"
#include "x86_logic.h"

void wa_demo_in_begin(WaDemoIn *d, uint32_t va) {
    d->va = va;
    d->idx = 0;
    d->wait = 0;
    d->t0 = wa_ticks_ms();
    d->held = 0;
}

int wa_demo_in_step(WaDemoIn *d) {
    uint32_t now = wa_ticks_ms();
    if (d->wait > 0 && now - d->t0 < (uint32_t)d->wait) return 0;
    d->t0 = now;
    d->held = 0;
    int code = (int)wa_x86_rd(d->va + 8u * (uint32_t)d->idx, 4);
    if (code == 0) return 0;                       /* the script stays here */
    d->wait = (int)wa_x86_rd(d->va + 8u * (uint32_t)d->idx + 4u, 4);
    d->idx++;
    if (code == WA_DEMO_PRESS) d->held = 1;
    return code >= 1 && code <= 9 ? code : 0;
}
