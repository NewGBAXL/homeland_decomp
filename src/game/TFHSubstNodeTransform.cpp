// main.dol 0x80049620-0x8004AB40: TFHSubstNodeTransform, the substance of a
// transform node: binds its children, constraints and object, and builds
// its matrix from the animated pose, the constraints and (for billboards)
// the camera.
#include "game/main/TFHSubstNodeReady.h"
#include "game/main/TFHSubstNodeUpdated.h"

extern "C" {
void* memset(void* dst, int c, unsigned long n);
void PSMTXTrans(Mtx m, f32 x, f32 y, f32 z);
void PSMTXScale(Mtx m, f32 x, f32 y, f32 z);
void PSMTXRotRad(Mtx m, char axis, f32 rad);
void PSMTXTranspose(const Mtx src, Mtx xpose);
double sin(double x);
double cos(double x);
double atan2(double y, double x);
}

// The renderer (unk_80036870).
extern "C" {
void fn_80037900(TFHSubstNode* node, int arg); // updates node
bool fn_80037A88(TFHSubstNode* node);          // queues node again
void fn_80037C14(TFHSubstNode* node, int arg);
}
extern TFHSubstNodeObjectCamera* gTFHCamera;
extern Mtx gTFHViewMtx;

// MSL's inline sqrtf (math.h).
static inline float sqrtf(float x) {
    static const double _half = .5;
    static const double _three = 3.0;
    volatile float y;
    if (x > 0.0f) {
        double guess = __frsqrte((double)x);
        guess = _half * guess * (_three - guess * guess * x);
        guess = _half * guess * (_three - guess * guess * x);
        guess = _half * guess * (_three - guess * guess * x);
        y = (float)(x * guess);
        return y;
    }
    return x;
}

// Normalizes the three row vectors of m's rotation part.
static inline void NormalizeRows(Mtx m) {
    Vec v;
    v.x = m[0][0];
    v.y = m[0][1];
    v.z = m[0][2];
    PSVECNormalize(&v, &v);
    m[0][0] = v.x;
    m[0][1] = v.y;
    m[0][2] = v.z;
    v.x = m[1][0];
    v.y = m[1][1];
    v.z = m[1][2];
    PSVECNormalize(&v, &v);
    m[1][0] = v.x;
    m[1][1] = v.y;
    m[1][2] = v.z;
    v.x = m[2][0];
    v.y = m[2][1];
    v.z = m[2][2];
    PSVECNormalize(&v, &v);
    m[2][0] = v.x;
    m[2][1] = v.y;
    m[2][2] = v.z;
}

TFHSubstNodeTransform::TFHSubstNodeTransform(TFHNodeTransform* node, u32* heap, TFHModelSubstance* owner)
    : TFHSubstNodeModel(owner), mNode(node), mParent(0), mChildren(0), mConstraints(0), mObject(0), mVisible(1),
      mAnimated(1) {
    mType = mNode->mType;
    if (mNode->mRefCountA != 0) {
        mChildren = (TFHSubstNodeTransform**)heap[0];
        heap[0] += (mNode->mRefCountA * 4 + 3) & ~3;
        memset(mChildren, 0, mNode->mRefCountA * 4);
    }
    if (mNode->mRefCountB != 0) {
        mConstraints = (TFHSubstNodeConstraint**)heap[0];
        heap[0] += (mNode->mRefCountB * 4 + 3) & ~3;
        memset(mConstraints, 0, mNode->mRefCountB * 4);
    }
    mPos = mNode->mPos;
    mRot = mNode->mRot;
    mScale = mNode->mScale;
    mLayer = mNode->mLayer;
    SetReady();
}

TFHSubstNodeTransform::~TFHSubstNodeTransform() {}

MtxPtr TFHSubstNodeTransform::CalcViewMatrices() {
    PSMTXConcat(gTFHViewMtx, mMtx, mViewMtx);
    PSMTXInverse(mViewMtx, mInvViewMtx);
    PSMTXTranspose(mInvViewMtx, mNrmMtx);
    return mViewMtx;
}

void TFHSubstNodeTransform::CalcWorldMatrix(MtxPtr out) const {
    TFHSubstNodeConstraint* cons[4] = {0, 0, 0, 0};
    for (u32 i = 0; i < mNode->mRefCountB; i++) {
        TFHSubstNodeConstraint* c = mConstraints[i];
        if (c != 0 && c->Vfunc28()) {
            switch (c->Vfunc2C()) {
            case 1:
                cons[0] = c;
                break;
            case 2:
                cons[1] = c;
                break;
            case 3:
                cons[2] = c;
                break;
            case 4:
                cons[3] = c;
                break;
            }
        }
    }
    CalcMatrix(out, cons, 1);
}

void TFHSubstNodeTransform::CalcMatrix(MtxPtr out, TFHSubstNodeConstraint* const* cons, u8 world) const {
    if (mParent != 0) {
        if (world) {
            mParent->CalcWorldMatrix(out);
        } else {
            PSMTXCopy(mParent->mMtx, out);
        }
    } else {
        PSMTXIdentity(out);
    }
    if (cons[3] != 0) {
        cons[3]->Vfunc30(out, world);
        return;
    }
    Mtx t;
    if (cons[0] != 0) {
        cons[0]->Vfunc30(out, world);
    } else {
        PSMTXTrans(t, mPos.x, mPos.y, mPos.z);
        PSMTXConcat(out, t, out);
    }
    if (cons[1] != 0) {
        cons[1]->Vfunc30(out, world);
    } else {
        TFHSubstNodeObjectCamera* camera = gTFHCamera;
        TFHSubstNodeTransform* view = camera->mTransform;
        if (mNode->mBillboard == 0 || view == 0 || !(view->mFlags & 2)) {
            CalcRotation(t);
            PSMTXConcat(out, t, out);
        } else {
            Vec dir;
            camera->GetDirection(&dir, world);
            PSVECScale(&dir, &dir, -1.0f);
            Mtx r;
            switch (mNode->mBillboard) {
            case 3: {
                Vec right;
                Vec up = {0.0f, 1.0f, 0.0f};
                PSVECCrossProduct(&up, &dir, &right);
                PSVECNormalize(&right, &right);
                PSVECCrossProduct(&dir, &right, &up);
                r[0][0] = right.x;
                r[1][0] = right.y;
                r[2][0] = right.z;
                r[0][1] = up.x;
                r[1][1] = up.y;
                r[2][1] = up.z;
                r[0][2] = dir.x;
                r[1][2] = dir.y;
                r[2][2] = dir.z;
                r[2][3] = r[1][3] = r[0][3] = 0.0f;
                break;
            }
            case 1:
                PSMTXRotRad(r, 'y', atan2(dir.x, dir.z));
                break;
            case 2:
                PSMTXRotRad(r, 'x', atan2(-dir.y, sqrtf(dir.x * dir.x + dir.z * dir.z)));
                break;
            }
            Mtx inv;
            Mtx rot;
            PSMTXCopy(r, rot);
            rot[2][3] = rot[1][3] = rot[0][3] = 0.0f;
            NormalizeRows(rot);
            PSMTXCopy(out, inv);
            inv[2][3] = inv[1][3] = inv[0][3] = 0.0f;
            PSMTXInverse(inv, inv);
            NormalizeRows(inv);
            PSMTXConcat(inv, rot, rot);
            PSMTXConcat(out, rot, out);
        }
    }
    if (cons[2] != 0) {
        cons[2]->Vfunc30(out, world);
    } else {
        PSMTXScale(t, mScale.x, mScale.y, mScale.z);
        PSMTXConcat(out, t, out);
    }
}

void TFHSubstNodeTransform::Vfunc14(TFHModelSubstance* model) {
    for (u32 i = 0; i < mNode->mRefCountA; i++) {
        TFHReference& ref = mNode->mRefsA[i];
        if (ref.IsSet() && ref.mId == 0xFFFFFFFF) {
            mChildren[i] = (TFHSubstNodeTransform*)model->GetNode(ref.mIndex);
            mChildren[i]->mParent = this;
        }
    }
    for (u32 i = 0; i < mNode->mRefCountB; i++) {
        TFHReference& ref = mNode->mRefsB[i];
        if (ref.IsSet() && ref.mId == 0xFFFFFFFF) {
            mConstraints[i] = (TFHSubstNodeConstraint*)model->GetNode(ref.mIndex);
        }
    }
    TFHReference& ref = mNode->mObject;
    if (ref.IsSet() && ref.mId == 0xFFFFFFFF) {
        mObject = (TFHSubstNodeObject*)model->GetNode(ref.mIndex);
        mObject->SetTransform(this);
    }
}

static inline bool LinkMatches(const TFHReference* ref, u32 id, const TFHSubstLink* link) {
    return ref->mId == id && (link->mIndex == 0xFFFFFFFF || ref->mIndex == link->mIndex);
}

void TFHSubstNodeTransform::Vfunc18(TFHSubstLink* link) {
    if (mChildren != 0) {
        u32 id = link->mId;
        for (u32 i = 0; i < mNode->mRefCountA; i++) {
            TFHReference* ref = &mNode->mRefsA[i];
            if (LinkMatches(ref, id, link)) {
                mChildren[i] = (TFHSubstNodeTransform*)link->mTarget;
                mChildren[i]->mParent = this;
            }
        }
    }
    TFHSubstNodeConstraint** cons = mConstraints;
    if (cons != 0) {
        TFHBindLinks(cons, mNode->mRefsB, mNode->mRefCountB, link->mId, link->mIndex, link->mTarget);
    }
    if (TFHLinkMatches(mNode->mObject, link)) {
        mObject = (TFHSubstNodeObject*)link->mTarget;
        mObject->SetTransform(this);
    }
}

void TFHSubstNodeTransform::Vfunc1C(TFHModelSubstance* model, u32 id) {
    if (mChildren != 0) {
        TFHReference* ref = mNode->mRefsA;
        for (u32 i = 0; i < mNode->mRefCountA; i++, ref++) {
            TFHSubstNode* target = ref->Resolve(model, id);
            if (target != 0) {
                mChildren[i] = (TFHSubstNodeTransform*)target;
                mChildren[i]->mParent = this;
            }
        }
    }
    if (mConstraints != 0) {
        TFHResolveRefs(mConstraints, mNode->mRefsB, mNode->mRefCountB, model, id);
    }
    TFHSubstNode* target = mNode->mObject.Resolve(model, id);
    if (target != 0) {
        mObject = (TFHSubstNodeObject*)target;
        mObject->SetTransform(this);
    }
}

void TFHSubstNodeTransform::Vfunc20() {
    mFlags &= ~2;
    mRetries = 0;
    Vfunc24();
}

void TFHSubstNodeTransform::Update() {
    TFHSubstNodeConstraint* cons[4] = {0, 0, 0, 0};
    if (mNode->mBillboard != 0 && gTFHCamera->mTransform != 0 && !(gTFHCamera->mTransform->mFlags & 2)) {
        if (Defer()) {
            return;
        }
    }
    for (u32 i = 0; i < mNode->mRefCountB; i++) {
        if (mConstraints[i] != 0) {
            if (mConstraints[i]->Vfunc28()) {
                switch (mConstraints[i]->Vfunc2C()) {
                case 1:
                    cons[0] = mConstraints[i];
                    break;
                case 2:
                    cons[1] = mConstraints[i];
                    break;
                case 3:
                    cons[2] = mConstraints[i];
                    break;
                case 4:
                    cons[3] = mConstraints[i];
                    break;
                }
            } else if (Defer()) {
                return;
            }
        }
    }
    CalcMatrix(mMtx, cons, 0);
    if (mParent != 0) {
        mDrawn = mVisible && mParent->mDrawn;
    } else {
        mDrawn = mVisible;
    }
    if (mDrawn && 0.0f == mMtx[0][0] && 0.0f == mMtx[1][0] && 0.0f == mMtx[2][0] && 0.0f == mMtx[0][1] &&
        0.0f == mMtx[1][1] && 0.0f == mMtx[2][1] && 0.0f == mMtx[0][2] && 0.0f == mMtx[1][2] &&
        0.0f == mMtx[2][2]) {
        mDrawn = 0;
    }
    if (mDrawn && mObject != 0) {
        mObject->Submit(this);
    }
    SetUpdated();
    for (int i = mNode->mRefCountA - 1; i >= 0; i--) {
        if (mChildren[i] != 0) {
            fn_80037900(mChildren[i], 0);
        }
    }
    if (mObject != 0) {
        fn_80037900(mObject, 0);
    }
}

bool TFHSubstNodeTransform::Defer() {
    if (mRetries < 10) {
        mRetries++;
        return fn_80037A88(this);
    }
    return false;
}

void TFHSubstNodeTransform::Vfunc24() {
    for (int i = mNode->mRefCountA - 1; i >= 0; i--) {
        if (mChildren[i] != 0) {
            fn_80037C14(mChildren[i], 0);
        }
    }
    if (mObject != 0) {
        fn_80037C14(mObject, 0);
    }
}

void TFHSubstNodeTransform::CalcRotation(MtxPtr out) const {
    f32 sx = sin(mRot.x);
    f32 cx = cos(mRot.x);
    f32 cy;
    f32 sy = sin(mRot.y);
    cy = cos(mRot.y);
    f32 sz = sin(mRot.z);
    f32 cz = cos(mRot.z);
    f32 sxsy = sx * sy;
    f32 cxsy = cx * sy;
    out[0][0] = cy * cz;
    out[0][1] = cz * sxsy - cx * sz;
    out[0][2] = cz * cxsy + sx * sz;
    out[0][3] = 0.0f;
    out[1][0] = cy * sz;
    out[1][1] = sz * sxsy + cx * cz;
    out[1][2] = sz * cxsy - sx * cz;
    out[1][3] = 0.0f;
    out[2][0] = -sy;
    out[2][1] = sx * cy;
    out[2][2] = cx * cy;
    out[2][3] = 0.0f;
}

void TFHSubstNodeTransform::SetLayer(u32 layer) {
    mLayer = layer;
    if (mParent != 0) {
        mLayerSum = mParent->mLayerSum + mLayer;
    } else {
        mLayerSum = mLayer;
    }
    for (u32 i = 0; i < mNode->mRefCountA; i++) {
        mChildren[i]->SetLayer(mChildren[i]->mLayer);
    }
}

void TFHSubstNodeTransform::SetAnimated(s8 animated) {
    mAnimated = animated;
    for (u32 i = 0; i < mNode->mRefCountA; i++) {
        mChildren[i]->SetAnimated(animated);
    }
}

void TFHSubstNodeTransform::ResetPose() {
    mPos = mNode->mPos;
    mRot = mNode->mRot;
    mScale = mNode->mScale;
    for (u32 i = 0; i < mNode->mRefCountA; i++) {
        mChildren[i]->ResetPose();
    }
}

void TFHSubstNodeTransform::CalcSize(u32* size, TFHNodeTransform* node) {
    if (node->mRefCountA != 0) {
        size[0] += (node->mRefCountA * 4 + 3) & ~3;
    }
    if (node->mRefCountB != 0) {
        size[0] += (node->mRefCountB * 4 + 3) & ~3;
    }
}

u32 TFHSubstNodeTransform::GetId() {
    return mNode->mId;
}
