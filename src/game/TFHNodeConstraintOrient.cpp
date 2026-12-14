// main.dol 0x8003D284-0x8003D544: TFHNodeConstraintOrient, the orient constraint node: a reference to
// the object it constrains to, and the factory of its TFHSubstNodeConstraintOrient.
#include "game/main/TFHSubstNode.h"

void TFHNodeConstraintOrient::Load(DataStream* stream, u32* heap) {
    TFHNode::Load(stream, heap);
    mTarget.Load(stream, heap);
}

void TFHNodeConstraintOrient::CalcInstanceSize(u32* heap) {
    *heap += sizeof(TFHSubstNodeConstraintOrient);
}

void* TFHNodeConstraintOrient::CreateInstance(u32* heap, TFHModelSubstance* owner) {
    TFHSubstNodeConstraintOrient* inst = new (heap) TFHSubstNodeConstraintOrient(this, heap, owner);
    if (inst != 0 && !(inst->mFlags & 1)) {
        inst->~TFHSubstNodeConstraintOrient();
        inst = 0;
    }
    return inst;
}

void TFHNodeConstraintOrient::CalcSize(u32* size, DataStream* stream) {
    TFHNode::CalcSize(size, stream);
    TFHReference::CalcSize(size, stream);
}
