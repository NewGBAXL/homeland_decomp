// A player asks another creature to take its hand: checks both sides, then
// connects them or asks the other side's script. A failure reason is sent to
// the clients. Placeholder names.
#include "game/StateS.h"
#include "game/HostMsg.h"
#include "game/Camera.h"

u32 CreatureEventId(SCreature* creature); // alone 0xB1D58 (placeholder)

// A script value (as in the script VM sources).
struct ScriptValue {
    ScriptValue() {}
    int mRaw;
    static ScriptValue Make(int raw);
};
int ScriptRawOf(void* p);

class StateSPlayerRequestConnectHands : public StateSCreatureDoAction {
public:
    StateSPlayerRequestConnectHands(SCreature* owner, u16 target);
    virtual bool IsBlocked(SCreature* owner);
    virtual void Fail(SCreature* owner);
    virtual void Act(SCreature* owner);
    virtual int GetId();

    /* 0x1C */ int mReason; // why it failed (sent to the clients)
};

// Holding hands with someone already (placeholder).
static inline u8 InHands(SCreature* c) {
    u8 r = 0;
    if (c->V74() && c->V78()) {
        r = 1;
    }
    return r;
}

static inline void SendFailure(SCreature* self, int* reason) {
    self->mZone->Touch();
#ifdef MODULE_SERVER
    u16 id = self->mId;
    u8 r = *reason;
#else
    u8 r = *reason;
    u16 id = self->mId;
#endif
    if (BeginHostMsg(0x210)) {
        HostWriteU16(id);
        HostWriteU8(r);
        EndHostMsg();
    }
}

StateSPlayerRequestConnectHands::StateSPlayerRequestConnectHands(SCreature* owner, u16 target) {
    mReason = 0;
    mKey.mActorId = owner->mId;
    mKey.mTargetId = target;
    mKey.mKind = 6;
}

bool StateSPlayerRequestConnectHands::IsBlocked(SCreature* owner) {
    SPlayer* self = ToPlayer(owner);
    SCreature* target = self->mZone->Find(mKey.mTargetId);
    if (self->CanGuard()) {
        return 1;
    }
    if (InHands(self)) {
        mReason = 2;
        return 1;
    }
    if (target && self->IsNear(mKey.mTargetId)) {
        mReason = 3;
        return 1;
    }
    if (self->V78() && (self->GetLinked(1)->mType & 0x80)) {
        if (target && (target->mType & 0x80)) {
            mReason = 9;
        } else {
            mReason = 0xA;
        }
        return 1;
    }
    if (target) {
        if (target->CanGuard()) {
            mReason = 0xE;
            return 1;
        }
        if ((int)CreatureEventId(target) >= 10) {
            mReason = 0xF;
            return 1;
        }
        if (InHands(target)) {
            mReason = 2;
            return 1;
        }
    }
    return 0;
}

#ifdef MODULE_SERVER
// Fail's copy: the ID goes in a local of the caller, declared before the
// player, which gives the original's register order.
static inline void SendFailureId(SCreature* self, int* reason, u16& id) {
    self->mZone->Touch();
    id = self->mId;
    u8 r = *reason;
    if (BeginHostMsg(0x210)) {
        HostWriteU16(id);
        HostWriteU8(r);
        EndHostMsg();
    }
}

#endif

void StateSPlayerRequestConnectHands::Fail(SCreature* owner) {
#ifdef MODULE_SERVER
    u16 id;
    SPlayer* self = ToPlayer(owner);
    SendFailureId(self, &mReason, id);
#else
    SPlayer* self = ToPlayer(owner);
    SendFailure(self, &mReason);
#endif
    self->ActFailed(mKey.mTargetId);
}

void StateSPlayerRequestConnectHands::Act(SCreature* owner) {
    u8 failed = 0;
    SAccountPlayer* self = ToAccountPlayer(owner);
    SCreature* target = 0;
    if (mKey.mTargetId != 0xFFFF) {
        target = self->mZone->Find(mKey.mTargetId);
    }
    if (target && target->V80()) {
        SCreature* leader;
        SCreature* follower;
        u8 both = 0;
        if (!target->V74()) {
            if (target->V150()) {
                SAccountPlayer* other = ToAccountPlayer(target);
                if (!other->mActive49) {
                    if (!other->mHandsReady) {
                        goto done;
                    }
                    leader = target;
                    follower = self;
                    both = 1;
                } else {
                    leader = self;
                    follower = target;
                }
            } else {
                leader = self;
                follower = target;
            }
        } else {
            leader = target;
            follower = self;
        }
        while (leader->V78()) {
            leader = leader->GetLinked(1);
        }
        if (follower->mType == 0x8012 && ToPlayer(follower)->GetHandsLeader() != leader) {
            mReason = 4;
            failed = 1;
            goto done;
        }
        if ((follower->mType & 0x80) && leader->V74()) {
            mReason = 7;
            failed = 1;
            goto done;
        }
        if (leader->mType & 0x80) {
            mReason = 8;
            failed = 1;
            goto done;
        }
        if (!leader->VAC(&mReason)) {
            failed = 1;
            goto done;
        }
        if (!follower->VAC(&mReason)) {
            failed = 1;
            goto done;
        }
        if (!(target->mFlags23 & 8) && ((Camera*)self->V84())->GetField()->IsBlocked(&self->mPos, &target->mPos)) {
            mReason = 6;
            failed = 1;
            goto done;
        }
        Vec2 leaderPos;
        Vec2 followerPos;
        if (!leader->FindHandsPos(&leaderPos, &followerPos, follower, 0) &&
            !leader->FindHandsPos(&leaderPos, &followerPos, follower, 1)) {
            mReason = 1;
            failed = 1;
            goto done;
        }
        if (target->V150() || (!target->V78() && target->V74())) {
            leader->mPos = leaderPos;
            follower->mPos = followerPos;
            leader->ConnectHands(follower, 1.0f, 0, 1);
            if (both) {
                SAccountPlayer* other = ToAccountPlayer(target);
                self->SetHandsPartner(other, 1);
                other->SetHandsPartner(self, 1);
            }
            return;
        }
        ScriptValue arg = ScriptValue::Make(ScriptRawOf(self->ScriptSelf()));
        void* thread;
        if (self->mParams.mSlots[3] == 5) {
            thread = target->StartEventScript(self, "onRequestConnectHandsInvisible", 1, &arg);
        } else {
            thread = target->StartEventScript(self, "onRequestConnectHands", 1, &arg);
        }
        if (thread) {
            return;
        }
        mReason = 5;
        failed = 1;
    }
done:
    if (!failed) {
        if (!self->V78()) {
            self->mHandsReady = 1;
        } else {
            mReason = 0xC;
            failed = 1;
            if (!target || !target->V80()) {
                mReason = 0xD;
            }
        }
    }
    if (failed) {
        SendFailure(self, &mReason);
    }
    mPhase = 4;
}

int StateSPlayerRequestConnectHands::GetId() {
    return 0xC;
}
