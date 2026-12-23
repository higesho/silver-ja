/* 日本語の字形。SILVER_JP\font.bin（tools/make_font.py が作る）を読み、ゲームの字形と同じ形に直して渡す */
#include "silverjp.h"
#include <stdlib.h>
#include <string.h>
/* font.bin: "SJF2", 字数, 大きさ数, 大きさごとに {一辺, 1 字の幅（0=幅の表）, 上へのずれ}、文字コード（2 バイト×字数）、幅の表、字形（1 点 1 バイト、0=透明 1-15=ゲームの灰色の番号、行順）*/
static uint8_t *g_b; static int g_n, g_ns; static const uint16_t *g_u; static struct { int sz, adv, yo; const uint8_t *px; } g_s[4]; static const uint8_t *g_w;
static Spr *g_c[8][16000 / 1]; static struct { const Spr *font; int size; } g_f[8]; static int g_nf;
int font_init(void)
{
    DWORD n; const uint32_t *h; int i; const uint8_t *p; g_b = read_file("font.bin", &n); if (!g_b || n < 32) return 0;
    h = (const uint32_t *)g_b; if (h[0] != 0x32464a53) return 0;
    g_n = h[1]; g_ns = h[2]; if (g_n > 15876 || g_ns > 4) return 0;
    g_u = (const uint16_t *)(h + 3 + g_ns * 3); g_w = (const uint8_t *)(g_u + g_n + (g_n & 1)); p = g_w + ((g_n + 3) & ~3);
    for (i = 0; i < g_ns; i++) { g_s[i].sz = h[3 + i * 3]; g_s[i].adv = h[4 + i * 3]; g_s[i].yo = (int)h[5 + i * 3]; g_s[i].px = p; p += g_n * g_s[i].sz * g_s[i].sz; }
    return g_s[0].sz == FS && p <= g_b + n;
}
int font_index(wchar_t c) { int a = 0, b = g_n - 1; while (a <= b) { int m = (a + b) / 2; if (g_u[m] == c) return m; if (g_u[m] < c) a = m + 1; else b = m - 1; } return -1; }
wchar_t font_uni(int i) { return i >= 0 && i < g_n ? g_u[i] : 0; }
static int font_slot(const Spr *f)
{
    int i; for (i = 0; i < g_nf; i++) if (g_f[i].font == f) return i;
    if (g_nf == 8) return 0;
    g_f[g_nf].font = f; g_f[g_nf].size = f['H'].h >= 13 || g_ns < 2 ? 0 : 1;
    return g_nf++;
}
static Spr *outlined(int i, int ink, int edge);
Spr *font_glyph(const Spr *f, int i)
{
    int s = font_slot(f), z = g_f[s].size, sz = g_s[z].sz, w = 0, x, y; const uint8_t *px; Spr *g; uint8_t *d, *o;
    if (i < 0 || i >= g_n) i = 0;
    if (g_c[s][i]) return g_c[s][i];
    if (z == g_ns - 1 && z) { g = outlined(i, 1, 3); if (!g) return (Spr *)&f['?']; g->yo = g_s[z].yo - 1; return g_c[s][i] = g; }   /* 地図の行き先の字: 1 番の字に 3 番の縁 */
    w = g_s[z].adv ? g_s[z].adv : g_w[i];
    px = g_s[z].px + i * sz * sz;
    d = (uint8_t *)malloc(sizeof(Spr) + 4 + sz * (2 + sz * 2 + 2)); if (!d) return (Spr *)&f['?'];
    g = (Spr *)d; g->data = d + sizeof(Spr); g->w = w; g->h = sz; g->xo = 0; g->yo = g_s[z].yo;
    o = g->data; o[0] = (uint8_t)w; o[1] = 0; o[2] = (uint8_t)sz; o[3] = 0; o += 4;
    for (y = 0; y < sz; y++) {
        uint8_t *l = o; const uint8_t *r = px + y * sz; o += 2;
        for (x = 0; x < w;) { int k = x, t = r[x] != 0; while (x < w && (r[x] != 0) == t) x++; if (!t) *o++ = (uint8_t)(k - x); else { *o++ = (uint8_t)(x - k); while (k < x) *o++ = r[k++]; } }
        l[0] = (uint8_t)(o - l - 2); l[1] = 0;
    }
    return g_c[s][i] = g;
}
/* 大きい字の点の並び（一辺 FS、値 0-15）と幅 */
const uint8_t *font_raw(int i, int *w) { if (i < 0 || i >= g_n) i = 0; *w = g_s[0].adv ? g_s[0].adv : g_w[i]; return g_s[0].px + i * g_s[0].sz * g_s[0].sz; }
/* 字送り（次の字までの点数） */
int font_adv(const Spr *f, int i) { int z = g_f[font_slot(f)].size; if (i < 0 || i >= g_n) i = 0; return g_s[z].adv ? g_s[z].adv : g_w[i] + 1; }
/* 12 点の字に縁を付けた字形を作る。ink=字の番号、edge=縁の番号 */
static Spr *outlined(int i, int ink, int edge)
{
    int z = g_ns - 1, sz = g_s[z].sz, x, y, a, b, w = sz + 2; const uint8_t *px; uint8_t t[20][20] = { { 0 } }, *d, *o; Spr *g;
    if (i < 0 || i >= g_n || sz > 16) i = 0;
    px = g_s[z].px + i * sz * sz;
    for (y = 0; y < sz; y++) for (x = 0; x < sz; x++) if (px[y * sz + x]) for (a = 0; a < 3; a++) for (b = 0; b < 3; b++) if (!t[y + a][x + b]) t[y + a][x + b] = 1;
    for (y = 0; y < sz; y++) for (x = 0; x < sz; x++) if (px[y * sz + x]) t[y + 1][x + 1] = 2;
    d = (uint8_t *)malloc(sizeof(Spr) + 4 + w * (2 + w * 2 + 2)); if (!d) return 0;
    g = (Spr *)d; g->data = d + sizeof(Spr); g->w = w; g->h = w; g->xo = -1; g->yo = -1; o = g->data; o[0] = (uint8_t)w; o[1] = 0; o[2] = (uint8_t)w; o[3] = 0; o += 4;
    for (y = 0; y < w; y++) {
        uint8_t *l = o; o += 2;
        for (x = 0; x < w;) { int k = x, q = t[y][x] != 0; while (x < w && (t[y][x] != 0) == q) x++; if (!q) *o++ = (uint8_t)(k - x); else { *o++ = (uint8_t)(x - k); while (k < x) *o++ = (uint8_t)(t[y][k++] == 2 ? ink : edge); } }
        l[0] = (uint8_t)(o - l - 2); l[1] = 0;
    }
    return g;
}
/* 顔の下の名前などの小さい字（白い字に黒い縁） */
Spr *font_small(int i)
{
    static Spr *c[15876]; if (i < 0 || i >= g_n) i = 0;
    return c[i] ? c[i] : (c[i] = outlined(i, 0x0f, 0));
}
