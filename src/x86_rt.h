/* Runtime for the generated src/x86_logic.c only (x86 registers, flags, stack). */
#ifndef WA_X86_RT_H
#define WA_X86_RT_H

#include <stdint.h>
#include <stdio.h>

extern uint32_t eax, ecx, edx, ebx, esp, ebp, esi, edi;
extern int zf, sf, cf, of;

uint32_t wa_exe_rand(uint32_t mode);   /* 0x436f30 */
void     x86_memcpy(void);   /* args on the emulated stack: (dst, src, n) */
void     x86_strcpy(void);   /* (dst, src) */
void     x86_bridge_choice_text(void);   /* 0x418870(idx, text): choice line (0 = prompt) */
void     x86_bridge_choice_run(void);    /* 0x419150(0): run the choice menu, eax = index */
void     x86_tick_store(void);   /* 0x437ec0(p): *p = GetTickCount() */
void     x86_tick_wait(void);    /* 0x437ed0(ms, t0): eax = 1 while ms have not passed since t0 */
extern uint32_t x86_exit;                /* EVE loop address an opcode handler jumped to */
void     x86_bad(uint32_t where);
#define X86_BAD(a) x86_bad(a)

#define RD(a, n)    wa_x86_rd((a), (n))
#define WR(a, n, v) wa_x86_wr((a), (n), (uint32_t)(v))
#define PUSH(v)     do { uint32_t v_ = (uint32_t)(v); esp -= 4; WR(esp, 4, v_); } while (0)

#include "x86_flags.h"
#endif
