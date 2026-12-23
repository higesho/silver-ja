/* ムービーの字幕。明るさの面（Y、下の行から並ぶ）を送るところに割り込み、写しに字を描いてから渡す。時刻は送った枚数（1 秒 25 枚）で数える */
#include "silverjp.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#define VW 640
#define VH 224
typedef struct { int a, b; char mv[16]; const uint8_t *t; } Sub;
static Sub g_sub[64]; static int g_n, g_cur = -1, g_ver; int g_mvf; static char g_mv[16];
static uint8_t g_al[VW * VH], g_ed[VW * VH]; static int g_top, g_bot; static uint8_t *g_b[3];
static void(APIENTRY *o_ts)(int, int, int, int, int, int, int, int, const void *);
static void(APIENTRY *p_gi)(int, int *);
void movie_add(const char *mv, const char *tm, const uint8_t *t) { double a, b; if (g_n < 64 && sscanf(tm, "%lf-%lf", &a, &b) == 2) { Sub *s = &g_sub[g_n++]; s->a = (int)(a * 25); s->b = (int)(b * 25); strncpy(s->mv, mv, 15); s->t = t; } }
void movie_open(const char *path)
{
    const char *p = path, *q; for (q = path; *q; q++) if (*q == '/' || *q == '\\') p = q + 1;
    install(); strncpy(g_mv, p, 15); g_mvf = 0; g_cur = -1; glog("movie %s subs %d", path, g_n);
}
static int adv(const uint8_t *s) { int w = 0; if (JPL(s)) { font_raw(JPI(s), &w); return w + 1; } return 8; }
static void line(const uint8_t *a, const uint8_t *b, int y0)
{
    const uint8_t *s; int w = 0, x; for (s = a; s < b; s += JPL(s) ? 2 : 1) w += adv(s); x = (VW - w) / 2;
    for (s = a; s < b; x += adv(s), s += JPL(s) ? 2 : 1) {
        int gw = 0, i, j; const uint8_t *q = JPL(s) ? font_raw(JPI(s), &gw) : 0; if (!q || x < 2 || x + gw > VW - 2) continue;
        for (j = 0; j < FS; j++) for (i = 0; i < gw; i++) if (q[j * FS + i] >= 6) { uint8_t v = (uint8_t)((q[j * FS + i] - 5) * 25); int o = (y0 + j) * VW + x + i; if (v > g_al[o]) g_al[o] = v; }
    }
}
static void render(const uint8_t *t)
{
    const uint8_t *s, *e, *best = 0; int w = 0, x = 0, bd = 9999, i, j, a, b; for (s = t; *s; s += JPL(s) ? 2 : 1) w += adv(s); e = s;
    memset(g_al, 0, sizeof g_al); memset(g_ed, 0, sizeof g_ed);
    if (w > VW - 50) for (s = t; *s;) { const uint8_t *n = s + (JPL(s) ? 2 : 1); wchar_t c = JPL(s) ? font_uni(JPI(s)) : *s; int d; x += adv(s); d = abs(x - w / 2) - (c == L'、' || c == L'。' ? 220 : *n && c >= 0x3041 && c <= 0x3096 && JPL(n) && font_uni(JPI(n)) >= 0x30a1 ? 70 : 0); if (*n && can_break(s, n) && x < VW - 24 && w - x < VW - 24 && d < bd) { bd = d; best = n; } s = n; }
    g_bot = VH - 6; if (best) { g_top = g_bot - FS * 2; line(t, best, g_top); line(best, e, g_top + FS); } else { g_top = g_bot - FS; line(t, e, g_top); }
    for (j = g_top; j < g_bot; j++) for (i = 2; i < VW - 2; i++) if (g_al[j * VW + i] > 60) for (b = -2; b < 3; b++) for (a = -2; a < 3; a++) if (abs(a) + abs(b) < 4) g_ed[(j + b) * VW + i + a] = 1;
    g_top = (g_top - 2) & ~1; g_bot += 2; glog("sub %d t%u w%d %s", g_mvf, GetTickCount(), w, best ? "2" : "1");
}
static void APIENTRY h_ts(int tg, int lv, int x, int y, int w, int h, int f, int ty, const void *px)
{
    int Yp = w == VW && h == VH, k = -1, i, st = 0, n, a, b;
    if (f != 0x1903 || !px || x || y || !g_n || (!Yp && !(w == VW / 2 && h == VH / 2))) goto pass;
    if (Yp) {
        if (++g_mvf == 1) glog("first frame t%u", GetTickCount()); g_ver = 0;
        for (i = 0; i < g_n; i++) if (!_stricmp(g_sub[i].mv, g_mv) && g_mvf >= g_sub[i].a && g_mvf < g_sub[i].b) k = i;
        if (k != g_cur) { g_cur = k; if (k >= 0) render(g_sub[k].t); }
    } else g_ver++;
    if (g_cur < 0 || g_ver > 2) goto pass;
    if (!p_gi) { *(void **)&p_gi = (void *)GetProcAddress(GetModuleHandleA("opengl32.dll"), "glGetIntegerv"); if (!p_gi) goto pass; }
    p_gi(0x0CF2, &st); if (!st) { int al = 4; p_gi(0x0CF5, &al); st = (w + al - 1) / al * al; }
    if (st > 4096) goto pass;
    n = st * h; if (!g_b[g_ver] && !(g_b[g_ver] = (uint8_t *)malloc(4096 * VH))) goto pass;
    memcpy(g_b[g_ver], px, n - st + w);
    for (b = g_top; b < g_bot; b++) for (a = 0; a < VW; a++) if (g_ed[b * VW + a]) { int r = VH - 1 - b; if (Yp) { uint8_t v = g_al[b * VW + a]; g_b[0][r * st + a] = (uint8_t)(16 + v * 219 / 250); } else g_b[g_ver][r / 2 * st + a / 2] = 128; }
    px = g_b[g_ver];
pass:
    o_ts(tg, lv, x, y, w, h, f, ty, px);
}
void movie_init(HMODULE exe) { iat_hook(exe, "OPENGL32.dll", "glTexSubImage2D", h_ts, (void **)&o_ts); }
