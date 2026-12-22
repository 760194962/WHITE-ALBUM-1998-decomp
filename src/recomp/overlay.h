/* The port's own menus over the recompiled game, as in the ToHeart port:
 * F1 / Start: settings (volumes, auto-read, scaling, controls);
 * F9 / ZL+ZR+Start: debug (force skip, weather, the game's numbers). */
#ifndef WA_RECOMP_OVERLAY_H
#define WA_RECOMP_OVERLAY_H
#include <SDL.h>
#include <stdint.h>
#include <stdio.h>

void ov_init(const char *save_dir);
int  ov_is_open(void);
/* Every SDL event goes here first; 1 = taken (the game does not see it). */
int  ov_event(const SDL_Event *e);
/* Drawn over a copy of the 640x480 picture, never into the game's own. */
void ov_draw(uint32_t *argb);
/* At each GetKeyboardState of the game: the keys it will read, to which the
 * skip and auto-read presses are added; debug actions run here. */
void ov_poll(uint8_t keys[256]);
uint32_t ov_logo_skip(const uint8_t keys[256]);   /* ms to add to GetTickCount */

void ov_notice(const char *msg);    /* a line at the top of the picture for a few seconds */
int  ov_notice_active(void);       /* keep repainting for it */

int  ov_scale_mode(void);          /* 0 smooth, 1 sharp, 2 integer */
int  ov_fullscreen(void);
int  ov_bgm_pct(void);
int  ov_se_pct(void);

/* win32.c, for the menus */
void rc_vk(int vk, int down);      /* a key as the game hears it */
void rc_rclick(int down);          /* the right button where the mouse is */
void rc_lclick(int down);          /* the left button where the mouse is */
void rc_mouse_move(int x, int y);  /* the pointer to game coordinates */
void rc_mouse_get(int *x, int *y);
int  ov_cursor_active(void);       /* the stick is the pointer: draw it, keep repainting */
void rc_release_keys(void);        /* every key and button up */
#define SAVE_FAILED "SAVE FAILED - IS THE CARD FULL?"
/* A file of the save directory, written whole: the old one stays until the new one is complete.
 * rc_save_close returns 0 when it is in place; a failure is shown to the player. */
FILE *rc_save_open(const char *path, const char *mode);
int  rc_save_close(FILE *f, const char *path);
void rc_apply_video(void);
void rc_apply_volume(void);
int  rc_cd_track(void);            /* -1 when no music plays */
#endif
