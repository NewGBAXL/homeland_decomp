// main.dol 0x80041C4C-0x80042090: TFHNodeTransformJoint, a transform node
// with a joint orientation (three angles turned into a rotation matrix on
// load) and another matrix; the factory of its TFHSubstNodeTransformJoint.
#include "game/main/TFHSubstNode.h"

extern "C" {
double sin(double x);
double cos(double x);
}

void TFHNodeTransformJoint::Load(DataStream* stream, u32* heap) {
    TFHVec3 angles;
    stream->Read(&angles, sizeof(TFHVec3));
    stream->Read(m54, sizeof(m54));
    TFHNodeTransform::Load(stream, heap);
    f32 sx = sin(angles.x);
    f32 cx = cos(angles.x);
    f32 sy = sin(angles.y);
    f32 cy = cos(angles.y);
    f32 sz = sin(angles.z);
    f32 cz = cos(angles.z);
    f32 sxsy = sx * sy;
    f32 cxsy = cx * sy;
    mJointRot[0][0] = cy * cz;
    mJointRot[0][1] = cz * sxsy - cx * sz;
    mJointRot[0][2] = cz * cxsy + sx * sz;
    mJointRot[0][3] = 0.0f;
    mJointRot[1][0] = cy * sz;
    mJointRot[1][1] = sz * sxsy + cx * cz;
    mJointRot[1][2] = sz * cxsy - sx * cz;
    mJointRot[1][3] = 0.0f;
    mJointRot[2][0] = -sy;
    mJointRot[2][1] = sx * cy;
    mJointRot[2][2] = cx * cy;
    mJointRot[2][3] = 0.0f;
}

void TFHNodeTransformJoint::CalcInstanceSize(u32* heap) {
    *heap += sizeof(TFHSubstNodeTransformJoint);
    TFHSubstNodeTransform::CalcSize(heap, this);
}

void* TFHNodeTransformJoint::CreateInstance(u32* heap, TFHModelSubstance* owner) {
    TFHSubstNodeTransformJoint* inst = new (heap) TFHSubstNodeTransformJoint(this, heap, owner);
    if (inst != 0 && !(inst->mFlags & 1)) {
        inst->~TFHSubstNodeTransformJoint();
        inst = 0;
    }
    return inst;
}

void TFHNodeTransformJoint::CalcSize(u32* size, DataStream* stream) {
    stream->Seek(sizeof(TFHVec3) + sizeof(f32[3][4]), 0);
    TFHNodeTransform::CalcSize(size, stream);
}
