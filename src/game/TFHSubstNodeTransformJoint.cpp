// main.dol 0x8004AB40-0x8004ADE4: TFHSubstNodeTransformJoint, a transform
// substance with a joint orientation and a skinning matrix.
#include "game/main/TFHSubstNode.h"

extern "C" {
double sin(double x);
double cos(double x);
}

extern Mtx gTFHViewMtx;

void TFHSubstNodeTransformJoint::CalcSkinMatrix() {
    Mtx m;
    PSMTXConcat(mMtx, GetNode()->m54, m);
    PSMTXConcat(gTFHViewMtx, m, mSkinMtx);
}

void TFHSubstNodeTransformJoint::Vfunc20() {
    mSkinValid = 0;
    TFHSubstNodeTransform::Vfunc20();
}

void TFHSubstNodeTransformJoint::CalcRotation(MtxPtr out) const {
    Mtx r;
    f32 sx = sin(mRot.x);
    f32 cx = cos(mRot.x);
    f32 sy = sin(mRot.y);
    f32 cy = cos(mRot.y);
    f32 sz = sin(mRot.z);
    f32 cz = cos(mRot.z);
    f32 sxsy = sx * sy;
    f32 cxsy = cx * sy;
    r[0][0] = cy * cz;
    r[0][1] = cz * sxsy - cx * sz;
    r[0][2] = cz * cxsy + sx * sz;
    r[0][3] = 0.0f;
    r[1][0] = cy * sz;
    r[1][1] = sz * sxsy + cx * cz;
    r[1][2] = sz * cxsy - sx * cz;
    r[1][3] = 0.0f;
    r[2][0] = -sy;
    r[2][1] = sx * cy;
    r[2][2] = cx * cy;
    r[2][3] = 0.0f;
    PSMTXConcat(GetNode()->mJointRot, r, out);
}
