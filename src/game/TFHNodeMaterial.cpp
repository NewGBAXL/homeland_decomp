// main.dol 0x8003DAC4-0x8003DC40: TFHNodeMaterial::Load and CalcSize, the
// base of the material nodes. Load is the key function, so the unit owns
// the TFHNodeMaterial vtable; its weak destructor is kept in TFHModule.cpp.
#include "game/main/TFHNode.h"

void TFHNodeMaterial::Load(DataStream* stream, u32* heap) {
    TFHNode::Load(stream, heap);
    stream->Read(&mBlendMode, 4);
    mColor.r = 0xFF;
    mColor.g = 0xFF;
    mColor.b = 0xFF;
    mColor.a = 0xFF;
}

void TFHNodeMaterial::CalcSize(u32* size, DataStream* stream) {
    TFHNode::CalcSize(size, stream);
    stream->Seek(4, 0);
}
