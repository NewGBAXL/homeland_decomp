// main.dol 0x8003CFC4-0x8003D284: TFHNodeConstraintChild, the child constraint node: a reference to
// the object it constrains to, and the factory of its TFHSubstNodeConstraintChild.
#include "game/main/TFHSubstNode.h"

void TFHNodeConstraintChild::Load(DataStream* stream, u32* heap) {
    TFHNode::Load(stream, heap);
    mTarget.Load(stream, heap);
}

void TFHNodeConstraintChild::CalcInstanceSize(u32* heap) {
    *heap += sizeof(TFHSubstNodeConstraintChild);
}

void* TFHNodeConstraintChild::CreateInstance(u32* heap, TFHModelSubstance* owner) {
    TFHSubstNodeConstraintChild* inst = new (heap) TFHSubstNodeConstraintChild(this, heap, owner);
    if (inst != 0 && !(inst->mFlags & 1)) {
        inst->~TFHSubstNodeConstraintChild();
        inst = 0;
    }
    return inst;
}

void TFHNodeConstraintChild::CalcSize(u32* size, DataStream* stream) {
    TFHNode::CalcSize(size, stream);
    TFHReference::CalcSize(size, stream);
}
