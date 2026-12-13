// A shot flying from one creature to a joint of another (alone and client):
// each frame the models cover 1/(frames left) of the remaining distance and,
// in mode 2, turn to face their flight direction.
// V20 is inline (in Effect.h), so it is a weak copy emitted after the
// destructor, as in the original. The destructor is inline for every other
// unit but out of line (strong) here: the client links MotionStateCCTechShot,
// MotionStateCCSpellAbsorb and MotionStateCCFeatExchangeLife first, and
// their unreferenced weak copies would otherwise win the link, while the
// original kept this unit's copy.
#define EFFECTCCRSHOT_OWN_DTOR // see the note above
#include "game/Effect.h"
#include "game/StateCC.h"

extern "C" CCreature* fn_8001983C(void* objects, u16 id); // object by ID (main.dol)
extern u8 gObjectTable[];
extern "C" double atan2(double y, double x);

static const u8 sUnused[8] = {0xEB, 0xEB, 0xEB, 0xE6, 0x10, 0x10, 0x10, 0x10};

EffectCCrShot::EffectCCrShot(const EffectSpec* spec, CCreature* from, CCreature* to, int joint, int frames)
    : EffectCCr(spec, from) {
    mJoint = joint;
    mFrames = frames;
    if (!from) {
        HANG();
    }
    if (!to) {
        HANG();
    }
    mTarget = to->mBeamNode;
    mEnd = -1;
}

u8 EffectCCrShot::IsDone() {
    EffectModelRef it = EffectModelRef(this);
    if (!it.Get()) {
        return 1;
    }
    CCreature* target = fn_8001983C(gObjectTable, mTarget);
    if (!target) {
        return 1;
    }
    if (mCheckField && !target->FieldCheckB()) {
        return 1;
    }
    Vec3 to;
    target->mModel->GetJoint(&to, (u8)mJoint);
    int left = mStart + mFrames - mTime;
    if (left < 0) {
        return 1;
    }
    f32 t = 0.0f;
    if (left != mFrames) {
        t = 1.0f / (left + 1);
    }
    for (it = EffectModelRef(this); !it.Done(); it.Next()) {
        Move(it.Get(), &to, t);
    }
    return 0;
}

static inline f32 WrapAngle(f32 a) {
    while (a < 0.0f) {
        a += 6.2831855f;
    }
    while (a > 6.2831855f) {
        a -= 6.2831855f;
    }
    return a;
}

void EffectCCrShot::Move(EffectModel* model, const Vec3* to, f32 t) {
    EffectModelInstance* inst = model->Instance();
    EffectScale p = inst->mPos;
    const EffectScale* q = &p;
    f32 dx = to->x - q->x;
    f32 dy = to->y - q->y;
    f32 dz = to->z - q->z;
    inst->mPos.x = p.x = p.x + dx * t;
    inst->mPos.y = p.y = p.y + dy * t;
    inst->mPos.z = p.z = p.z + dz * t;
    if (mMode == 2) {
        f32 a = 1.5707964f - (f32)atan2(dz, dx);
        if (a < 0.0f) {
            a = 6.2831855f + a;
        }
        inst->mRot.x = 0.0f;
        inst->mRot.y = a;
        inst->mRot.z = 0.0f;
        inst->mRot.x = WrapAngle(inst->mRot.x);
        inst->mRot.y = WrapAngle(inst->mRot.y);
        inst->mRot.z = WrapAngle(inst->mRot.z);
    }
}

EffectCCrShot::~EffectCCrShot() {}
