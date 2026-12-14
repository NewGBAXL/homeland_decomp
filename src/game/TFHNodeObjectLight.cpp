// main.dol 0x8003F408-0x8003F5BC: TFHNodeObjectLight, the base of the light
// nodes (type 3, one word). Load is its key function, so the unit owns its
// vtable; the weak destructor is kept in TFHModule.cpp.
#include "game/main/TFHNode.h"

TFHNodeObjectLight::TFHNodeObjectLight() {
    mType = 3;
}

void TFHNodeObjectLight::Load(DataStream* stream, u32* heap) {
    TFHNode::Load(stream, heap);
    stream->Read(&mColor, 4);
}

void TFHNodeObjectLight::CalcSize(u32* size, DataStream* stream) {
    TFHNode::CalcSize(size, stream);
    stream->Seek(4, 0);
}
