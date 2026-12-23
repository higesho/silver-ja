/* tools/mksig.py が作る。手で直さない */
#pragma once
typedef struct { const char *name, *pat; int off, kind; } Sig;
enum { S_STR, S_WIDTH, S_LAYOUT, S_DRAW1, S_V_CUR, S_V_LIST, S_NAME, S_SMALL, S_BLIT, S_V_SMALL, S_V_DLG, S_COUNT };
#ifdef SIGS_TABLE
static const Sig g_sigs[S_COUNT] = {
    { "STR", "55 8b ec 81 ec c0 00 00 00 a1 ?? ?? ?? ?? 33 c5 89 45 fc 8b 0d ?? ?? ?? ??", 0, 0 },
    { "WIDTH", "55 8b ec 56 8b 75 08 33 c0 57 8b 3d ?? ?? ?? ?? 8a 16 84 d2", 0, 0 },
    { "LAYOUT", "55 8b ec 83 ec 20 53 8b 5d 08 56 57 bf 01 00 00 00 c7 45 f4 00 00 00 00", 0, 0 },
    { "DRAW1", "55 8b ec 81 ec b8 00 00 00 a1 ?? ?? ?? ?? 33 c5 89 45 fc 8b 45 08", 0, 0 },
    { "V_CUR", "8b 3d ?? ?? ?? ?? 8a 16 84 d2 74 19 0f b6 ca 8d 76 01 8d 0c 89", 2, 1 },
    { "V_LIST", "c7 45 fc ?? ?? ?? ?? 89 35 ?? ?? ?? ?? 89 4d e8 89 7d e4 0f b6 11", 3, 1 },
    { "NAME", "55 8b ec 8b 55 10 80 3a 00 74 71 57 8b 7d 0c 53 56 8a 02 33 c9", 0, 0 },
    { "SMALL", "55 8b ec 8b 45 08 83 ec 1c 53 8b 1d ?? ?? ?? ?? 56 8b 75 0c", 0, 0 },
    { "BLIT", "55 8b ec 83 ec 0c 8b 55 08 8b 4d 0c 53 8b 5d 10 03 4a 0c 8b 42 04", 0, 0 },
    { "V_SMALL", "8d 0c 80 a1 ?? ?? ?? ?? 8b 54 88 0c 8d 04 88 8b 48 10 03 d6", 4, 1 },
    { "V_DLG", "a1 ?? ?? ?? ?? 39 05 ?? ?? ?? ?? 74 75 a3 ?? ?? ?? ?? a1 ?? ?? ?? ?? 85 c0 74 3c c7 40 10 00 00 00 00", 1, 1 },
};
#endif
