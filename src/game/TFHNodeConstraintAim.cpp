// main.dol 0x8003CC18-0x8003CFC4: TFHNodeConstraintAim, the aim constraint
// node: a reference to its target and two words, and the factory of its
// TFHSubstNodeConstraintAim. The unit also holds the first (kept) copies of
// the TFHSubstNodeModel and TFHSubstNodeConstraint vtables.
#include "game/main/TFHSubstNode.h"

void TFHNodeConstraintAim::Load(DataStream* stream, u32* heap) {
    TFHNode::Load(stream, heap);
    mTarget.Load(stream, heap);
    stream->Read(&mAimAxis, 4);
    stream->Read(&mUpAxis, 4);
}

void TFHNodeConstraintAim::CalcInstanceSize(u32* heap) {
    *heap += sizeof(TFHSubstNodeConstraintAim);
}

void* TFHNodeConstraintAim::CreateInstance(u32* heap, TFHModelSubstance* owner) {
    TFHSubstNodeConstraintAim* inst = new (heap) TFHSubstNodeConstraintAim(this, heap, owner);
    if (inst != 0 && !(inst->mFlags & 1)) {
        inst->~TFHSubstNodeConstraintAim();
        inst = 0;
    }
    return inst;
}

void TFHNodeConstraintAim::CalcSize(u32* size, DataStream* stream) {
    TFHNode::CalcSize(size, stream);
    TFHReference::CalcSize(size, stream);
    stream->Seek(8, 0);
}
