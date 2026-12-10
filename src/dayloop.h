#ifndef WA_DAYLOOP_H
#define WA_DAYLOOP_H

/* The game's day loop (WhiteAlb.exe 0x4240f0): a state machine kept in the save
 * block (main_state, +0x18) that walks each day through its time slots, asks the
 * lifted schedule logic (src/x86_logic.c) which event to play, and runs it. */

/* Initialise a new game exactly like 0x425cd0, then apply the entered profile. */
void wa_game_new(void);

/* Run the day loop from the current main_state (new game or a loaded save).
 * Returns 1 to go back to the title, -1 on quit, 0 when the game has ended. */
int  wa_game_loop(void);

/* Set by the in-game load menu: the next event resumes at the saved IP. */
void wa_game_resume_next(void);

#endif
