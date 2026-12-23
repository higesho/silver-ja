/* 訳文。SILVER_JP\text.tsv（UTF-8、1 行 = ファイル・行の名前・英文の照合番号・訳）で .eng の本文を差し替える */
#include "silverjp.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
typedef struct { uint32_t k, e; uint8_t *t; } Ent;      /* k = 場所＋名前、e = 英文 */
#define TN 16384
static Ent *g_a, *g_b;                                  /* 場所で引く表・英文だけで引く表 */
static uint32_t hs(uint32_t h, const char *s, int n) { while (n-- > 0) { uint8_t c = (uint8_t)*s++; if (c == '\\') c = '/'; if (c >= 'A' && c <= 'Z') c += 32; h = (h ^ c) * 16777619u; } return h; }
static uint32_t ht(const uint8_t *s) { uint32_t h = 2166136261u; while (*s) h = (h ^ *s++) * 16777619u; return h; }
static void put(Ent *t, uint32_t k, uint32_t e, uint8_t *v) { uint32_t i = k % TN; while (t[i].t) { if (t[i].k == k && t[i].e == e) return; i = (i + 1) % TN; } t[i].k = k; t[i].e = e; t[i].t = v; }
static uint8_t *get(Ent *t, uint32_t k, uint32_t e) { uint32_t i = k % TN; for (; t[i].t; i = (i + 1) % TN) if (t[i].k == k && t[i].e == e) return t[i].t; return 0; }

/* "\n" = 改行、"\f" = ページ送り、行頭の {S} = 選択キー */
static uint8_t *encode(const char *u)
{
    static wchar_t w[4096]; uint8_t *r, *o; int i = 0, n = MultiByteToWideChar(CP_UTF8, 0, u, -1, w, 4095); if (n <= 1) return 0;
    r = o = (uint8_t *)malloc(n * 2 + 2); if (!r) return 0;
    if (w[0] == '{' && w[1] < 127 && w[2] == '}') { *o++ = (uint8_t)w[1]; *o++ = 1; i = 3; }
    for (; w[i]; i++) {
        int k;
        if (w[i] == '\\' && w[i + 1] == 'n') { *o++ = 0x0d; i++; continue; }
        if (w[i] == '\\' && w[i + 1] == 'f') { *o++ = 0x0c; i++; continue; }
        if (w[i] >= 32 && w[i] < 127) { *o++ = (uint8_t)w[i]; continue; }
        k = font_index(w[i]); if (k < 0) { glog("no glyph U+%04x", w[i]); k = font_index(L'〓'); if (k < 0) k = 0; }
        *o++ = (uint8_t)(0x81 + k / 126); *o++ = (uint8_t)(0x81 + k % 126);
    }
    *o = 0; return r;
}
static void unesc(char *s) { char *o = s; for (; *s; s++) { if (*s == '\\' && s[1] == 'n') { *o++ = 0x0d; s++; } else if (*s == '\\' && s[1] == 'f') { *o++ = 0x0c; s++; } else *o++ = *s; } *o = 0; }
#define UIKEY 0x5bd1e995
int text_init(void)
{
    DWORD n; char *b = (char *)read_file("text.tsv", &n), *p, *e; int c = 0; if (!b) return 0;
    g_a = (Ent *)calloc(TN, sizeof(Ent)); g_b = (Ent *)calloc(TN, sizeof(Ent)); if (!g_a || !g_b) return 0;
    p = b; if ((uint8_t)p[0] == 0xef) p += 3;
    for (; *p; p = e) {
        char *f[4]; int i; uint8_t *t; uint32_t h, x;
        e = strchr(p, '\n'); if (e) *e++ = 0; else e = p + strlen(p);
        { size_t l = strlen(p); if (l && p[l - 1] == '\r') p[l - 1] = 0; }
        if (*p == '#') continue;
        for (i = 0; i < 4; i++) { f[i] = p; if (i < 3) { p = strchr(p, '\t'); if (!p) break; *p++ = 0; } }
        if (i < 4 || !*f[3] || c > TN * 3 / 4) continue;
        { char *t2 = strchr(f[3], '\t'); if (t2) *t2 = 0; }
        if (!(t = encode(f[3]))) continue;
        if (!strncmp(f[0], "@movie/", 7)) { movie_add(f[0] + 7, f[1], t); continue; }
        if (f[2][0] == '#' && strlen(f[2]) == 9) x = strtoul(f[2] + 1, 0, 16); else { unesc(f[2]); x = ht((uint8_t *)f[2]); }   /* #16 進 8 桁 = 英文の照合番号 */
        h = hs(2166136261u, f[0], (int)strlen(f[0])); h = hs(h ^ 9, f[1], (int)strlen(f[1]));
        if (!strcmp(f[0], "@ui")) { put(g_b, x ^ UIKEY, x, t); continue; }
        put(g_a, h, x, t); put(g_b, x, x, t); c++;
    }
    free(b); glog("text %d", c); return c > 0;
}
/* 顔の下に出る名前。ゲームは話者の内部名をそのまま出すことがあるので、英文だけで引く */
uint8_t *text_name(const uint8_t *s) { uint8_t u[40]; int i; uint32_t x; for (i = 0; s[i] && i < 39; i++) u[i] = s[i] >= 'a' && s[i] <= 'z' ? s[i] - 32 : s[i]; u[i] = 0; x = ht(u); return get(g_b, x, x); }
/* 実行ファイルの中に直に書かれている文言（環境設定の一部、スタッフ名簿の役職） */
uint8_t *text_ui(const uint8_t *s) { uint32_t x = ht(s); return get(g_b, x ^ UIKEY, x); }
typedef struct { uint8_t *b; int n, cap; } Buf;
static int add(Buf *o, const void *p, int n) { if (o->n + n > o->cap) { int c = (o->n + n) * 2 + 4096; uint8_t *q = (uint8_t *)realloc(o->b, c); if (!q) return 0; o->b = q; o->cap = c; } memcpy(o->b + o->n, p, n); o->n += n; return 1; }
uint8_t *text_eng(const char *path, const uint8_t *raw, int n, int *out)
{
    uint8_t *d = (uint8_t *)malloc(n + 1), k = 0x52; const uint8_t *p, *e; Buf o = { 0 }; int i, j, hit = 0; uint32_t *h, fh; const char *base = path, *q;
    if (!d) return 0;
    for (i = 0; i < n; i++, k += 0x54) d[i] = raw[i] ^ k; d[n] = 0; e = d + n; h = (uint32_t *)d; p = d + 32;
    for (q = path; *q; q++) if (!_strnicmp(q, "silver", 6) && (q[6] == '\\' || q[6] == '/') && !_strnicmp(q + 7, "levels", 6)) base = q;
    fh = hs(2166136261u, base, (int)strlen(base));
#define STR() do { while (p < e && *p) p++; if (p >= e) goto bad; p++; } while (0)
    if (n < 32 || h[1] > 5000 || h[2] > 5000 || h[3] > 5000) goto bad;
    for (i = 0; i < (int)h[1]; i++) { uint32_t c; if (p + 24 > e) goto bad; memcpy(&c, p, 4); if (c > 5000) goto bad; p += 24; for (j = 0; j < (int)c + 2; j++) STR(); }
    for (i = 0; i < (int)h[2]; i++) { uint32_t c; if (p + 20 > e) goto bad; memcpy(&c, p, 4); if (c > 5000) goto bad; p += 20; for (j = 0; j < (int)c + 1; j++) STR(); }
    if (!add(&o, d, (int)(p - d))) goto bad;
    for (i = 0; i < (int)h[3]; i++) {
        const uint8_t *a = p, *t; uint8_t *r; uint32_t x, l;
        for (j = 0; j < 4; j++) STR();
        t = p; STR(); if (!add(&o, a, (int)(t - a))) goto bad;
        x = ht(t); l = hs(fh ^ 9, (const char *)a, (int)strlen((const char *)a)); r = get(g_a, l, x); if (!r) r = get(g_b, x, x);
        if (r) hit++; else if (*t) glog("untranslated %s %s", base, a);
        if (!add(&o, r ? r : t, (int)strlen((const char *)(r ? r : t)) + 1)) goto bad;
    }
    if (!add(&o, p, (int)(e - p))) goto bad;
    for (i = 0, k = 0x52; i < o.n; i++, k += 0x54) o.b[i] ^= k;
    glog("eng %s %d/%d", base, hit, h[3]); free(d); *out = o.n; return o.b;
bad:
    glog("eng bad %s", path); free(d); free(o.b); return 0;
}
