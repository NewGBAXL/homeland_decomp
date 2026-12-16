// Following a player (a fellow follows its owner; others join the
// player's follower list): keeps to one of eight spots behind the target,
// walks after it, or takes the leader's trail when the leader is busy.
// Placeholder names.
//
// NONMATCHING (alone and server alike): Update allocates this/leader/owner
// to r31/r30/r29 where the original has r30/r29/r31 (the CanMove inline's
// owner temp has 27 previous neighbours; the original's apparently >28).
// Batch 58 tried: owner copied into a local for CanMove (28 neighbours,
// still one short), masks/int copies inside a CanMove copy, CanMove written
// out with named locals, autowrap.py (every member read and call argument
// through Rd/Id/Cv template inlines, and pairs).
#include "game/HostRodata.h"
#include "game/SCreature.h"
#include "game/Condition.h"
#include "game/StateS.h"
#include "game/HostMsg.h"

extern "C" {
f32 fn_8000874C(const Vec2* from, const Vec2* to); // distance
void fn_800087E0(f32* angle, const Vec2* from, const Vec2* to);
void fn_800088D0(Vec2* pos, const f32* angle, f32 distance);
f32 fn_80008950(const Vec2* v); // length
}
f32 NormalizeAngle(f32 angle);
u8 CanWalkTo(SCreature* c, SZone* zone, Vec2* to, int a); // alone 0x200B4 (Creature_2.cpp; placeholder)
void SlideMoved(SCreature* creature);                     // alone 0xAD5D0 (placeholder)
// Joins / leaves a player's follower list (SPlayer.cpp; placeholder names).
void PushFollower(SCreature* player, SCreature* follower);  // SPlayer.cpp: its 4-entry follower ring
void EraseFollower(SCreature* player, SCreature* follower);
#ifdef MODULE_SERVER
#define CanStandAt fn_4_E6378
#else
#define CanStandAt fn_2_20310
#endif
// Whether the creature can stand where it is (Creature_2.cpp's fn_3_871F0).
extern "C" u8 CanStandAt(SCreature* c, SZone* zone, const Vec2* to, int mode);

class MoveAlgorithmFollow : public MoveAlgorithm {
public:
    MoveAlgorithmFollow(SCreature* owner, SCreature* leader);
    virtual void Enter();
    virtual void Exit();
    virtual void Update();
    void Follow(SCreature* target);
    void SpotOf(Angle toward, Vec2* out, SCreature* target);
    void Step(f32* angle, f32 distance, SCreature* target);
    void Arrive(SCreature* target);
    virtual int V14();

    /* 0x18 */ SCreature* mLeader;
    /* 0x1C */ u16 mLeaderId;
    /* 0x1E */ s16 mSpot;     // which of the eight spots (SCreature::RedirectMove)
    /* 0x20 */ s8 mIsFellow;
    /* 0x21 */ s8 mPaused;    // set by SCreature::RedirectMove
    /* 0x22 */ s8 mJumped;
    /* 0x23 */ s8 mOnTrail;
};

// The spots around the target, before turning them its way.
static Vec2 sSpot0(0.0f, -10.0f);
static Vec2 sSpot1(10.0f, -10.0f);
static Vec2 sSpot2(-10.0f, -10.0f);
static Vec2 sSpot3(0.0f, -20.0f);
static Vec2 sSpot4(10.0f, -20.0f);
static Vec2 sSpot5(-10.0f, -20.0f);
static Vec2 sSpot6(-20.0f, -20.0f);
static Vec2 sSpot7(20.0f, -20.0f);
static Vec2* sSpots[8] = {&sSpot0, &sSpot1, &sSpot2, &sSpot3, &sSpot4, &sSpot5, &sSpot6, &sSpot7};

static inline f32 AngleTo(const Vec2* from, const Vec2* to) {
    f32 a;
    fn_800087E0(&a, from, to);
    return a;
}

static inline int ActionId(SCreature* c) {
    return c->mActionStates.Cur() ? c->mActionStates.Cur()->GetId() : 0;
}

// Whether a creature is free to walk (as in SCreature::UpdateMove).
static inline bool CanMove(SCreature* c) {
    bool ok = !c->V4C()->IsActionBlocked();
    if (ok) {
        ok = c->mHp > 0;
    }
    if (ok) {
        ok = !c->CanGuard();
    }
    if (ok) {
        u8 m = (c->mType >> 5) & 1;
        if (m) m = c->V70();
        ok = !m;
    }
    if (ok) {
        bool h = c->V74();
        if (!h) h = c->V78();
        ok = !h;
    }
    if (ok) {
        ok = !(c->mFlags23 & 8);
    }
    if (ok) {
        ok = c->mNoWarp <= 0;
    }
    if (ok) {
        ActionStateSCreature* state = c->mActionStates.Cur();
        bool busy = state != 0;
        if (busy) busy = state->V18();
        ok = !busy;
    }
    if (ok) {
        u16 kind = c->unk2;
        bool big = kind == 0x10E;
        if (!big) big = kind == 0x10F;
        ok = !big;
    }
    return ok;
}

// Turns the owner toward a point (unless its facing is locked).
static inline void FaceAngle(SCreature* owner, const f32& angle) {
    if (!(owner->mFlags23 & 0x10)) {
        owner->mFacing = angle;
    }
}

static inline void TurnToward(SCreature* owner, Vec2* to) {
    f32 angle;
    fn_800087E0(&angle, &owner->mPos, to);
    if (!(owner->mFlags23 & 0x10)) {
        owner->mFacing = angle;
    }
}

static inline void FacePoint2(SCreature* owner, Vec2* to) {
    if (owner->mPos != *to) {
        TurnToward(owner, to);
    }
}

static inline void FacePoint(SCreature* owner, Vec2* to) {
    if (owner->mPos != *to) {
        f32 angle;
        fn_800087E0(&angle, &owner->mPos, to);
        if (!(owner->mFlags23 & 0x10)) {
            owner->mFacing = angle;
        }
    }
}

// Turns the owner toward a creature (unless its facing is locked).
static inline void FaceToward(SCreature* owner, SCreature* target) {
    if (target) {
        Vec2* to = &target->mPos;
        if (owner->mPos != *to) {
            f32 angle;
            fn_800087E0(&angle, &owner->mPos, to);
            if (!(owner->mFlags23 & 0x10)) {
                owner->mFacing = angle;
            }
        }
    }
}

// Sets the owner's facing (unless it is locked).
static inline void TurnTo(SCreature* owner, f32 angle) {
    if (owner->mFacing != angle) {
        if (!(owner->mFlags23 & 0x10)) {
            owner->mFacing = angle;
        }
    }
}

static inline f32 Min(f32 a, f32 b) {
    return a < b ? a : b;
}

MoveAlgorithmFollow::MoveAlgorithmFollow(SCreature* owner, SCreature* leader) : MoveAlgorithm(owner) {
    if (!leader->mZone) {
        HANG();
    }
    mLeaderId = leader->mId;
}

void MoveAlgorithmFollow::Enter() {
    SCreature* leader = (SCreature*)mOwner->mZone->FindPlayerHere(mLeaderId);
    if (!leader) {
        HANG();
    }
    SFellow* fellow = (mOwner->mType & 0x10) ? (SFellow*)mOwner : 0;
    if (fellow) {
        if (!fellow->mLeader) {
            HANG();
        }
        if (fellow->mLeader != leader) {
            HANG();
        }
        mIsFellow = 1;
    } else {
        PushFollower(leader, mOwner);
        mIsFellow = 0;
    }
    mSpot = 0;
    mLeader = leader;
    mPaused = 0;
    mJumped = 0;
    mOnTrail = 0;
}

void MoveAlgorithmFollow::Exit() {
    SCreature* leader = (SCreature*)mOwner->mZone->FindPlayerHere(mLeaderId);
    if (!leader) {
        HANG();
    }
    if (ActionId(mOwner) != 2) {
        mOwner->SetM30(gModelInfo[mOwner->unk2].mSpeed);
    }
    if (!mIsFellow) {
        EraseFollower(leader, mOwner);
    }
}

void MoveAlgorithmFollow::Update() {
    if (mPaused) {
        return;
    }
    SCreature* leader = (SCreature*)mOwner->mZone->FindPlayerHere(mLeaderId);
    if (!leader) {
        HANG();
    }
    if (!leader->mActionPending) {
        mOnTrail = 0;
    }
    if (mOwner->mHp <= 0) {
        return;
    }
    if (((u8*)mOwner->V4C())[1] == 1) {
        OnBlocked();
        return;
    }
    if (((u8*)mOwner->V4C())[4] == 6) {
        OnConfused();
        return;
    }
    if (CanMove(mOwner) && ActionId(mOwner) != 2) {
        Follow(leader);
    }
}

// The radius read through an inline: the 0.1 constant then gets f1.
static inline f32 RadiusOf(SCreature* c) {
    return c->Base()->mRadius;
}

void MoveAlgorithmFollow::Follow(SCreature* target) {
    Vec2 pos;
    Angle toward;
    f32 distance;
    f32 facing;
    f32 facing2;
    Angle trail;
    f32 reach;
    f32 dir;
    fn_800087E0(&dir, &mOwner->mPos, &target->mPos);
    toward.value = dir;
    distance = fn_8000874C(&mOwner->mPos, &target->mPos);
    f32 leaderDistance = fn_8000874C(&mOwner->mPos, &mLeader->mPos);
    int frames = mOwner->mZone->mFrames;
    f32 step = target->Base()->WalkSpeed(0);
    step *= frames;
    s8 jumped = mJumped;
    mJumped = 0;
    SZone* zone = mOwner->mZone;
    CameraField* field = ((Camera*)zone)->GetField();
    if (distance < 0.1) {
        Arrive(target);
        return;
    }
    if (!field->IsBlocked(&mLeader->mPos, &mOwner->mPos) && (distance <= 14.0f || leaderDistance <= 14.0f)) {
        SCreature* owner = mOwner;
        if (!owner->mActionPending || jumped) {
            if (owner->mFacing != toward.value) {
                owner->Face(target);
            }
            return;
        }
    }
    if (distance > 100.0f && leaderDistance > 100.0f) {
        SpotOf(toward, &pos, target);
        if (CanWalkTo(mOwner, mOwner->mZone, &pos, 0)) {
            mOwner->mPos = pos;
            SlideMoved(mOwner);
            return;
        }
    }
    if (!target->mActionPending) {
        pos = target->mPos;
        reach = 0.1 + (RadiusOf(mOwner) + target->Base()->mRadius);
        distance = fn_8000874C(&mOwner->mPos, &pos) - reach;
        if (distance < 5.0) {
            Arrive(target);
            return;
        }
        if (CanStandAt(mOwner, zone, &mOwner->mPos, 0)) {
            SpotOf(toward, &pos, target);
            FacePoint2(mOwner, &pos);
            distance = fn_8000874C(&mOwner->mPos, &pos);
            facing = mOwner->mFacing;
            if (mOwner->V54(zone, step, &facing, &facing, &distance, 3, 1)) {
                distance = Min(distance, step);
                Step(&facing, distance, target);
                return;
            }
        }
        f32 to = AngleTo(&mOwner->mPos, &target->mPos);
        pos = target->mPos;
        reach = 0.1 + (RadiusOf(mOwner) + target->Base()->mRadius);
        distance = fn_8000874C(&mOwner->mPos, &pos) - reach;
        if (distance < 8.0f) {
            Arrive(target);
            return;
        }
        if (!(mOwner->mFlags23 & 0x10)) {
            mOwner->mFacing = to;
        }
        facing2 = mOwner->mFacing;
        if (mOwner->V54(zone, step, &facing2, &facing2, &distance, 2, 0)) {
            Step(&facing2, Min(distance, step), target);
            return;
        }
        Arrive(target);
        return;
    }
    if (CanMove(mLeader) && !mLeader->mActionPending) {
        return;
    }
    SCreature* l = mLeader;
    if (l == target) {
        pos = l->mTrail[1];
    } else {
        pos = l->mTrail[2];
    }
    trail.value = AngleTo(&mOwner->mPos, &pos);
    f32 d = fn_8000874C(&mOwner->mPos, &pos);
    distance = d;
    if (!mOnTrail) {
        if (d > 9.0f) {
            Step(&trail.value, d, target);
            mOnTrail = 1;
            return;
        }
        Arrive(target);
        return;
    }
    if (d > 0.1f) {
        Step(&trail.value, d, target);
    }
}

// The owner's spot behind the target.
void MoveAlgorithmFollow::SpotOf(Angle toward, Vec2* out, SCreature* target) {
    Vec2 pos = target->mPos;
    Vec2 origin(0.0f, 0.0f);
    f32 length = fn_80008950(sSpots[mSpot]);
    Angle dir;
    dir.value = NormalizeAngle(target->mFacing - AngleTo(sSpots[mSpot], &origin));
    fn_800088D0(&pos, &dir.value, length);
    f32 y = pos.y;
    f32 x = pos.x;
    out->x = x;
    out->y = y;
}

// One step along an angle, telling the clients.
void MoveAlgorithmFollow::Step(f32* angle, f32 distance, SCreature* target) {
    SCreature* owner = mOwner;
    if (!(owner->mFlags23 & 0x10)) {
        owner->mFacing = *angle;
    }
    fn_800088D0(&mOwner->mPos, angle, distance);
    mOwner->mZone->Touch();
    SCreature* self = mOwner;
#ifdef MODULE_SERVER
    u16 id = self->mId;
    Angle a = *(Angle*)angle;
    f32 x = self->mPos.x;
    f32 y = self->mPos.y;
#else
    Angle a = *(Angle*)angle;
    f32 x = self->mPos.x;
    f32 y = self->mPos.y;
    u16 id = self->mId;
#endif
    if (BeginHostMsg(0x18E)) {
        HostWriteU16(id);
        HostWriteFloat(x);
        HostWriteFloat(y);
        HostWriteFloat(a.value);
        EndHostMsg();
    }
    SlideMoved(mOwner);
}

// Stops next to the target, facing it.
void MoveAlgorithmFollow::Arrive(SCreature* target) {
    if (fn_8000874C(&mOwner->mPos, &target->mPos) < 0.1) {
        TurnTo(mOwner, mOwner->mFacing);
    } else {
        f32 dir;
        fn_800087E0(&dir, &mOwner->mPos, &target->mPos);
        SCreature* owner = mOwner;
        if (owner->mFacing != dir) {
            FaceToward(owner, target);
        }
    }
    mOwner->StartAction();
    mOwner->ResetTrail();
}

int MoveAlgorithmFollow::V14() {
    return 9;
}
