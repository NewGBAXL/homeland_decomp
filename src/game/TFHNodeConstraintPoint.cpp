// main.dol 0x8003D544-0x8003D804: TFHNodeConstraintPoint, the point constraint node: a reference to
// the object it constrains to, and the factory of its TFHSubstNodeConstraintPoint.
#include "game/main/TFHSubstNode.h"

void TFHNodeConstraintPoint::Load(DataStream* stream, u32* heap) {
    TFHNode::Load(stream, heap);
    mTarget.Load(stream, heap);
}

void TFHNodeConstraintPoint::CalcInstanceSize(u32* heap) {
    *heap += sizeof(TFHSubstNodeConstraintPoint);
}

void* TFHNodeConstraintPoint::CreateInstance(u32* heap, TFHModelSubstance* owner) {
    TFHSubstNodeConstraintPoint* inst = new (heap) TFHSubstNodeConstraintPoint(this, heap, owner);
    if (inst != 0 && !(inst->mFlags & 1)) {
        inst->~TFHSubstNodeConstraintPoint();
        inst = 0;
    }
    return inst;
}

void TFHNodeConstraintPoint::CalcSize(u32* size, DataStream* stream) {
    TFHNode::CalcSize(size, stream);
    TFHReference::CalcSize(size, stream);
}
