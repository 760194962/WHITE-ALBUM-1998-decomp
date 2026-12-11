#ifndef WA_EFFECTS_H
#define WA_EFFECTS_H

#include <stdint.h>

typedef enum {
    WA_WEATHER_NONE   = 0,
    WA_WEATHER_SNOW   = 1,
    WA_WEATHER_RAIN   = 2,
    WA_WEATHER_SNOWEX = 3
} WaWeatherType;

void          wa_fx_init(void);
void          wa_fx_shutdown(void);

void          wa_fx_set_weather(WaWeatherType type);
void          wa_fx_set_snow_rate(int spawn_interval_ms);
void          wa_fx_set_snow_wait(int ms);   /* #snow_wait */
WaWeatherType wa_fx_get_weather(void);

/* Update and draw weather particles onto the 640x480 ARGB8888 framebuffer. */
void          wa_fx_draw_weather(uint32_t *argb);

/* Screen shake (#doki) & wipe transition helpers */
void          wa_fx_shake(int intensity, int duration_ms);
void          wa_fx_blind_wipe(int steps);

#endif /* WA_EFFECTS_H */
