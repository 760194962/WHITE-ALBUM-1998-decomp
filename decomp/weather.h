/* Weather. Not in wa.h: see line.h. */
#ifndef WEATHER_H
#define WEATHER_H

/* weather.c */
void snow_init(void);
void snow_free(void);
void snow_load(void);
void snow_rate(int ms);
void snow_start(int mode, int ms);
void snow_stop(int slowly);
void snow_make(int i, int mode);
void snow_step(int i, int n);
void snow_run(void);
void snow_draw(int front);
void rain_init(void);
void rain_rate(int ms);
void rain_start(int mode, int ms);
void rain_stop(int slowly);
void rain_make(int i, int mode);
void rain_step(int i, int n);
void rain_run(void);
void rain_draw(int front);
void blow_init(void);
void blow_free(void);
void blow_load(void);
void blow_rate(int ms);
void blow_start(int mode, int ms);
void blow_stop(int slowly);
void blow_make(int i, int mode);
void blow_step(int i, int n);
void blow_run(void);
void blow_draw(int front);

#endif
