#pragma once
#include <windows.h>
#include <stdint.h>
#include "sigs.h"
#define glog(...) ((void)0)
extern uint32_t g_addr[S_COUNT];
extern char g_dir[MAX_PATH];
int iat_hook(HMODULE mod, const char *dll, const char *fn, void *nf, void **old);
uint8_t *read_file(const char *name, DWORD *n);
void install(void);
/* text.c */
int text_init(void);
uint8_t *text_eng(const char *path, const uint8_t *raw, int n, int *out);
/* font.c */
typedef struct { uint8_t *data; int w, h, xo, yo; } Spr;
int font_init(void);
int font_index(wchar_t c);
wchar_t font_uni(int idx);
Spr *font_glyph(const Spr *font, int idx);
int font_adv(const Spr *font, int idx);
Spr *font_small(int idx);
#define FS 22
const uint8_t *font_raw(int idx, int *w);
uint8_t *text_name(const uint8_t *s);
uint8_t *text_ui(const uint8_t *s);
#define JPL(s) ((uint8_t)(s)[0] >= 0x81 && (uint8_t)(s)[1] >= 0x81)
#define JPI(s) (((uint8_t)(s)[0] - 0x81) * 126 + (uint8_t)(s)[1] - 0x81)
/* movie.c */
void movie_init(HMODULE exe);
void movie_open(const char *path);
void movie_add(const char *mv, const char *tm, const uint8_t *t);
int can_break(const uint8_t *a, const uint8_t *b);
/* map.c */
uint8_t *map_patch(uint8_t *raw, int n);
