/* Letters, the text already read, and the text window. Not in wa.h: see line.h. */
#ifndef FONT_H
#define FONT_H

typedef struct {            /* a picture that text is written into (0x1c bytes) */
    int     on;             /* shown only when 1 */
    int     x, y;
    int     w, h;
    HGLOBAL mem;
    WORD   *data;           /* width, height, pixels */
} Layer;

typedef struct {            /* a text window (0xd4 bytes or more) */
    BYTE  *text;
    int    x, y;
    Layer *layer;
    int    mode;            /* 0: on the screen, 1: into the layer, 2: both */
    int    size, size0;     /* of the letters; the second of each is the one to go back to */
    int    gap, gap0;       /* ms from letter to letter */
    int    wait;            /* ms still to wait for the music */
    int    line_gap, letter_gap;
    BYTE   colour, colour0;
    BYTE   shade, shade0;
    int    cols, rows;      /* 0: no end */
    int    hurry;           /* a key: the rest at once */
    int    no_hurry;
    int    key;             /* waits for a key */
    int    end;
    int    wrapped;         /* this line ended at cols */
    int    full;            /* the window is: waits for a key */
    int    u54, u58, u5c, u60;
    int    inserting;       /* takes letters from insert */
    int    u68;
    int    now;
    int    cue;             /* place in the music */
    int    count;
    int    col;
    BYTE  *p;
    int    row, u84;
    int    dirty;
    RECT   area;            /* what changed on the screen */
    int    now_x, now_y;    /* where the next letter goes */
    int    line_x;
    BYTE   insert[32];      /* a name or a date, for % */
    int    insert_n, insert_i;
    WORD  *signs;
} TextBox;

/* font.c */
void font_set(char *name);
void font_get(char *name);
void font_ask(void);
int  font_exists(void);
void font_size(int size);
int  font_create(char *name, int size, int width, int weight);
void font_free(void);
void text_draw(BYTE *s, int x, int y, BYTE colour, BYTE shade, int size, Layer *l, int mode);

int  text_run(TextBox *b);

/* log.c */
void log_clear(void);
void log_alloc(int n, int pages);
void log_free(void);
void log_letter(int size, int colour, int shade, int x, int y);
void log_number(UINT n);
void log_page(void);
BYTE *log_text(int back);
int  text_run_log(TextBox *b);

/* message.c */
void box_set(TextBox *b, BYTE *text, int x, int y, Layer *l, WORD *signs, int mode);
void box_reset(TextBox *b, int size, int gap, int colour, int shade, int line_gap, int letter_gap, int cols, int rows);
void box_colour(TextBox *b, int colour);
void box_shade(TextBox *b, int shade);
int  number_read(BYTE *s, int *out);
void letter_draw(UINT code, int x, int y, int x0, int y0, int size, BYTE colour, BYTE shade, Layer *l, int mode);
WORD *letter_get(UINT code, int *x, int *y);
void sign_draw(WORD *signs, int n, int x, int y, int x0, int y0, BYTE colour, BYTE shade, Layer *l, int mode);
WORD *sign_get(WORD *signs, int n, int *size);
void layer_init(Layer *l);
void layer_init_n(Layer *l, int n);
void layer_alloc(int w, int h, Layer *l);
void layer_free(Layer *l);
void layer_free_n(Layer *l, int n);
void layer_show(Layer *l);
void layer_show_n(Layer *l, int n);
void layer_clear(Layer *l);
int  layer_put(int x, int y, int ox, int oy, WORD *src, BYTE colour, Layer *l);

/* tag.c */
int  tag_run(BYTE *s);
int  insert_make(BYTE *s, BYTE *out, int *len);
int  text_same(BYTE *a, BYTE *b, int n);
int  numbers_read(BYTE *s, int *out, int max);

#endif
