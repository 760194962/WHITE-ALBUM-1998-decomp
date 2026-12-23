/* Marks in the text: dates and names that the game puts in */
#include "wa.h"
#include "font.h"

// SYMBOL 0x47174C g_hp
// SYMBOL 0x404DC0 f_404dc0
// SYMBOL 0x405930 f_405930
// SYMBOL 0x405E50 f_405e50
// SYMBOL 0x4066F0 f_4066f0
// SYMBOL 0x406720 f_406720
// SYMBOL 0x406B30 f_406b30
// SYMBOL 0x40B8F0 f_40b8f0
// SYMBOL 0x40BA00 f_40ba00
// SYMBOL 0x40BAA0 f_40baa0
// SYMBOL 0x40C520 f_40c520
// SYMBOL 0x40C5C0 f_40c5c0
// SYMBOL 0x40C650 f_40c650
// SYMBOL 0x40C6A0 f_40c6a0
// SYMBOL 0x40C740 f_40c740
// SYMBOL 0x40C7B0 f_40c7b0
// SYMBOL 0x40C7D0 f_40c7d0
// SYMBOL 0x40C7F0 f_40c7f0
// SYMBOL 0x40C830 f_40c830
// SYMBOL 0x40C860 f_40c860
// SYMBOL 0x40C8D0 f_40c8d0
// SYMBOL 0x40CCD0 f_40ccd0
// SYMBOL 0x417E40 f_417e40
// SYMBOL 0x418000 f_418000
// SYMBOL 0x4183A0 f_4183a0
// SYMBOL 0x418870 f_418870
// SYMBOL 0x4194F0 f_4194f0
// SYMBOL 0x41F840 f_41f840
// SYMBOL 0x4235E0 f_4235e0
// SYMBOL 0x423600 f_423600
// SYMBOL 0x4237B0 f_4237b0
// SYMBOL 0x4237E0 f_4237e0
// SYMBOL 0x4238E0 f_4238e0
// SYMBOL 0x4239D0 f_4239d0
// SYMBOL 0x423A00 f_423a00
// SYMBOL 0x423A30 f_423a30
// SYMBOL 0x424E30 f_424e30
// SYMBOL 0x4250A0 f_4250a0
// SYMBOL 0x425820 f_425820
// SYMBOL 0x4258B0 f_4258b0
// SYMBOL 0x425980 f_425980
// SYMBOL 0x428E20 f_428e20
// SYMBOL 0x428E60 f_428e60
// SYMBOL 0x428F90 f_428f90
// SYMBOL 0x429700 f_429700
// SYMBOL 0x429740 f_429740
// SYMBOL 0x429840 f_429840
// SYMBOL 0x429FE0 f_429fe0
// SYMBOL 0x42A020 f_42a020
// SYMBOL 0x42A150 f_42a150
// SYMBOL 0x438BE0 f_438be0
// SYMBOL 0x444010 g_444010
// SYMBOL 0x464BAC g_464bac
// SYMBOL 0x464BB0 g_464bb0
// SYMBOL 0x464BB4 g_464bb4
// SYMBOL 0x468904 g_468904
// SYMBOL 0x471380 g_471380
// SYMBOL 0x471384 g_471384
// SYMBOL 0x471388 g_471388
// SYMBOL 0x471420 g_471420
// SYMBOL 0x471424 g_471424
// SYMBOL 0x471428 g_471428
// SYMBOL 0x471754 g_471754
// SYMBOL 0x47175C g_47175c
// SYMBOL 0x44B6E0 g_day_month
// SYMBOL 0x44B8C0 g_day_wday
// SYMBOL 0x44BAA0 g_day_mday
// SYMBOL 0x44BC80 g_wday_name
// SYMBOL 0x4716A8 g_names
// SYMBOL 0x47198C g_today
// SYMBOL 0x471B80 g_day_from
// SYMBOL 0x471C48 g_days
// SYMBOL 0x472234 g_person

typedef struct {
    int call;               /* how this one calls the player; 0 at first */
    int other[69];
} Person;

extern int    g_day_month[120], g_day_wday[120], g_day_mday[120];
extern char  *g_wday_name[];
extern char   g_names[][14];        /* the player's: 0 family name, 1 first name */
extern int    g_today, g_day_from, g_days[];
extern Person g_person[8];






/* tag_run */
extern int   g_464bb4, g_468904, g_471380, g_471384, g_471388, g_471420, g_471424, g_471428, g_471754, g_47175c;
extern int   g_hp;              /* 0..99 */
extern DWORD g_464bac, g_464bb0;
extern int   g_444010[];

void f_404dc0(int a, int b, int c, int d, int e);
void f_405930(int a, int b, int c);
void f_405e50(int a, int b, int c);
void f_4066f0(int a);
void f_406720(int a, int b, int c);
void f_406b30(int a, int b);
void f_40b8f0(int a);
void f_40ba00(int a);
void f_40baa0(int a, int b, int c);
void f_40c520(int a);
void f_40c5c0(int a);
void f_40c650(int a);
void f_40c6a0(int a);
void f_40c740(int a);
void f_40c7b0(int a);
void f_40c7d0(int a);
void f_40c7f0(int a, int b);
void f_40c830(int a, int b);
void f_40c860(int a, int b, int c, int d);
void f_40c8d0(int a, int b, int c, int d);
void f_40ccd0(int a, int b, int c, int d);
void f_417e40(void);
void f_418000(int a, int b);
void f_4183a0(void);
int  f_418870(int a, BYTE *s);
int  f_4194f0(int a, BYTE *s);
void f_41f840(int a);
void f_4235e0(int a);
void f_423600(int a, int b);
void f_4237b0(int a);
void f_4237e0(int a);
void f_4238e0(int a);
void f_4239d0(int a);
void f_423a00(int a);
void f_423a30(int a);
void f_4250a0(int a);
void f_425820(int a);
void f_4258b0(int a, int b);
void f_425980(int a, int b);
void f_428e20(int a);
void f_428e60(int a, int b);
void f_428f90(int a);
void f_429700(int a);
void f_429740(int a, int b);
void f_429840(int a);
void f_429fe0(int a);
void f_42a020(int a, int b);
void f_42a150(int a);
void f_438be0(int a);          /* empty */

#define IS(w, n) text_same((BYTE *)w, s, n)
/* end */

/* # in the text: a word with numbers after it. How many bytes of s it took */
// FUNCTION 0x42F7B0
int tag_run(BYTE *s)
{
    int a[20];
    int n, k;
    DWORD t;

    n = 0;
    if (IS("damy", 4)) {
        n = 4;
    } else if (IS("moff", 4)) {
        n = 4;
        f_417e40();
        f_424e30(300, 0);
    } else if (IS("mon", 3)) {
        n = 3;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            f_406720(a[0], 80, 0);
            f_424e30(300, 0);
        }
        g_468904 = 1;
        f_4183a0();
        f_424e30(300, 0);
    } else if (IS("name", 4)) {
        n = 4;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            f_418000(a[0], 1);
        } else {
            f_418000(0, 0);
        }
    } else if (IS("setkg", 5)) {
        n = 5;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            f_4066f0(a[0]);
        }
    } else if (IS("mkgc", 4)) {
        n = 4;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            switch (a[0]) {
            case 0:
                f_406b30(40, 0);
                break;
            case 1:
                f_406b30(120, 0);
                break;
            default:
                f_406b30(80, 0);
                break;
            }
        } else {
            f_406b30(80, 0);
        }
        f_424e30(300, 0);
    } else if (IS("mkg", 3)) {
        s += 3;
        n = 3;
        k = numbers_read(s, a, 2);
        if (k) {
            n += k;
            switch (a[1]) {
            case 0:
                f_406720(a[0], 40, 0);
                break;
            case 1:
                f_406720(a[0], 120, 0);
                break;
            default:
                f_406720(a[0], 80, 0);
                break;
            }
        } else {
            k = numbers_read(s, a, 1);
            if (k) {
                n += k;
                f_406720(a[0], 80, 0);
            } else {
                f_406b30(80, 0);
            }
        }
        f_424e30(300, 0);
    } else if (IS("kgc", 3)) {
        n = 3;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            switch (a[0]) {
            case 0:
                f_406b30(40, 1);
                break;
            case 1:
                f_406b30(120, 1);
                break;
            default:
                f_406b30(80, 1);
                break;
            }
        } else {
            f_406b30(80, 1);
        }
        f_424e30(300, 0);
    } else if (IS("kg", 2)) {
        s += 2;
        n = 2;
        k = numbers_read(s, a, 2);
        if (k) {
            n += k;
            switch (a[1]) {
            case 0:
                f_406720(a[0], 40, 1);
                break;
            case 1:
                f_406720(a[0], 120, 1);
                break;
            default:
                f_406720(a[0], 80, 1);
                break;
            }
        } else {
            k = numbers_read(s, a, 1);
            if (k) {
                n += k;
                f_406720(a[0], 80, 1);
            } else {
                f_406b30(80, 1);
            }
        }
        f_424e30(300, 0);
    } else if (IS("posbg", 5)) {
        n = 5;
        s += n;
        k = numbers_read(s, a, 2);
        if (k) {
            n += k;
            f_405e50(-a[0], -a[1], 0);
        }
    } else if (IS("movebg", 6)) {
        n = 6;
        s += n;
        k = numbers_read(s, a, 3);
        if (k) {
            n += k;
            f_405e50(-a[0], -a[1], a[2]);
        }
    } else if (IS("bgplace", 7)) {
        n = 7;
        s += n;
        k = numbers_read(s, a, 3);
        if (k) {
            n += k;
            if (g_471384 || g_471380 != a[0] * 1000 + g_444010[g_47175c] || a[1] == 0 || a[2] == 0) {
                f_417e40();
                f_404dc0(a[0] * 1000 + g_444010[g_47175c], a[1], a[2], 2, 0);
                f_4235e0(1);
            }
        }
    } else if (IS("mbgex", 5)) {
        n = 5;
        s += n;
        k = numbers_read(s, a, 2);
        if (k) {
            n += k;
            if (g_471384 || g_471380 != a[0]) {
                f_405930(a[0], a[1], 0);
                f_4235e0(1);
            }
        }
    } else if (IS("mbg", 3)) {
        s += 3;
        n = 3;
        k = numbers_read(s, a, 4);
        if (k) {
            n += k;
            if (g_471384 || g_471380 != a[0] || a[1] == 0 || a[2] == 0) {
                f_404dc0(a[0], a[1], a[2], a[3], 0);
                f_4235e0(1);
            }
        } else {
            k = numbers_read(s, a, 3);
            if (k) {
                n += k;
                if (g_471384 || g_471380 != a[0] || a[1] == 0 || a[2] == 0) {
                    f_404dc0(a[0], a[1], a[2], 2, 0);
                    f_4235e0(1);
                }
            }
        }
    } else if (IS("bgex", 4)) {
        n = 4;
        s += n;
        k = numbers_read(s, a, 2);
        if (k) {
            n += k;
            if (g_471384 || g_471380 != a[0]) {
                f_417e40();
                f_405930(a[0], a[1], 0);
                f_4235e0(1);
            }
        }
    } else if (IS("bgx", 3)) {
        s += 3;
        n = 3;
        k = numbers_read(s, a, 2);
        if (k) {
            n += k;
            if (g_471384 || g_471380 != a[0])
                f_417e40();
            f_40ccd0(a[0], 2, 2, a[1]);
        } else {
            k = numbers_read(s, a, 1);
            if (k) {
                n += k;
                if (g_471384 || g_471380 != a[0])
                    f_417e40();
                f_40ccd0(a[0], 2, 2, -1);
            }
        }
    } else if (IS("bgy", 3)) {
        s += 3;
        n = 3;
        k = numbers_read(s, a, 4);
        if (k) {
            n += k;
            if (g_471384 || g_471380 != a[0])
                f_417e40();
            f_40ccd0(a[0], a[1], a[2], a[3]);
        } else {
            k = numbers_read(s, a, 3);
            if (k) {
                n += k;
                if (g_471384 || g_471380 != a[0])
                    f_417e40();
                f_40ccd0(a[0], a[1], a[2], -1);
            }
        }
    } else if (IS("bg", 2)) {
        s += 2;
        n = 2;
        k = numbers_read(s, a, 4);
        if (k) {
            n += k;
            if (g_471384 || g_471380 != a[0] || a[1] == 0 || a[2] == 0) {
                f_417e40();
                f_404dc0(a[0], a[1], a[2], a[3], 0);
                f_4235e0(1);
            }
        } else {
            k = numbers_read(s, a, 3);
            if (k) {
                n += k;
                if (g_471384 || g_471380 != a[0] || a[1] == 0 || a[2] == 0) {
                    f_417e40();
                    f_404dc0(a[0], a[1], a[2], 2, 0);
                    f_4235e0(1);
                }
            }
        }
    } else if (IS("poseg", 5)) {
        n = 5;
        s += n;
        k = numbers_read(s, a, 2);
        if (k) {
            n += k;
            f_405e50(a[0], a[1], 0);
        }
    } else if (IS("moveeg", 6)) {
        n = 6;
        s += n;
        k = numbers_read(s, a, 3);
        if (k) {
            n += k;
            f_405e50(a[0], a[1], a[2]);
        }
    } else if (IS("megex", 5)) {
        n = 5;
        s += n;
        k = numbers_read(s, a, 2);
        if (k) {
            n += k;
            if (g_471384 != 1 || g_471380 != a[0]) {
                f_4235e0(0);
                f_405930(a[0], a[1], 1);
            }
        }
    } else if (IS("meg", 3)) {
        s += 3;
        n = 3;
        k = numbers_read(s, a, 4);
        if (k) {
            n += k;
            if (g_471384 != 1 || g_471380 != a[0]) {
                f_4235e0(0);
                f_404dc0(a[0], a[1], a[2], a[3], 1);
            }
        } else {
            k = numbers_read(s, a, 3);
            if (k) {
                n += k;
                if (g_471384 != 1 || g_471380 != a[0]) {
                    f_4235e0(0);
                    f_404dc0(a[0], a[1], a[2], 2, 1);
                }
            }
        }
    } else if (IS("egex", 4)) {
        n = 4;
        s += n;
        k = numbers_read(s, a, 2);
        if (k) {
            n += k;
            if (g_471384 != 1 || g_471380 != a[0]) {
                f_417e40();
                f_4235e0(0);
                f_405930(a[0], a[1], 1);
            }
        }
    } else if (IS("eg", 2)) {
        s += 2;
        n = 2;
        k = numbers_read(s, a, 4);
        if (k) {
            n += k;
            if (g_471384 != 1 || g_471380 != a[0]) {
                f_417e40();
                f_4235e0(0);
                f_404dc0(a[0], a[1], a[2], a[3], 1);
            }
        } else {
            k = numbers_read(s, a, 3);
            if (k) {
                n += k;
                if (g_471384 != 1 || g_471380 != a[0]) {
                    f_417e40();
                    f_4235e0(0);
                    f_404dc0(a[0], a[1], a[2], 2, 1);
                }
            }
        }
    } else if (IS("poshg", 5)) {
        n = 5;
        s += n;
        k = numbers_read(s, a, 2);
        if (k) {
            n += k;
            f_405e50(a[0], a[1], 0);
        }
    } else if (IS("movehg", 6)) {
        n = 6;
        s += n;
        k = numbers_read(s, a, 3);
        if (k) {
            n += k;
            f_405e50(a[0], a[1], a[2]);
        }
    } else if (IS("mhgex", 5)) {
        n = 5;
        s += n;
        k = numbers_read(s, a, 2);
        if (k) {
            n += k;
            if (g_471384 != 2 || g_471380 != a[0]) {
                f_4235e0(0);
                f_405930(a[0], a[1], 2);
            }
        }
    } else if (IS("mhg", 3)) {
        s += 3;
        n = 3;
        k = numbers_read(s, a, 4);
        if (k) {
            n += k;
            if (g_471384 != 2 || g_471380 != a[0]) {
                f_4235e0(0);
                f_404dc0(a[0], a[1], a[2], a[3], 2);
            }
        } else {
            k = numbers_read(s, a, 3);
            if (k) {
                n += k;
                if (g_471384 != 2 || g_471380 != a[0]) {
                    f_4235e0(0);
                    f_404dc0(a[0], a[1], a[2], 2, 2);
                }
            }
        }
    } else if (IS("hgex", 4)) {
        n = 4;
        s += n;
        k = numbers_read(s, a, 2);
        if (k) {
            n += k;
            if (g_471384 != 2 || g_471380 != a[0]) {
                f_417e40();
                f_4235e0(0);
                f_405930(a[0], a[1], 2);
            }
        }
    } else if (IS("hg", 2)) {
        s += 2;
        n = 2;
        k = numbers_read(s, a, 4);
        if (k) {
            n += k;
            if (g_471384 != 2 || g_471380 != a[0]) {
                f_417e40();
                f_4235e0(0);
                f_404dc0(a[0], a[1], a[2], a[3], 2);
            }
        } else {
            k = numbers_read(s, a, 3);
            if (k) {
                n += k;
                if (g_471384 != 2 || g_471380 != a[0]) {
                    f_417e40();
                    f_4235e0(0);
                    f_404dc0(a[0], a[1], a[2], 2, 2);
                }
            }
        }
    } else if (IS("selmessex", 9)) {
        s += 9;
        n = 9;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            n += f_4194f0(a[0], s + k);
        }
    } else if (IS("selmess", 7)) {
        s += 7;
        n = 7;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            n += f_418870(a[0], s + k);
        }
    } else if (IS("pon", 3)) {
        n = 3;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            f_423600(1, a[0]);
        } else {
            f_423600(1, 0);
        }
    } else if (IS("poff", 4)) {
        n = 4;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            f_423600(0, a[0]);
        } else {
            f_423600(0, 0);
        }
    } else if (IS("settime", 7)) {
        n = 7;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            g_471388 = a[0];
        }
    } else if (IS("ton", 3)) {
        n = 3;
        f_41f840(1);
    } else if (IS("toff", 4)) {
        n = 4;
        f_41f840(0);
    } else if (IS("doki", 4)) {
        n = 4;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            f_4237b0(a[0]);
        } else {
            f_4237b0(0);
        }
    } else if (IS("twait", 5)) {
        n = 5;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            timer_start(&g_464bac);
            t = g_464bac - g_464bb0;
            if (t < (DWORD)a[0]) {
                g_464bb4 = a[0] - t;
                f_424e30(g_464bb4, 0);
            }
        } else {
            timer_start(&g_464bb0);
        }
    } else if (IS("pwait", 5)) {
        n = 5;
        f_4250a0(0);
    } else if (IS("kwait", 5)) {
        n = 5;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            f_424e30(a[0], 1);
        }
    } else if (IS("wait", 4)) {
        n = 4;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            f_424e30(a[0], 0);
        }
    } else if (IS("muss", 4)) {
        n = 4;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            if (g_471420 != -1) {
                cd_stop(g_hwnd, a[0]);
                g_471420 = -1;
            }
        } else {
            if (g_471420 != -1) {
                cd_stop(g_hwnd, 0);
                g_471420 = -1;
            }
        }
    } else if (IS("mus", 3)) {
        s += 3;
        n = 3;
        k = numbers_read(s, a, 2);
        if (k) {
            n += k;
            if (g_471420 != a[0]) {
                cd_play(g_hwnd, a[0], 0, 0, a[1], 1);
                g_471420 = a[0];
            }
        } else {
            k = numbers_read(s, a, 1);
            if (k) {
                n += k;
                if (g_471420 != a[0]) {
                    cd_play(g_hwnd, a[0], 0, 0, 1, 1);
                    g_471420 = a[0];
                }
            }
        }
    } else if (IS("pmuss", 5)) {
        n = 5;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            if (g_471424 != -1) {
                wave_close(a[0], 0, 0);
                f_425820(g_471424);
                g_471424 = -1;
            }
        } else {
            if (g_471424 != -1) {
                wave_close(0, 0, 0);
                f_425820(g_471424);
                g_471424 = -1;
            }
        }
    } else if (IS("pmus", 4)) {
        n = 4;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            if (g_471424 != a[0]) {
                f_4258b0(a[0], 1);
                f_425980(a[0], 1);
                g_471424 = a[0];
            }
        }
    } else if (IS("pcms", 4)) {
        n = 4;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            wave_close(a[0], 0, 0);
        } else {
            wave_close(0, 0, 0);
        }
        if (g_471424 != -1) {
            f_425820(g_471424);
            g_471424 = -1;
        }
    } else if (IS("pcmf", 4)) {
        n = 4;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            f_425820(a[0]);
        } else {
            f_425820(-1);
        }
    } else if (IS("pcml", 4)) {
        n = 4;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            f_4258b0(a[0], 0);
        }
    } else if (IS("pcm", 3)) {
        n = 3;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            f_425980(a[0], 0);
        }
    } else if (IS("snow_start", 10)) {
        n = 10;
        s += n;
        k = numbers_read(s, a, 2);
        if (k) {
            n += k;
            f_428e60(a[0], a[1]);
        }
    } else if (IS("snow_stop", 9)) {
        n = 9;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            f_428f90(a[0]);
        }
    } else if (IS("snow_wait", 9)) {
        n = 9;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            f_428e20(a[0]);
        }
    } else if (IS("rain_start", 10)) {
        n = 10;
        s += n;
        k = numbers_read(s, a, 2);
        if (k) {
            n += k;
            f_429740(a[0], a[1]);
        }
    } else if (IS("rain_stop", 9)) {
        n = 9;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            f_429840(a[0]);
        }
    } else if (IS("rain_wait", 9)) {
        n = 9;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            f_429700(a[0]);
        }
    } else if (IS("snowex_start", 12)) {
        n = 12;
        s += n;
        k = numbers_read(s, a, 2);
        if (k) {
            n += k;
            f_42a020(a[0], a[1]);
        }
    } else if (IS("snowex_stop", 11)) {
        n = 11;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            f_42a150(a[0]);
        }
    } else if (IS("snowex_wait", 11)) {
        n = 11;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            f_429fe0(a[0]);
        }
    } else if (IS("snowex", 6)) {
        n = 6;
        f_42a020(1, 0);
    } else if (IS("snow", 4)) {
        n = 4;
        f_428e60(1, 0);
    } else if (IS("rain", 4)) {
        n = 4;
        f_429740(1, 0);
    } else if (IS("event", 5)) {
        n = 5;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            f_438be0(a[0]);
        }
    } else if (IS("ev_day_add_set", 14)) {
        n = 14;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            f_40c6a0(a[0] + g_today);
        }
    } else if (IS("ev_day_add", 10)) {
        n = 10;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            f_40c650(a[0]);
        }
    } else if (IS("ev_day_set", 10)) {
        n = 10;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            f_40c6a0(a[0]);
        }
    } else if (IS("ev_hp_add", 9)) {
        n = 9;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            if (g_hp <= 99)
                f_4237e0(a[0]);
        }
    } else if (IS("ev_hp_sub", 9)) {
        n = 9;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            if (g_hp >= 0)
                f_4238e0(a[0]);
        }
    } else if (IS("ev_hp_set", 9)) {
        n = 9;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            if (a[0] > 99)
                a[0] = 99;
            if (g_hp > a[0])
                f_4238e0(g_hp - a[0]);
            else if (g_hp < a[0])
                f_4237e0(a[0] - g_hp);
        }
    } else if (IS("ev_hp_half", 10)) {
        n = 10;
        k = g_hp / 2;
        if (k)
            f_4238e0(k);
    } else if (IS("ev_krm_add", 10)) {
        n = 10;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            f_4239d0(a[0]);
        }
    } else if (IS("ev_krm_sub", 10)) {
        n = 10;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            f_423a00(a[0]);
        }
    } else if (IS("ev_krm_set", 10)) {
        n = 10;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            f_423a30(a[0]);
        }
    } else if (IS("ev_krm_lie", 10)) {
        n = 10;
        f_4239d0((g_471754 + 3) * g_471754);
    } else if (IS("ev_exp_add", 10)) {
        n = 10;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            f_40c740(a[0]);
        }
    } else if (IS("ev_love_add_type", 16)) {
        n = 16;
        s += n;
        k = numbers_read(s, a, 4);
        if (k) {
            n += k;
            f_40c860(a[0], a[1], a[2], a[3]);
        }
    } else if (IS("ev_love_sub_type", 16)) {
        n = 16;
        s += n;
        k = numbers_read(s, a, 4);
        if (k) {
            n += k;
            f_40c8d0(a[0], a[1], a[2], a[3]);
        }
    } else if (IS("ev_love_add", 11)) {
        n = 11;
        s += n;
        k = numbers_read(s, a, 2);
        if (k) {
            n += k;
            f_40c7f0(a[0], a[1]);
        }
    } else if (IS("ev_love_sub", 11)) {
        n = 11;
        s += n;
        k = numbers_read(s, a, 2);
        if (k) {
            n += k;
            f_40c830(a[0], a[1]);
        }
    } else if (IS("ev_lie_add", 10)) {
        n = 10;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            f_40c7b0(a[0]);
        }
    } else if (IS("ev_lie_sub", 10)) {
        n = 10;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            f_40c7d0(a[0]);
        }
    } else if (IS("q", 1)) {
        n = 1;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            f_40b8f0(a[0]);
        }
    } else if (IS("setp", 4)) {
        n = 4;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            g_471428 = a[0];
        }
    } else if (IS("p", 1)) {
        s += 1;
        n = 1;
        k = numbers_read(s, a, 2);
        if (k) {
            n += k;
            f_40baa0(a[0], a[1], 0);
        }
    } else if (IS("f", 1)) {
        n = 1;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            f_40ba00(a[0]);
        }
    } else if (IS("m", 1)) {
        n = 1;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            f_40c520(a[0]);
        }
    } else if (IS("d", 1)) {
        n = 1;
        s += n;
        k = numbers_read(s, a, 1);
        if (k) {
            n += k;
            f_40c5c0(a[0]);
        }
    } else if (IS("STOP", 4)) {
        n = 4;
    }
    return n;
}

/* % in the text: writes what stands for it to out, and how many letters that is to len.
 * How many bytes of s it took. */
// FUNCTION 0x431AD0
int insert_make(BYTE *s, BYTE *out, int *len)
{
    int   n[20], k, c, day;
    BYTE *p;

    k = 0;
    *len = 0;
    if (text_same((BYTE *)"PMDW", s, 4)) {
        k = 4;
        c = numbers_read(s + k, n, 1);
        if (c) {
            k += c;
            day = n[0] + g_day_from;
            if (day < 120) {
                str_format(out, (BYTE *)"%!d\214\216%!d\223\372%s\227j\223\372", g_day_month[day], g_day_mday[day], g_wday_name[g_day_wday[day]]);
                *len = str_size(out) >> 1;
            }
        }
    } else if (text_same((BYTE *)"MDW", s, 3)) {
        k = 3;
        c = numbers_read(s + k, n, 1);
        if (c) {
            k += c;
            day = n[0] + g_today;
            if (day < 120) {
                str_format(out, (BYTE *)"%!d\214\216%!d\223\372%s\227j\223\372", g_day_month[day], g_day_mday[day], g_wday_name[g_day_wday[day]]);
                *len = str_size(out) >> 1;
            }
        }
    } else if (text_same((BYTE *)"PRODAY", s, 6)) {
        k = 6;
        c = numbers_read(s + k, n, 1);
        if (c) {
            k += c;
            str_format(out, (BYTE *)"%!d\214\216%!d\223\372%s\227j\223\372", g_day_month[g_days[n[0]]], g_day_mday[g_days[n[0]]], g_wday_name[g_day_wday[g_days[n[0]]]]);
            *len = str_size(out) >> 1;
        }
    } else if (text_same((BYTE *)"DAY", s, 3)) {
        k = 3;
        c = numbers_read(s + k, n, 1);
        if (c) {
            k += c;
            str_format(out, (BYTE *)"%!d", g_day_mday[n[0] + g_today]);
            *len = str_size(out) >> 1;
        }
    } else if (text_same((BYTE *)"F", s, 1)) {
        k = 1;
        c = numbers_read(s + k, n, 1);
        if (c) {
            k += c;
            n[1] = n[0] / 10;
            n[2] = n[0] % 10;
            if (n[2] == 0) {
                str_format(out, (BYTE *)"%s", g_names[n[1]]);
                *len = str_size(out) >> 1;
            } else {
                n[3] = str_size((BYTE *)g_names[n[1]]) >> 1;
                if (n[2] <= n[3]) {
                    p = (BYTE *)&g_names[n[1]][(n[2] - 1) * 2];
                    out[0] = p[0];
                    out[1] = p[1];
                    out[2] = 0;
                    *len = str_size(out) >> 1;
                }
            }
        }
    } else if (text_same((BYTE *)"N", s, 1)) {
        k = 1;
        c = numbers_read(s + k, n, 1);
        if (c) {
            k += c;
            n[1] = n[0] / 100;
            n[2] = n[0] % 100;
            switch (n[1]) {
            case 0:
                if (n[2] == 0 && g_person[0].call == 0) {
                    str_format(out, (BYTE *)"%s\214N", g_names[1]);
                    *len = str_size(out) >> 1;
                }
                break;
            case 1:
                if (n[2] == 0) {
                    switch (g_person[1].call) {
                    case 0:
                        str_format(out, (BYTE *)"\203o\203C\203g\214N");
                        *len = str_size(out) >> 1;
                        break;
                    case 1:
                        str_format(out, (BYTE *)"%s\214N", g_names[1]);
                        *len = str_size(out) >> 1;
                        break;
                    }
                }
                break;
            case 2:
                if (n[2] == 0 && g_person[2].call == 0) {
                    str_format(out, (BYTE *)"%s", g_names[1]);
                    *len = str_size(out) >> 1;
                }
                break;
            case 3:
                if (n[2] == 0 && g_person[3].call == 0) {
                    str_format(out, (BYTE *)"%s\214N", g_names[0]);
                    *len = str_size(out) >> 1;
                }
                break;
            case 4:
                if (n[2] == 0 && g_person[4].call == 0) {
                    str_format(out, (BYTE *)"%s\202\263\202\361", g_names[0]);
                    *len = str_size(out) >> 1;
                }
                break;
            case 5:
                if (n[2] == 0 && g_person[5].call == 0) {
                    str_format(out, (BYTE *)"%s\202\263\202\361", g_names[0]);
                    *len = str_size(out) >> 1;
                }
                break;
            case 6:
                if (n[2] == 0 && g_person[6].call == 0) {
                    str_format(out, (BYTE *)"%s", g_names[1]);
                    *len = str_size(out) >> 1;
                }
                break;
            case 7:
                if (n[2] == 0 && g_person[7].call == 0) {
                    str_format(out, (BYTE *)"%s\214N", g_names[0]);
                    *len = str_size(out) >> 1;
                }
                break;
            }
        }
    }
    return k;
}

/* 1 when the first n bytes are the same */
// FUNCTION 0x431EB0
int text_same(BYTE *a, BYTE *b, int n)
{
    int i;

    for (i = 0; i < n; i++)
        if (*a++ != *b++)
            return 0;
    return 1;
}

/* Up to max numbers with spaces or commas between them. How many bytes that took, 0 when
 * there are too few. */
// FUNCTION 0x431EF0
int numbers_read(BYTE *s, int *out, int max)
{
    int  n = 0, i = 0, in;
    BYTE c;

    n = 0;
    *out = 0;
    i = 0;
    in = 0;
    while (1) {
        c = *s++;
        if (c >= '0' && c <= '9') {
            if (i >= max)
                goto bad;
            n++;
            in = 1;
            *out = *out * 10 + c - '0';
        } else if (c == ' ' || c == ',') {
            if (in) {
                out++;
                in = 0;
                i++;
                *out = 0;
            }
            n++;
        } else
            break;
    }
    if (in)
        i++;
    if (i < max) {
bad:
        n = 0;
    }
    return n;
}
