#ifndef WA_EFFECTS_H
#define WA_EFFECTS_H

#include <stdint.h>

/* [0x47138c]: the weather kept with the save */
typedef enum {
    WA_WEATHER_NONE   = 0,
    WA_WEATHER_SNOW   = 1,
    WA_WEATHER_RAIN   = 2,
    WA_WEATHER_SNOWEX = 3
} WaWeatherType;

enum { WA_FX_SNOW = 0, WA_FX_RAIN = 1, WA_FX_SNOWEX = 2 };

void          wa_fx_init(void);
void          wa_fx_shutdown(void);

/* the exe's weather (see effects.c): kind WA_FX_*; start mode 0 empty, 1 full;
 * stop mode 0 at once, 1 falling out; wait the ms between new flakes */
void          wa_fx_start(int kind, int mode, int wait);
void          wa_fx_stop(int kind, int mode);
void          wa_fx_stop_all(int mode);
void          wa_fx_wait(int kind, int ms);
void          wa_fx_restore(void);   /* after a load */
void          wa_fx_set_weather(WaWeatherType type);   /* debug menu */
WaWeatherType wa_fx_get_weather(void);

/* compose_scene marks the picture before and after the characters, so the
 * back layer of flakes falls behind them */
void          wa_fx_mark_under(const uint8_t *fb);
void          wa_fx_mark_after(const uint8_t *fb);
/* the 8-bit picture to show: fb, or a copy with the weather drawn in */
const uint8_t *wa_fx_frame(const uint8_t *fb);

#endif /* WA_EFFECTS_H */
