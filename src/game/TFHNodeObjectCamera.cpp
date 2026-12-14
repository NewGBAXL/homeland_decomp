// main.dol 0x8003F148-0x8003F408: TFHNodeObjectCamera, a node with three
// camera parameters and the factory of its TFHSubstNodeObjectCamera.
#include "game/main/TFHSubstNode.h"

TFHNodeObjectCamera::TFHNodeObjectCamera() {
    mType = 2;
}

void TFHNodeObjectCamera::Load(DataStream* stream, u32* heap) {
    TFHNode::Load(stream, heap);
    stream->Read(&mNear, 4);
    stream->Read(&mFar, 4);
    stream->Read(&mFov, 4);
}

void TFHNodeObjectCamera::CalcInstanceSize(u32* heap) {
    *heap += sizeof(TFHSubstNodeObjectCamera);
}

void* TFHNodeObjectCamera::CreateInstance(u32* heap, TFHModelSubstance* owner) {
    TFHSubstNodeObjectCamera* inst = new (heap) TFHSubstNodeObjectCamera(this, heap, owner);
    if (inst != 0 && !(inst->mFlags & 1)) {
        inst->~TFHSubstNodeObjectCamera();
        inst = 0;
    }
    return inst;
}

void TFHNodeObjectCamera::CalcSize(u32* size, DataStream* stream) {
    TFHNode::CalcSize(size, stream);
    stream->Seek(12, 0);
}
