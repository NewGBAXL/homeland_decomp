// main.dol 0x8003D804-0x8003DAC4: TFHNodeConstraintScale, the scale constraint node: a reference to
// the object it constrains to, and the factory of its TFHSubstNodeConstraintScale.
#include "game/main/TFHSubstNode.h"

void TFHNodeConstraintScale::Load(DataStream* stream, u32* heap) {
    TFHNode::Load(stream, heap);
    mTarget.Load(stream, heap);
}

void TFHNodeConstraintScale::CalcInstanceSize(u32* heap) {
    *heap += sizeof(TFHSubstNodeConstraintScale);
}

void* TFHNodeConstraintScale::CreateInstance(u32* heap, TFHModelSubstance* owner) {
    TFHSubstNodeConstraintScale* inst = new (heap) TFHSubstNodeConstraintScale(this, heap, owner);
    if (inst != 0 && !(inst->mFlags & 1)) {
        inst->~TFHSubstNodeConstraintScale();
        inst = 0;
    }
    return inst;
}

void TFHNodeConstraintScale::CalcSize(u32* size, DataStream* stream) {
    TFHNode::CalcSize(size, stream);
    TFHReference::CalcSize(size, stream);
}
