// main.dol 0x8003AC5C-0x8003B73C: TFHModule, the node list of a model file:
// Load is the node factory (one TFHNode subclass per type id, constructed in
// the load heap) and CalcSize sizes the heap for it. Also TFHNodeObject's
// and TFHNodeConstraint's Load (their key functions, so the unit owns their
// vtables) and the kept weak destructors of the node bases.
#include "game/main/TFHNode.h"

TFHModule::~TFHModule() {
    if (mNodes != 0) {
        for (u32 i = 0; i < mCount; i++) {
            if (mNodes[i] != 0) {
                mNodes[i]->~TFHNode();
            }
        }
    }
}

#define NEW_NODE(id, cls)            \
    case id:                         \
        node = new (heap) cls;       \
        break;

void TFHModule::Load(DataStream* stream, u32* heap) {
    stream->Read(&mId, 4);
    stream->Read(&mCount, 4);
    mNodes = (TFHNode**)*heap;
    *heap += (mCount * sizeof(TFHNode*) + 3) & ~3;
    for (u32 i = 0; i < mCount; i++) {
        u32 type;
        TFHNode* node = 0;
        stream->Read(&type, 4);
        switch (type) {
            NEW_NODE(0, TFHNodeTransform)
            NEW_NODE(1, TFHNodeTransformJoint)
            NEW_NODE(2, TFHNodeConstraintAim)
            NEW_NODE(3, TFHNodeConstraintOrient)
            NEW_NODE(4, TFHNodeConstraintPoint)
            NEW_NODE(5, TFHNodeConstraintScale)
            NEW_NODE(6, TFHNodeConstraintChild)
            NEW_NODE(7, TFHNodeObjectCamera)
            NEW_NODE(8, TFHNodeObjectLightAmbient)
            NEW_NODE(9, TFHNodeObjectLightPoint)
            NEW_NODE(10, TFHNodeObjectPolygon)
            NEW_NODE(11, TFHNodeMaterialStandard)
            NEW_NODE(12, TFHNodeMaterialEx)
            NEW_NODE(13, TFHNodeTexture)
            NEW_NODE(14, TFHNodeAnimation)
        }
        mNodes[i] = node;
        node->Load(stream, heap);
    }
}

#define NODE_SIZE(id, cls)                 \
    case id:                               \
        *size += sizeof(cls);              \
        cls::CalcSize(size, stream);       \
        break;

void TFHModule::CalcSize(u32* size, DataStream* stream) {
    u32 count = 0;
    stream->Seek(4, 0);
    stream->Read(&count, 4);
    *size += (count * sizeof(TFHNode*) + 3) & ~3;
    for (u32 i = 0; i < count; i++) {
        u32 type;
        stream->Read(&type, 4);
        switch (type) {
            NODE_SIZE(0, TFHNodeTransform)
            NODE_SIZE(1, TFHNodeTransformJoint)
            NODE_SIZE(2, TFHNodeConstraintAim)
            NODE_SIZE(3, TFHNodeConstraintOrient)
            NODE_SIZE(4, TFHNodeConstraintPoint)
            NODE_SIZE(5, TFHNodeConstraintScale)
            NODE_SIZE(6, TFHNodeConstraintChild)
            NODE_SIZE(7, TFHNodeObjectCamera)
            NODE_SIZE(8, TFHNodeObjectLightAmbient)
            NODE_SIZE(9, TFHNodeObjectLightPoint)
            NODE_SIZE(10, TFHNodeObjectPolygon)
            NODE_SIZE(11, TFHNodeMaterialStandard)
            NODE_SIZE(12, TFHNodeMaterialEx)
            NODE_SIZE(13, TFHNodeTexture)
            NODE_SIZE(14, TFHNodeAnimation)
        }
    }
    if (size[1] > 0xAD000000) {
        while (true) {}
    }
}

void TFHNodeObject::Load(DataStream* stream, u32* heap) {
    TFHNode::Load(stream, heap);
}
