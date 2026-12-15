// CNetPlayer: a remote player (client). Placeholder names.
// NONMATCHING: all 28 functions written (.text 95%). Its GetCharge and
// GetWeapon overrides are defined in CMyPlayer.cpp and CAbio_2.cpp, where
// the original has them; ToNetPlayer (fn_3_33654) ends without a blr.
#ifdef MODULE_ALONE
#include "alone/CNetPlayer.h"
#endif
#include "game/StateCCP.h"
#include "game/StateCC.h"
#include "game/common.h"

extern "C" {
char* strcpy(char* dst, const char* src);
int fn_3_85440(int kind); // (placeholder)
void fn_3_332B4(CNetPlayer* p, int item, s16 frames);
void fn_3_333A0(CNetPlayer* p);
void fn_3_333AC(CNetPlayer* p);
void fn_3_3325C(CNetPlayer* p, const char* name);
}
extern CCreature* gLocalPlayer;

CNetPlayer::CNetPlayer(int id, int kind, int b, int c, int d, int e, int f, int level, int exp, int name,
                       u8 showName, u8 named, int equips)
    : CPlayer(id, 0x4013, kind, b, c, d, e, f) {
    m414 = 0;
    for (int i = 0; i < 3; i++) {
        mEquips[i] = 0;
    }
    mLevel = level;
    *((u8*)this + 0x346) = mLevel;
    mExp = exp;
    *(int*)((u8*)this + 0x340) = mExp;
    if (fn_3_85440(kind) == 16) {
        ApplyStats();
    }
    mDelayedMaxHp = GetMaxHp();
    mDelayedMaxPower = GetMaxPower();
    strcpy(mName, (const char*)name);
    mShowLevelUp = 0;
    mNamed = named;
    mShowName = showName;
    if (!mNamed && !mShowName) {
        *(int*)&mLabel = 20;
    }
    mLabel.SetText((const char*)name);
    for (int i = 0; i < 3; i++) {
        mEquips[i] = 0;
        int item = ((const u16*)equips)[i];
        if (item) {
            ((void (*)(CNetPlayer*, u16, s16))fn_3_332B4)(this, item, 0); // (passed as a u16)
        }
    }
    mLevelUpTimer = 0;
}

// Renames the player (only one with a name of its own).
extern "C" void fn_3_3325C(CNetPlayer* p, const char* name) {
    if (!p->mNamed) {
        while (true) {
        }
    }
    strcpy(p->mName, name);
    p->mLabel.SetText(name);
}

// Puts on an item.
extern "C" void fn_3_332B4(CNetPlayer* p, int item, s16 frames) {
    if (!item) {
        while (true) {
        }
    }
    int slot = ItemSubtype(item);
    p->mEquips[slot] = item;
    ((AppearanceCPlayer*)p->mModel)->SetSlotTimer(slot, frames);
}

// Takes off an item.
extern "C" void fn_3_33318(CNetPlayer* p, int item, s16 frames) {
    if (!item) {
        while (true) {
        }
    }
    int slot = ItemSubtype(item);
    p->mEquips[slot] = 0;
    ((AppearanceCPlayer*)p->mModel)->SetSlotTimer(slot, frames);
}

extern "C" {
extern int lbl_804D6DA4;                // online (main.dol)
void fn_2_730B4(CNetPlayer* p, u8 from, u8 to); // shows its level-up (alone)
}

void CNetPlayer::V98(int a, int b) {
    CCreature::V98(a, b);
#ifdef MODULE_ALONE
    if (!lbl_804D6DA4 && mShowLevelUp && ((CControllablePlayer*)gLocalPlayer)->GetInputMode() != 7) {
        if (mLevelUpTimer == 0) {
            mLevelFrom = a;
        }
        mLevelUpTimer = 50;
        mLevelTo = b;
    }
#endif
}

extern "C" void fn_3_333A0(CNetPlayer* p) {
    p->mLevelUpTimer = 0;
}

// Counts the level-up delay down (not while the local player is busy);
// offline, the level-up shows when it runs out.
extern "C" void fn_3_333AC(CNetPlayer* p) {
    if (!p->mShowLevelUp && p->mLevelUpTimer >= 1) {
        fn_3_333A0(p);
    }
    if (p->mLevelUpTimer >= 1 && !gLocalPlayer->unk48) {
        p->mLevelUpTimer--;
#ifdef MODULE_ALONE
        if (p->mLevelUpTimer == 0) {
            u8 from = p->mLevelFrom;
            u8 to = p->mLevelTo;
            if (!lbl_804D6DA4 && p->mHp > 0 && to > from) {
                fn_2_730B4(p, from, to);
            }
        }
#endif
    }
}

void CNetPlayer::VDC() {
    CPlayer::VDC();
    fn_3_333AC(this);
    UpdateModel();
}

extern "C" void fn_3_33458(CNetPlayer* p, const u8* msg) {
    fn_3_3325C(p, (const char*)msg + 2);
}

extern "C" void fn_3_3347C(CNetPlayer* p, const u8* msg) {
    if (((const s8*)msg)[2]) {
        p->unk48 |= 2;
    } else {
        p->unk48 &= ~2;
    }
}

// Shows or hides the name label.
extern "C" void fn_3_334A8(CNetPlayer* p, const u8* msg) {
    p->mShowName = !((const s8*)msg)[2];
    int style;
    if (((const s8*)msg)[2]) {
        style = 20;
    } else {
        typedef s16 (*StyleFn)(void* label);
        style = ((StyleFn)(*(void***)((u8*)p + 0x248))[4])(&p->mLabel);
    }
    *(int*)&p->mLabel = style;
    if (!((const s8*)msg)[2]) {
        ((Balloon*)&p->mLabel)->Clear();
    }
}

extern "C" void fn_3_33530(CNetPlayer* p, const u8* msg) {
    p->mShowLevelUp = msg[2];
}

// The player opened the keyboard.
extern "C" void fn_3_3353C(CNetPlayer* p) {
    Balloon* b = (Balloon*)&p->mLabel;
    b->unk104 = 1;
    b->unk100 = 0;
    b->Set("");
    b->unk100 = 0;
}

extern "C" {
void fn_3_35ACC(CCreature* player, u16 a); // (CPlayer.cpp)
void fn_3_35B14(CCreature* player, const u16* text); // (CPlayer.cpp)
void fn_3_AE54(Balloon* b); // (placeholder)
}

extern "C" void fn_3_3358C(CNetPlayer* p, const u16* msg) {
    fn_3_35ACC(p, msg[1]);
}

extern "C" void fn_3_335B0(CNetPlayer* p, const u8* msg) {
    fn_3_35B14(p, (const u16*)(msg + 4));
}

// The text typed so far.
extern "C" void fn_3_335D4(CNetPlayer* p, const u8* msg) {
    Balloon* b = (Balloon*)&p->mLabel;
    b->Clear();
    b->unk104 = 1;
    b->unk100 = 0;
    fn_3_35B14(p, (const u16*)(msg + 4));
}

extern "C" void fn_3_33630(CNetPlayer* p) {
    fn_3_AE54((Balloon*)&p->mLabel);
}

// The creature as a remote player (hangs on any other kind).
extern "C" CNetPlayer* fn_3_33654(CCreature* c) {
    if (c->mType != 0x4013) {
        while (true) {
        }
    }
    return (CNetPlayer*)c;
}


CNetPlayer::~CNetPlayer() {}

extern const char* gCitizenNames[]; // (CCitizen.cpp)

const char* CNetPlayer::GetName() {
    if (!mName[0]) {
        int kind = unk2;
        if (kind == 0) {
            while (true) {
            }
        }
        if (kind >= 0x26C) {
            while (true) {
            }
        }
        return gCitizenNames[kind];
    }
    return mName;
}

int* CNetPlayer::V40() {
    return &m414;
}

u16* CNetPlayer::V48() {
    return mEquips;
}

// Shown on the map while its label is shown and it is alive.
int CNetPlayer::VD0() {
    u8 shown = 0;
    if (mShowName && mHp > 0 && !CanGuard()) {
        shown = 1;
    }
    return shown;
}
