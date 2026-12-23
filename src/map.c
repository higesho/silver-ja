/* 世界地図の絵（jarrah.raw）に焼き込まれた地名を、メモリ上の写しの中で日本語に描き直す。
 *  地名の字は「濃い茶の字・236 番の縁・地名ごとの番号（247〜255）の外の縁」でできている。
 *  ゲームは地名ごとの番号の色を変えて選択中の場所を示すので、同じ番号で描き直す。*/
#include "silverjp.h"
#include <string.h>
#define W 960
#define H 720
#define PX 0x32c
static const char *const NM[9] = { "VERDANTE", "HAVEN", "RAIN", "GNO", "WINTER", "SPIRES", "DEADGATE", "ATRO", "METALON" };
static uint8_t g_src[W * H], g_m[W * H], g_t[W * H];
static void one(uint8_t *p, int c, const uint8_t *name)
{
    int x, y, x0 = W, x1 = -1, y0 = H, y1 = -1, chg, n = 0, tw = 0, X, Y, a, b; const uint8_t *s;
    for (y = 0; y < H; y++) for (x = 0; x < W; x++) if (g_src[y * W + x] == c) { n++; if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y; }
    glog("map %d: %d dots %d,%d-%d,%d", c, n, x0, y0, x1, y1);
    if (n < 40 || x1 - x0 > 160 || y1 - y0 > 40 || x0 < 60 || y0 < 45 || x1 > W - 60 || y1 > H - 45) return;
    /* 外の縁の外側から塗り広げ、届かなかった所（字・縁・字の穴）を背景で埋める */
    for (y = y0; y <= y1; y++) for (x = x0; x <= x1; x++) g_m[y * W + x] = 1;
    for (chg = 1; chg;) {
        chg = 0;
        for (y = y0; y <= y1; y++) for (x = x0; x <= x1; x++) {
            int i = y * W + x; if (!g_m[i] || g_src[i] == c || g_src[i] == 236) continue;
            if (!g_m[i - 1] || !g_m[i + 1] || !g_m[i - W] || !g_m[i + W]) { g_m[i] = 0; chg = 1; }
        }
    }
    for (y = y0; y <= y1; y++) for (x = x0; x <= x1; x++) if (g_m[y * W + x]) p[y * W + x] = g_src[(y - y0 < y1 - y ? 2 * y0 - 1 - y : 2 * y1 + 1 - y) * W + x];
    /* 日本語 */
    for (s = name; JPL(s); s += 2) { int w; font_raw(JPI(s), &w); tw += w + 1; }
    X = (x0 + x1 - tw) / 2; Y = (y0 + y1) / 2 - FS / 2; memset(g_t, 0, sizeof g_t);
    for (s = name; JPL(s); s += 2) {
        int w; const uint8_t *q = font_raw(JPI(s), &w); if (!q) return;
        for (y = 0; y < FS; y++) for (x = 0; x < w; x++) if (q[y * FS + x] >= 9) g_t[(Y + y) * W + X + x] = 3;
        X += w + 1;
    }
    for (n = 3; n > 1; n--) for (y = Y - 3; y < Y + FS + 3; y++) for (x = (x0 + x1 - tw) / 2 - 3; x < X + 3; x++) if (g_t[y * W + x] == n)
        for (b = -1; b < 2; b++) for (a = -1; a < 2; a++) if (!g_t[(y + b) * W + x + a]) g_t[(y + b) * W + x + a] = (uint8_t)(n - 1);
    for (y = Y - 3; y < Y + FS + 3; y++) for (x = (x0 + x1 - tw) / 2 - 3; x < X + 3; x++) { int i = y * W + x; if (g_t[i]) p[i] = g_t[i] == 3 ? 145 : g_t[i] == 2 ? 236 : (uint8_t)c; }
}
uint8_t *map_patch(uint8_t *raw, int n)
{
    const uint32_t *h = (const uint32_t *)raw; int i; uint8_t *t;
    if (n < PX + W * H || h[1] != W || h[2] != H) { glog("map size"); return 0; }
    memcpy(g_src, raw + PX, W * H);
    for (i = 0; i < 9; i++) if ((t = text_name((const uint8_t *)NM[i]))) one(raw + PX, 247 + i, t);
    return raw;
}
