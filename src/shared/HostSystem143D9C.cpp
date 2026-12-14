// System script helpers of the host (alone unk_143D9C, server unk_0D94A4):
// the account players as a script array, the mode slot and its menus, the
// memory card slots, option flags, the reboot, player lookup and three
// name tables. The server keeps the alone-only ones as stubs. Callees
// without stable names keep their address names. Names are placeholders.
#include "types.h"
#include "game/common.h"
#include "game/ScriptBuiltinCallees.h"

#define HANG() while (true) {}

#ifdef MODULE_SERVER
#define PLAYER_MAX 0x23
#define ALONE_ONLY(x)
#define ALONE_OR_HANG(x) HANG();
#else
#define PLAYER_MAX 0x12
#define ALONE_ONLY(x) x
#define ALONE_OR_HANG(x) x
#endif
// ALONE_ONLY: the server's copy is empty; ALONE_OR_HANG: it hangs.

// A script value: an integer tagged as (n << 2) | 1.
struct ScriptValue {
    ScriptValue() {}

    int mRaw;

    static ScriptValue Make(int raw);
};
struct ScriptObject;
ScriptObject* CheckScriptZero(ScriptValue* v);
void SetScriptSlot(ScriptObject* obj, int index, ScriptValue value);
void SetScriptElement(ScriptObject* obj, int index, ScriptValue value);
int ScriptRawOf(void* p);

struct PoolView {
    u8 unk0[4];
    u8* mCells;
    u8 unk8[4];
    int mCellSize;
};

// All net objects.
struct CellIter {
    CellIter(void* array, int start, int count);
    void Next();
    void* Get() { return mArray->mCells + mIndex * mArray->mCellSize; }

    PoolView* mArray;
    int unk4;
    int mEnd;
    int mIndex;
};

class SCreature;
SCreature* FirstAccountPlayer();
SCreature* FindPlayer(u16 id);
void HostA0390(int a);
void HostA03A4(int a);
void Reboot();

extern "C" {
char* strcpy(char* dst, const char* src);
u8 fn_80006D30(int slot);
void fn_80006DD0(void);
void fn_80006D68(int a);
int fn_80006E70(void);
void fn_80005FE0(void);
void fn_80006A80(void);
#ifdef MODULE_SERVER
void fn_80006E40(int a);
int fn_4_145F4(void);
#else
void* fn_2_91120(void* mode); // the mode's menu
void fn_2_90D90(void* menu, int id, int a);
void fn_2_91068(void* menu);
void fn_2_910B4(void* menu);
int fn_2_C9954(void);
#endif
}
#ifndef MODULE_SERVER
void HostA04BC(); // Host0A00F8.cpp
void HostA053C(); // Host0A00F8.cpp
#endif

extern u8 gNetObjects[];
extern void* gCurrentMode;
extern s32 lbl_804D6DA4; // nonzero: two players
extern s32 lbl_804D6DD8; // the mode slot (0-14, or 0xFF)
extern s8 lbl_804D6DA8;
extern s8 lbl_804D6DA9;
extern u8 lbl_804D6DCC;
extern u8 lbl_804D6DF8;
extern u8 lbl_804D6DF9;
extern s8 lbl_8017C660;
extern u8 lbl_8017C690[];
extern u8 lbl_8017C848[];

// Name tables in the module's .rodata (other units).
struct NameEntry12 {
    const char* mName;
    u8 unk4[8];
};
struct NameEntry16 {
    const char* mName;
    u8 unk4[0xC];
};
#ifdef MODULE_SERVER
extern NameEntry12 lbl_4_rodata_4204[];
extern NameEntry16 lbl_4_rodata_3AE0[];
extern const char* const lbl_4_rodata_29FE8[];
extern s32 lbl_4_bss_53FAC;
#define NAMES12 lbl_4_rodata_4204
#define NAMES16 lbl_4_rodata_3AE0
#define GOD_NAMES lbl_4_rodata_29FE8
#else
extern NameEntry12 lbl_2_rodata_420C[];
extern NameEntry16 lbl_2_rodata_3AE8[];
extern const char* const lbl_2_rodata_5F140[];
#define NAMES12 lbl_2_rodata_420C
#define NAMES16 lbl_2_rodata_3AE8
#define GOD_NAMES lbl_2_rodata_5F140
#endif

static char sName12[0x10];
static char sName16[0x1C];
static char sGodName[0x18];

void* PlayerScript2() {
    ALONE_OR_HANG(return (u8*)FirstAccountPlayer() + 0x60;)
}

static inline void SetSlot(ScriptObject* obj, int i, int raw) {
    SetScriptSlot(obj, i, ScriptValue::Make(raw));
}
static inline void SetElement(ScriptObject* obj, int i, int raw) {
    SetScriptElement(obj, i, ScriptValue::Make(raw));
}

// Fills a script array with every account player's script instance.
void AccountPlayers(ScriptValue* out) {
    ScriptObject* obj = CheckScriptZero(out);
    int n = 0;
    CellIter it = CellIter(gNetObjects, 0, PLAYER_MAX);
    for (; it.mIndex < it.mEnd; it.Next()) {
        u8* c = (u8*)it.Get();
        if (*(u16*)(c + 4) == 0x8011) {
            SetScriptElement(obj, n, ScriptValue::Make(ScriptRawOf(c + 0x60)));
            n++;
        }
    }
    SetSlot(obj, 0, (n << 2) | 1);
}

int ModeSlot() {
    ALONE_OR_HANG(return lbl_804D6DD8;)
}

void SetModeSlot(int slot) {
#ifdef MODULE_SERVER
    HANG();
#else
    if (slot >= 0xF && slot != 0xFF) {
        HANG();
    }
    lbl_804D6DD8 = slot;
#endif
}

static inline void CheckSlot(u8 slot) {
    if (slot >= 0xF) {
        HANG();
    }
}
// Card slots 1-14, and 0x1F3 for the last one.
int CardSlotUsed(int id) {
    int slot;
    if (id == 0x1F3) {
        slot = 0xE;
    } else {
        if (id < 1 || id > 0xE) {
            HANG();
        }
        slot = id - 1;
    }
    CheckSlot(slot);
    int back = 0x1F3;
    if (slot != 0xE) {
        back = slot + 1;
    }
    if (id != back) {
        HANG();
    }
    return fn_80006D30(slot) ? 1 : 0;
}

void Stub143F7C() {
    ALONE_OR_HANG(;)
}

void Stub143F80() {
    ALONE_OR_HANG(;)
}

void CardSetup(int a) {
    ALONE_ONLY(fn_80006DD0(); fn_80006D68(a);)
}

void CardReset() {
    ALONE_ONLY(fn_80006DD0();)
}

void PlayLobbyMusic(); // Host115628.cpp (alone)
void PlayTitleMusic();

void Call115AD4() {
    ALONE_ONLY(PlayLobbyMusic();)
}

void Call115AF8() {
    ALONE_ONLY(PlayTitleMusic();)
}

u8 FlagDA9() {
    return lbl_804D6DA9 != 0;
}

u8 FlagC660() {
    return lbl_8017C660 != 0;
}

u8 FlagC711() {
    return (s8)lbl_8017C690[0x81] != 0;
}

static inline u8 IsRoomSlot(int slot) {
    u8 ok = 0;
    if (slot >= 0 && slot <= 0xD) {
        ok = 1;
    }
    return ok;
}
static inline void CheckRoomSlot() {
    int slot = lbl_804D6DD8;
    CheckSlot(slot);
    if (!IsRoomSlot(slot)) {
        HANG();
    }
}

#ifndef MODULE_SERVER
#define OPEN_MENU(id) fn_2_90D90(fn_2_91120(gCurrentMode), id, 0)
#endif

void OpenMenuC() {
    ALONE_OR_HANG(CheckRoomSlot(); OPEN_MENU(0xC);)
}

void OpenMenuD() {
    ALONE_OR_HANG(OPEN_MENU(0xD);)
}

void CallA04BC() {
    ALONE_OR_HANG(HostA04BC();)
}

void OpenMenu9() {
    ALONE_OR_HANG(OPEN_MENU(9);)
}

void OpenMenuA() {
    ALONE_OR_HANG(OPEN_MENU(0xA);)
}

u8 FlagDA8() {
    return lbl_804D6DA8 != 0;
}

void OpenMenuE() {
    ALONE_OR_HANG(CheckRoomSlot(); OPEN_MENU(0xE);)
}

void OpenMenuF() {
    ALONE_OR_HANG(OPEN_MENU(0xF);)
}

void CallA053C() {
    ALONE_OR_HANG(HostA053C();)
}

void OpenMenu11() {
    ALONE_OR_HANG(OPEN_MENU(0x11);)
}

void OpenMenu12() {
    ALONE_OR_HANG(OPEN_MENU(0x12);)
}

void OpenMenu13() {
    ALONE_OR_HANG(OPEN_MENU(0x13);)
}

void OpenMenuB() {
#ifndef MODULE_SERVER
    if (lbl_804D6DA4 == 0) {
        HANG();
    }
    OPEN_MENU(0xB);
#endif
}

void Menu91068() {
    ALONE_OR_HANG(fn_2_91068(fn_2_91120(gCurrentMode));)
}

void Menu910B4() {
    ALONE_OR_HANG(fn_2_910B4(fn_2_91120(gCurrentMode));)
}

u8 CanUseMenu() {
#ifdef MODULE_SERVER
    return lbl_4_bss_53FAC == 0;
#else
    return 1;
#endif
}

void SetOption(int on) {
    if (on != 0) {
        HostA0390(1);
    } else {
        HostA03A4(1);
    }
}

void SetOption2() {
    HostA0390(2);
}

void SetValueDF8(int value) {
    if (value < 0 || value > 0xFF) {
        HANG();
    }
    lbl_804D6DF8 = value;
}

u8 ValueDF8() {
    return lbl_804D6DF8;
}

u8 ValueDF9() {
    return lbl_804D6DF9;
}

void SetValueDF9(int value) {
    if (value >= 3) {
        HANG();
    }
    lbl_804D6DF9 = value;
}

u8 ValueDF8Full() {
    return lbl_804D6DF8 >= 100;
}

void Stub1444D0() {}

void CallA03B8(int a) {
    if (lbl_804D6DA4 != 1) {
        HANG();
    }
    SBC_A03B8(a);
}

u8 Query6E70() {
    return fn_80006E70();
}

u8 ByteC848() {
    return lbl_8017C848[0x424];
}

int Is14453C() {
#ifdef MODULE_SERVER
    return 1;
#else
    return 0;
#endif
}

u8 ByteDCC() {
    return lbl_804D6DCC;
}

void Call5FE0() {
    fn_80005FE0();
}

void Call6A80() {
    ALONE_OR_HANG(fn_80006A80();)
}

void DoReboot() {
    ALONE_OR_HANG(Reboot();)
}

void CallC9954() {
    SBC_C9954();
}

void Call6E40(int a) {
#ifdef MODULE_SERVER
    if (a < 0x18) {
        fn_80006E40(a);
    }
#endif
}

void* FindPlayerScript(int id) {
    SCreature* c = FindPlayer(id);
    if (c == 0) {
        return 0;
    }
    return (u8*)c + 0x60;
}

char* Name12(int i) {
    if ((u8)i >= 0xF) {
        HANG();
    }
    strcpy(sName12, NAMES12[i].mName);
    return sName12;
}

char* Name16(u32 i) {
    if (i >= 0x3C) {
        HANG();
    }
    strcpy(sName16, NAMES16[i].mName);
    return sName16;
}

char* GodName(int i) {
    strcpy(sGodName, GOD_NAMES[i]);
    return sGodName;
}
