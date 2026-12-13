// SThoughtBeing (server and alone; type 0x8100): a creature that only runs
// its states and script: it is announced like any creature (message
// 0x181), and a player touching it (message 0x162) starts its onTouch.
// Placeholder names.
// NONMATCHING: draft.
#include "types.h"
#include "game/SCreature.h"
#include "game/StateS.h"
#include "game/HostMsg.h"

#ifdef MODULE_ALONE
#define fn_4_3B1D0 fn_2_C8DB4
#define fn_4_3B22C fn_2_C8E10
#endif

extern "C" void* memcpy(void* dst, const void* src, u32 n);

struct ScriptValue {
    ScriptValue() {}
    int mRaw;
    static ScriptValue Make(int raw);
};
int ScriptRawOf(void* p);

// The facing, copied as a word.
struct Facing {
    f32 v;
};

SThoughtBeing::SThoughtBeing(int a) : SCreature(0x8100, a) {
    mActionStates.Change(0);
}

SThoughtBeing::~SThoughtBeing() {
    mActionStates.Change(0);
}

// Tells the clients about it.
void SThoughtBeing::V90(int noWarp) {
    u32 look = 0;
    memcpy(&look, &unk21, 3);
    f32 a = m58;
    u8 m44 = this->m44;
    f32 b = m5C;
    Facing facing = *(const Facing*)&mFacing;
    const u8 c = m162;
    s8 d = m161;
    u16 kind = unk2;
    f32 x = mPos.x;
    f32 y = mPos.y;
    u16 id = mId;
    if (BeginHostMsg(0x181)) {
        HostWriteU16(id);
        HostWriteFloat(x);
        HostWriteFloat(y);
        HostWriteFloat(facing.v);
        HostWriteU16(kind);
        HostWriteU32(look);
        HostWriteU8(m44);
        HostWriteS8(d);
        HostWriteS8(c);
        HostWriteFloat(a);
        HostWriteFloat(b);
        HostWriteU8(noWarp);
        EndHostMsg();
    }
}

// A frame.
void SThoughtBeing::V94() {
    if (mActionStates.mCurrent) {
        mActionStates.mCurrent->Update(mActionStates.mOwner);
    }
    mEventLink.Update();
    TickTimers();
}

// Back to standing.
void SThoughtBeing::Escape() {
    SetAction(new (this) StateSCreatureNormal);
}

// Starts its onTouch with the toucher.
extern "C" void fn_4_3B1D0(SCreature* being, void* toucher) {
    ScriptValue arg = ScriptValue::Make(ScriptRawOf((u8*)toucher + 0x60));
    being->StartOwnScript("onTouch", 1, &arg);
}

// Message 0x162: a player touched it.
extern "C" void fn_4_3B22C(SCreature* player, const u16* msg) {
    SCreature* being = player->mZone->Find(msg[1]);
    if (being) {
        fn_4_3B1D0(player, WorldKeyB(being));
    }
}
