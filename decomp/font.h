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
    int  kind;
    int  x, y;
    int  cols;
    int  u10;
    int  size, size0;       /* of the letters; the second of each is the one to go back to */
    int  gap, gap0;
    int  u24;
    int  u28, u2c;
    BYTE colour, colour0;
    BYTE shade, shade0;
    int  u34, u38, u3c, u40, u44, u48, u4c, u50, u54, u58, u5c, u60, u64, u68, u6c, u70, u74, u78;
    int  kind0;
    int  u80, u84;
    int  u88[5];
    int  now_x, now_y;      /* where the next letter goes */
    int  line_x;
    int  ua8[10];
    int  ud0;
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

/* log.c */
void log_clear(void);
void log_alloc(int n, int pages);
void log_free(void);
void log_letter(int size, int colour, int shade, int x, int y);
void log_number(UINT n);
void log_page(void);
BYTE *log_text(int back);

/* message.c */
void box_set(TextBox *b, int kind, int x, int y, int cols, int ud0, int u10);
void box_reset(TextBox *b, int size, int gap, int colour, int shade, int u28, int u2c, int u34, int u38);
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

#endif
