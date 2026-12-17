// SAbioBoxStable (server and alone): one of 250 boxes whose state (0: shut,
// 1: opened, 2: broken) is kept in a table that is saved with the game.
// Asking it starts its onAsk; taking an item, a spawn, score or a
// phenomenon from it opens it for good. Placeholder names.
#include "types.h"
#include "game/SCreature.h"
#include "game/StateS.h"
#include "game/main/mpsStream.h"

#ifdef MODULE_ALONE
#define fn_4_17A7C fn_2_A7494
#define fn_4_17C9C fn_2_A76B4
#define fn_4_17CC8 fn_2_A76E0
#endif

extern "C" void fn_800187B8(mpsStream* s, void* data, u32 size); // reads a block (main.dol)

struct ScriptValue {
    ScriptValue() {}
    int mRaw;
    static ScriptValue Make(int raw);
};
int ScriptRawOf(void* p);

u8 gBoxStates[250]; // (CreatureFactory.inc reads it)

SAbioBoxStable::SAbioBoxStable(int a, u8 box, s8 kind, u16 count) : SAbioBox(a) {
    if (box >= 250) {
        HANG();
    }
    Setup(kind, count);
    mBox = box;
    switch (gBoxStates[box]) {
    case 0:
        mState = 1;
        m44 = 0xFF;
        break;
    case 1:
        break;
    case 2:
        HANG();
    default:
        HANG();
    }
}

// A new game: every box shut.
extern "C" void fn_4_17A7C() {
    for (int i = 0; i < 250; i++) {
        gBoxStates[i] = 0;
    }
}

// Broken.
void SAbioBoxStable::V98() {
    if ((mActionStates.Cur() ? mActionStates.Cur()->GetId() : 0) != 2) {
        V144(0, 1);
    }
    mState = 0;
    if (mBox >= 250) {
        HANG();
    }
    gBoxStates[mBox] = 2;
    EndHpZero();
    V148();
}

void SAbioBoxStable::OnOpen(SCreature* by) {
    ScriptValue arg = ScriptValue::Make(ScriptRawOf((u8*)by + 0x60));
    StartEventScript(by, "onAsk", 1, &arg);
}

void SAbioBoxStable::OnItem(SCreature* by, int item, int result) {
    switch (result) {
    case 0:
    case 2:
        Close();
        break;
    }
}

void SAbioBoxStable::OnSpawn(SCreature* by, SCreature* spawned) {
    Close();
}

void SAbioBoxStable::OnScore(SCreature* by, u16 score) {
    Close();
}

void SAbioBoxStable::OnPhenomenon(SCreature* by, int code, u8 done) {
    if (done) {
        Close();
    }
}

// Opened for good.
void SAbioBoxStable::Close() {
    if (mBox >= 250) {
        HANG();
    }
    gBoxStates[mBox] = 1;
    mState = 0;
    m44 = 2;
}

// The table, loaded and saved with the game.
extern "C" void fn_4_17C9C(mpsStream* s) {
    fn_800187B8(s, gBoxStates, 250);
}

extern "C" void fn_4_17CC8(mpsStream* s) {
    s->WriteData(gBoxStates, 250);
}

// The box behind a world object.
void* WorldState13C(void* obj) {
    SAbioBox* box = (SAbioBox*)obj;
    if (box->mType != 0x8081) {
        HANG();
    }
    if (!(u8)box->V168()) {
        HANG();
    }
    return obj;
}
