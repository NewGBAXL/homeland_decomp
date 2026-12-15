// Players near the owner (within 2.1) who can take a share of experience:
// their controlling player is a local player (kind 0x4013) and they are not
// excluded (alone and client).
#include "game/TargetFilter.h"
#include "game/StateCCP.h"

f32 ReachDistance(CCreature* a, CCreature* b); // fn_3_86090 (placeholder)
CCreature* ControllerOf(CCreature* c);         // fn_3_3720C (placeholder)

void TargetFilterProvideExp::Collect(CCreature** out, TargetPredicate* predicate) {
    Clear(out);
    for (CreatureIter it = AreaCreatures(mOwner->GetCamera()); it.mCur < it.mEnd; it.Next()) {
        CCreature* c = *it.mCur;
        if (c == mOwner) {
            continue;
        }
        if (c->mHp <= 0) {
            continue;
        }
        if (2.1f < ReachDistance(mOwner, c)) {
            continue;
        }
        if (predicate && !predicate->Test(c)) {
            continue;
        }
#ifndef MODULE_SERVER
        // (Compiled out of the server copy: there it collects no one.)
        if (!(c->mType & 0x10)) {
            continue;
        }
        if (ControllerOf(c)->mType != 0x4013) {
            continue;
        }
        if (((CControllablePlayer*)c)->mStates.mNoExp) {
            continue;
        }
        Add(out, c);
#endif
    }
}

u8 TargetFilterProvideExp::Unk08() {
    return 0;
}
