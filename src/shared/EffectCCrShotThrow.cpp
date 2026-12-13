// A thrown item (alone and client): it leaves the thrower's hand and arcs
// to a target creature's joint or a point, the arc as high as half the
// distance thrown.
// NONMATCHING: IsDone (91%): register allocation, load scheduling of the
// vector copies, and the lerp reload also seen in EffectCCrShot::Move.
#include "game/Effect.h"
#include "game/StateCC.h"
#include "game/main/TFHSubstNode.h"

extern "C" CCreature* fn_8001983C(void* objects, u16 id); // object by ID (main.dol)
extern u8 gObjectTable[];
extern "C" void fn_80008738(Vec2* out, const EffectScale* v);      // (x, z) of a point (main.dol)
extern "C" f32 fn_8000874C(const Vec2* from, const Vec2* to);      // distance (main.dol)
extern "C" double pow(double, double);
extern "C" double floor(double);
f32 CreatureDistance(CCreature* from, CCreature* to);

static const u8 sUnused[8] = {0xEB, 0xEB, 0xEB, 0xE6, 0x10, 0x10, 0x10, 0x10};

EffectCCrShotThrow::EffectCCrShotThrow(const EffectSpec* spec, CCreature* from, CCreature* to, int joint)
    : EffectCCrShot(spec, from, to, joint, TravelFrames(from, to)) {}

EffectCCrShotThrow::EffectCCrShotThrow(const EffectSpec* spec, CCreature* from, const Vec3* to)
    : EffectCCrShot(spec, from, from, 0, TravelFrames(from, to)) {
    mDest.x = to->x;
    mDest.y = to->y;
    mDest.z = to->z;
}

EffectCCrShotThrow::EffectCCrShotThrow(const EffectSpec* spec, CCreature* from, const Vec3* to, int frames)
    : EffectCCrShot(spec, from, from, 0, frames) {
    mDest.x = to->x;
    mDest.y = to->y;
    mDest.z = to->z;
}

u8 EffectCCrShotThrow::IsDone() {
    CCreature* owner = Owner();
    if (!owner) {
        return 1;
    }
    CCreature* target = fn_8001983C(gObjectTable, mTarget);
    if (!target) {
        return 1;
    }
    if (mCheckField && !target->FieldCheckB()) {
        return 1;
    }
    EffectModelRef ref(this);
    EffectModel* model = ref.Get();
    if (!model) {
        return 1;
    }
    int t = mTime - mStart;
    int left = mFrames - t;
    if (t >= mFrames + 1) {
        return 1;
    }
    EffectModelInstance* inst = model->Instance();
    if (owner != target) {
        Vec3 joint;
        target->mModel->GetJoint(&joint, (u8)mJoint);
        f32 y = joint.y;
        f32 x = joint.x;
        f32 z = joint.z;
        mDest.x = x;
        mDest.y = y;
        mDest.z = z;
    }
    if (t == 0) {
        f32 m[3][4];
        ((TFHSubstNodeTransform*)owner->mModel->mSkeleton->Bone(6))->CalcWorldMatrix(m);
        Vec3 hand(m[0][3], m[1][3], m[2][3]);
        *(Vec3*)&inst->mPos = hand;
        mStartY = hand.y;
        Vec2 dest;
        fn_80008738(&dest, &mDest);
        mHeight = fn_8000874C(&owner->mPos, &dest) / 2.0f;
    } else {
        EffectScale cur = inst->mPos;
        f32 k = 1.0f / (left + 1);
        f32 p = t / (mFrames / 2.0f);
        EffectScale dest = mDest;
        Vec3 d;
        SubScale(&d, (Vec3*)&dest, &cur, k);
        cur.x += d.x;
        cur.z += d.z;
        cur.y = mHeight * (1.0f - (f32)pow(1.0f - p, 2.0));
        cur.y += mStartY + p * ((mDest.y - mStartY) / 2.0f);
        inst->mPos.x = cur.x;
        inst->mPos.y = cur.y;
        inst->mPos.z = cur.z;
    }
    return 0;
}

int EffectCCrShotThrow::TravelFrames(CCreature* from, CCreature* to) {
    return FramesFor(CreatureDistance(from, to));
}

int EffectCCrShotThrow::TravelFrames(CCreature* from, const Vec3* to) {
    Vec2 dest;
    fn_80008738(&dest, (const EffectScale*)to);
    return FramesFor(fn_8000874C(&from->mPos, &dest));
}

int EffectCCrShotThrow::FramesFor(f32 distance) {
    int frames = (f32)floor(20.0f * (distance / 25.0f));
    if (frames > 20) {
        frames = 20;
    }
    if (frames < 4) {
        frames = 4;
    }
    return frames;
}

EffectCCrShotThrow::~EffectCCrShotThrow() {}
