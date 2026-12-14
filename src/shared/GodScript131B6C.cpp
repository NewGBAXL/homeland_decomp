// God-system script helpers (server unk_0C5CEC; alone unk_131B6C keeps
// the same functions as empty stubs): acting flags in the acting list,
// 0x146 god flag bits (set/cleared through the acting list's transport,
// which starts or stops the god's event), and two option bits. Callees
// keep their address names. Names are placeholders.
// NONMATCHING (server): SetGodOption
// (77%): the original rebuilds the flag byte's address for the store
// instead of reusing it.
#include "types.h"
#include "game/common.h"
#ifdef MODULE_SERVER
#include "game/GodState.h"
#endif

#define HANG() while (true) {}

#ifdef MODULE_SERVER
// The god event an id starts (vtable at +4; slot 0x8 is its deleting
// destructor).
extern "C" {
void fn_80006A80(void);
void fn_80029A78(int screen, int a, int b, int c, int d, int e);
}
extern u8 sMarked[]; // the god flag bits (SZoneManager.cpp)
extern s32 lbl_804D6DB0;
extern u8 lbl_8017CCD0[];
extern u8 lbl_804D6DFA;

#define GOD_FLAG_MAX 0x146
#endif

u8 IsActing(int id) {
#ifdef MODULE_SERVER
    return gActingList.HasFlag(id);
#else
    return 0;
#endif
}

void SetActing(int id) {
#ifdef MODULE_SERVER
    gActingList.ClearFlag(id);
#endif
}

void ClearGodFlag(int id) {
#ifdef MODULE_SERVER
    s16 i = id;
    if ((u32)i >= GOD_FLAG_MAX) {
        HANG();
    }
    sMarked[(u32)i >> 3] &= ~(1 << (i & 7));
    if (((GodState*)gActingList.mState)->GetId() == 1) {
        GodAreaTile* tile = FindMapTile(id);
        if (tile != 0) {
            RemoveLines(tile);
            delete tile;
        }
    }
#endif
}

void SetGodFlag(int id) {
#ifdef MODULE_SERVER
    s16 i = id;
    if ((u32)i >= GOD_FLAG_MAX) {
        HANG();
    }
    sMarked[(u32)i >> 3] |= 1 << (i & 7);
    GodAreaTile* tile;
    if (((GodState*)gActingList.mState)->GetId() == 1 && (tile = ShowMapTile(id)) != 0) {
        AddLines(tile);
    }
#endif
}

int ActingQuery(int a) {
#ifdef MODULE_SERVER
    return gActingList.AddPoints(a);
#else
    return 0;
#endif
}

int GodValue() {
#ifdef MODULE_SERVER
    fn_80006A80();
    return lbl_804D6DB0;
#else
    return 0;
#endif
}

const char* GodText() {
#ifdef MODULE_SERVER
    return (const char*)lbl_8017CCD0;
#else
    return 0;
#endif
}

void GodScreen(int screen) {
#ifdef MODULE_SERVER
    fn_80029A78(screen, 0x64, 0x40, 0, 0, 0);
#endif
}

void GodScreenWith(int screen, int a) {
#ifdef MODULE_SERVER
    fn_80029A78(screen, 0x64, 0x40, a, 0, 1);
#endif
}

#pragma push
#pragma optimization_level 1
void SetGodOption(u8 which, int on) {
#ifdef MODULE_SERVER
    if (which >= 2) {
        HANG();
    }
    u8 old = lbl_804D6DFA;
    int bit = 1 << which;
    u8 v = old & ~bit;
    if (on != 0) {
        v = old | bit;
    }
    lbl_804D6DFA = v;
#endif
}
#pragma pop
