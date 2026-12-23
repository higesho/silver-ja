/* Silver（Steam 版）日本語化 DLL（winmm.dll の代理）
 *  ゲームのファイルは書き換えない。winmm.dll と SILVER_JP を消せば英語に戻る。
 *  書き換える場所は固定の番地で持たず、起動した後のメモリを署名で探して決める（sigs.h）。
 */
#define SIGS_TABLE
#include "silverjp.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "minhook/include/MinHook.h"

void proxy_init(void);
char g_dir[MAX_PATH];
uint32_t g_addr[S_COUNT];
static uint32_t g_text_lo, g_text_hi;
static int g_ok;

static void wr_mem(uint32_t a, const void *p, int n)
{
    DWORD old;
    VirtualProtect((void *)a, n, PAGE_EXECUTE_READWRITE, &old);
    memcpy((void *)a, p, n);
    VirtualProtect((void *)a, n, old, &old);
}

/* exe の IAT を書き換える */
int iat_hook(HMODULE mod, const char *dll, const char *fn, void *nf, void **old)
{
    uint8_t *b = (uint8_t *)mod;
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(b + ((IMAGE_DOS_HEADER *)b)->e_lfanew);
    IMAGE_DATA_DIRECTORY dd = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    IMAGE_IMPORT_DESCRIPTOR *d = (IMAGE_IMPORT_DESCRIPTOR *)(b + dd.VirtualAddress);
    if (!dd.VirtualAddress) return 0;
    for (; d->Name; d++) {
        IMAGE_THUNK_DATA *ot, *t;
        if (_stricmp((char *)(b + d->Name), dll) || !d->OriginalFirstThunk) continue;
        ot = (IMAGE_THUNK_DATA *)(b + d->OriginalFirstThunk);
        t = (IMAGE_THUNK_DATA *)(b + d->FirstThunk);
        for (; ot->u1.AddressOfData; ot++, t++) {
            if (IMAGE_SNAP_BY_ORDINAL(ot->u1.Ordinal)) continue;
            if (strcmp((char *)((IMAGE_IMPORT_BY_NAME *)(b + ot->u1.AddressOfData))->Name, fn)) continue;
            if (old) *old = (void *)t->u1.Function;
            { uint32_t v = (uint32_t)nf; wr_mem((uint32_t)&t->u1.Function, &v, 4); }
            return 1;
        }
    }
    return 0;
}

/* ---- 検索式の位置決め: 一致がちょうど 1 か所のときだけ採る ---- */
static uint32_t sig_find(const Sig *g)
{
    uint8_t b[200], m[200]; int n = 0, hits = 0, i; const char *p = g->pat; uint32_t a, hit = 0;
    while (*p && n < 200) {
        if (*p == ' ') { p++; continue; }
        if (p[0] == '?') { b[n] = 0; m[n++] = 0; p += 2; continue; }
        { char h[3]; h[0] = p[0]; h[1] = p[1]; h[2] = 0; b[n] = (uint8_t)strtoul(h, 0, 16); m[n++] = 1; p += 2; }
    }
    for (a = g_text_lo; a + n <= g_text_hi; a++) {
        const uint8_t *c = (const uint8_t *)a;
        if (c[0] != b[0]) continue;
        for (i = 0; i < n; i++) if (m[i] && c[i] != b[i]) break;
        if (i < n) continue;
        if (++hits > 1) break;
        hit = a;
    }
    if (hits != 1) { glog("sig %s: %d hits", g->name, hits); return 0; }
    return g->kind ? *(uint32_t *)(hit + g->off) : hit + g->off;
}

static int resolve(void)
{
    HMODULE exe = GetModuleHandleA(0);
    IMAGE_NT_HEADERS *h = (IMAGE_NT_HEADERS *)((char *)exe + ((IMAGE_DOS_HEADER *)exe)->e_lfanew);
    IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(h);
    uint32_t lo = (uint32_t)exe, hi = lo + h->OptionalHeader.SizeOfImage; int i, ok = 1;
    for (i = 0; i < h->FileHeader.NumberOfSections; i++)
        if (!strncmp((char *)sec[i].Name, ".text", 8)) { g_text_lo = lo + sec[i].VirtualAddress; g_text_hi = g_text_lo + sec[i].Misc.VirtualSize; }
    if (!g_text_lo) return 0;
    for (i = 0; i < S_COUNT; i++) {
        g_addr[i] = sig_find(&g_sigs[i]);
        if (g_addr[i] < lo || g_addr[i] >= hi) ok = 0;
        glog("sig %-9s %08x", g_sigs[i].name, g_addr[i]);
    }
    return ok;
}

uint8_t *read_file(const char *name, DWORD *n)
{
    char p[MAX_PATH]; HANDLE h; uint8_t *b; DWORD k = 0;
    _snprintf(p, sizeof p, "%s%s", g_dir, name); p[MAX_PATH - 1] = 0;
    h = CreateFileA(p, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
    if (h == INVALID_HANDLE_VALUE) return 0;
    *n = GetFileSize(h, 0); b = (uint8_t *)malloc(*n + 4);
    if (b && (!ReadFile(h, b, *n, &k, 0) || k != *n)) { free(b); b = 0; }
    CloseHandle(h);
    if (b) memset(b + *n, 0, 4);
    return b;
}

/* ---- 文字列の幅と描画 ---- */
#define CURFONT (*(Spr **)g_addr[S_V_CUR])
static int(__cdecl *o_width)(const uint8_t *);
static void(__cdecl *o_str)(const uint8_t *, int, int, int);
static int(__cdecl *o_layout)(int *);
#define DRAW1 ((void(__cdecl *)(Spr *, int, int, int))g_addr[S_DRAW1])

static int has_jp(const uint8_t *s) { for (; *s; s++) if (s[0] == 1 || JPL(s)) return 1; return 0; }

/* 「英字＋0x01」はメニューの選択キー用の印。画面には出さない */
static int walk(const uint8_t *s, int draw, int x, int y, int layer)
{
    Spr *f = CURFONT; int x0 = x;
    while (*s) {
        Spr *g; int w;
        if (s[1] == 1) { s += 2; continue; }
        if (JPL(s)) { g = font_glyph(f, JPI(s)); w = font_adv(f, JPI(s)); s += 2; }
        else if (*s == ' ') { x += f[' '].w; s++; continue; }
        else { g = &f[*s++]; w = g->w + 1; }
        if (draw) DRAW1(g, x, y, layer);
        x += w;
    }
    return x - x0;
}
static int __cdecl h_width(const uint8_t *s)
{
    uint8_t *t; if (!s || !CURFONT) return o_width(s);
    if (!has_jp(s)) { if (!(t = text_ui(s))) return o_width(s); s = t; }
    return walk(s, 0, 0, 0, 0);
}
static void __cdecl h_str(const uint8_t *s, int x, int y, int layer)
{
    uint8_t *t;
    if (!s || !CURFONT) { o_str(s, x, y, layer); return; }
    if (!has_jp(s)) { if (!(t = text_ui(s))) { o_str(s, x, y, layer); return; } s = t; }
    walk(s, 1, x, y, layer);
}

/* 小さい字（顔の下の名前、状態の表示）。小さい字の幅は 1 バイト 6 点で、全角 1 字がちょうど 2 バイト分 */
static void(__cdecl *o_name)(int, int, uint8_t *);
static void(__cdecl *o_small)(uint8_t *, int, int);
#define BLIT ((void(__cdecl *)(Spr *, int, int))g_addr[S_BLIT])
static void __cdecl h_name(int x, int y, uint8_t *s);
static void __cdecl h_small(uint8_t *s, int x, int y)
{
    Spr *f = *(Spr **)g_addr[S_V_SMALL];
   
    /* 状態画面の能力の表は行の間が 11 点しかなく、日本語の字の下が欠けるので 13 点に広げる */
    if ((x == 94 || x == 262 || x == 340 || x == 508) && y >= 8 && y <= 52 && (y - 8) % 11 == 0) y = 7 + (y - 8) / 11 * 12;
    if (!s || !f || !has_jp(s)) { o_small(s, x, y); return; }
    while (*s) {
        if (s[1] == 1) { s += 2; continue; }
        if (JPL(s)) { Spr *g = font_small(JPI(s)); if (g) BLIT(g, x, y + f['A'].yo + f['A'].h / 2 - 6); x += 12; s += 2; }
        else { uint8_t c[2]; c[0] = *s++; c[1] = 0; o_small(c, x, y); x += 6; }
    }
}

/* 顔の下の名前。x は顔の中心。長い名前は枠からはみ出さず、右下の続き印にも重ならないよう内側へ寄せる */
static void __cdecl h_name(int x, int y, uint8_t *s)
{
    uint8_t *t = s && !has_jp(s) ? text_name(s) : s, *p; int w = 0, l;
    if (!t || !has_jp(t)) { o_name(x, y, s); return; }
    for (p = t; *p; p += JPL(p) ? 2 : 1) w += JPL(p) ? 12 : 6;
    l = x - w / 2; if (x > 320) { if (l + w > x + 18) l = x + 18 - w; } else if (l < x - 29) l = x - 29;
    h_small(t, l, y);
}

/* ---- 会話の文字組み ---- */
static int in_set(wchar_t c, const wchar_t *t) { return c && wcschr(t, c) != 0; }
#define NOHEAD L"、。，．・：；？！゛゜ヽヾゝゞ々ー’”）〕］｝〉》」』】ぁぃぅぇぉっゃゅょゎァィゥェォッャュョヮヵヶ…‥―～%,.!?:;)'\""
#define NOTAIL L"‘“（〔［｛〈《「『【("
static wchar_t uni_at(const uint8_t *s) { return JPL(s) ? font_uni(JPI(s)) : *s; }
int can_break(const uint8_t *a, const uint8_t *b)   /* 文字 a と、その次の文字 b の間で折れるか */
{
    wchar_t x = uni_at(a), y = uni_at(b);
    if (*a == ' ') return 1;
    if (*b == ' ' || *b < ' ') return 1;
    if (!JPL(a) && !JPL(b)) return 0;
    if (in_set(y, NOHEAD) || in_set(x, NOTAIL)) return 0;
    if (((x >= 0x30a1 && x <= 0x30fa) || x == L'ー') && ((y >= 0x30a1 && y <= 0x30fa) || y == L'ー')) return 0;   /* カタカナ語の途中では折らない */
    if ((x == L'…' && y == L'…') || (x == L'―' && y == L'―')) return 0;
    return 1;
}
#define LISTMAX 500
static int __cdecl h_layout(int *c)
{
    Spr *f = (Spr *)c[0x50 / 4]; const uint8_t *p = (const uint8_t *)c[0x5c / 4];
    int *o = (int *)g_addr[S_V_LIST], n = 0, W = c[0x38 / 4], H = c[0x3c / 4], lh = c[0x70 / 4], gap = c[0x74 / 4], align = c[0x78 / 4], used = 0, sp;
    if (!f || !p || !has_jp(p)) return o_layout(c);
    sp = f[0].w + gap; c[0x6c / 4] = 0;
   
    for (;;) {
        const uint8_t *q = p, *brk = 0; int x = 0, bx = 0, head = n++, end;
        while (*q == ' ') q++;
        p = q;
        while (*q && *q != 0x0d && *q != 0x0c) {
            const uint8_t *nx = q + (JPL(q) ? 2 : 1); int w = JPL(q) ? font_glyph(f, JPI(q))->w + gap : *q == ' ' ? sp : f[*q].w + gap;
            if (x + w > W && *q != ' ') { if (brk) { q = brk; x = bx; } break; }
            x += w; if (can_break(q, nx)) { brk = nx; bx = x; }
            q = nx;
        }
        if (q == p && *q && *q != 0x0d && *q != 0x0c) q += JPL(q) ? 2 : 1;
        while (p < q && n < LISTMAX) {
            if (JPL(p)) { o[n++] = (int)font_glyph(f, JPI(p)); p += 2; }
            else if (*p == ' ') { o[n++] = 0x3e9; p++; }
            else o[n++] = (int)&f[*p++];
        }
        while (n > head + 1 && o[n - 1] == 0x3e9) { n--; x -= sp; }
        o[head] = align == 1 ? (W - x) / 2 : 0;
        end = n >= LISTMAX;
        while (*p == ' ') p++;
        if (*p == 0x0d) p++;
        while (*p == ' ') p++;
        if (!*p) { o[n++] = -1; break; }
        if (*p == 0x0c || used + lh > H || end) { if (*p == 0x0c) p++; o[n++] = 0x3ea; c[0x6c / 4] = (int)p; break; }
        o[n++] = 0x3e8; used += lh;
    }
    c[0x68 / 4] = (H - (lh >> 1) - used) >> 1; c[0x60 / 4] = (int)o;
    return 1;
}

/* ---- ファイル: .eng（会話・文言）と地図の画像だけ、メモリ上の写しを渡す ---- */
typedef struct RW { int64_t(__cdecl *size)(struct RW *); int64_t(__cdecl *seek)(struct RW *, int64_t, int); size_t(__cdecl *read)(struct RW *, void *, size_t, size_t); size_t(__cdecl *write)(struct RW *, const void *, size_t, size_t); int(__cdecl *close)(struct RW *); } RW;
static RW *(__cdecl *o_rwf)(const char *, const char *);
static RW *(__cdecl *p_mem)(void *, int);
typedef struct Mem { struct Mem *next; char path[260]; uint8_t *b; int n; } Mem;
static Mem *g_mem;
static int tail_is(const char *s, const char *e) { size_t a = strlen(s), b = strlen(e); return a >= b && !_stricmp(s + a - b, e); }
/* 会話の表示の初めの値は「音声だけ」。日本語の文字が出るよう、起動したときに一度だけ「文字と音声」にする */
static void dlg_text(void) { static int done; int *v = (int *)g_addr[S_V_DLG]; if (!g_ok || done) return; done = 1; glog("dlg %d", *v); if (*v == 2) *v = 3; }
static RW *__cdecl h_rwf(const char *path, const char *mode)
{
    RW *r = o_rwf(path, mode), *m; Mem *e; uint8_t *b, *t = 0; int n, k = 0; int map;
    if (!r || !path || !mode || mode[0] != 'r') return r;
    if (tail_is(path, ".ogv")) movie_open(path);
    map = tail_is(path, "jarrah.raw");
    if (!map && !tail_is(path, ".eng")) return r;
    install(); dlg_text(); if (!g_ok || !p_mem || strlen(path) >= 260) return r;
    for (e = g_mem; e; e = e->next) if (!_stricmp(e->path, path)) break;
    if (!e) {
        n = (int)r->size(r); if (n <= 0 || n > 0x1000000 || !(b = (uint8_t *)malloc(n))) return r;
        if ((int)r->read(r, b, 1, n) == n) { if (map) { t = map_patch(b, n); k = n; } else t = text_eng(path, b, n, &k); }
        if (t != b) free(b);
        if (!t || !(e = (Mem *)calloc(1, sizeof *e))) { r->seek(r, 0, 0); return r; }
        strcpy(e->path, path); e->b = t; e->n = k; e->next = g_mem; g_mem = e;
    }
    if (!(m = p_mem(e->b, e->n))) { r->seek(r, 0, 0); return r; }
    r->close(r); glog("file %s %d", path, e->n); return m;
}

/* ---- 組み込み ---- */
static int hk(int s, void *fn, void **old) { return MH_CreateHook((void *)g_addr[s], fn, old) == MH_OK; }
void install(void)
{
    static int done; int ok; if (done) return; done = 1;
    if (!resolve()) { glog("resolve failed"); return; }
    if (!font_init() || !text_init()) { glog("data failed"); return; }
    if (MH_Initialize() != MH_OK) return;
    ok = hk(S_LAYOUT, h_layout, (void **)&o_layout) && hk(S_WIDTH, h_width, (void **)&o_width) && hk(S_STR, h_str, (void **)&o_str)
        && hk(S_NAME, h_name, (void **)&o_name) && hk(S_SMALL, h_small, (void **)&o_small);
    if (ok) ok = MH_EnableHook(MH_ALL_HOOKS) == MH_OK; else MH_Uninitialize();
    g_ok = ok; glog("hooks %d", ok);
}
BOOL WINAPI DllMain(HINSTANCE h, DWORD why, LPVOID r)
{
    if (why == DLL_PROCESS_ATTACH) {
        char *p; HMODULE exe = GetModuleHandleA(0), sdl = GetModuleHandleA("SDL2.dll");
        DisableThreadLibraryCalls(h); proxy_init();
        GetModuleFileNameA(h, g_dir, MAX_PATH - 16); p = strrchr(g_dir, '\\'); if (p) strcpy(p + 1, "SILVER_JP\\");
        if (sdl) *(void **)&p_mem = (void *)GetProcAddress(sdl, "SDL_RWFromMem");
        if (iat_hook(exe, "SDL2.dll", "SDL_RWFromFile", h_rwf, (void **)&o_rwf)) movie_init(exe);
    }
    return TRUE;
}
