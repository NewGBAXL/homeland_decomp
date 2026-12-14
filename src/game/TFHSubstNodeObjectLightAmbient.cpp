// main.dol 0x80047BB0-0x80047CBC: TFHSubstNodeObjectLightAmbient, the
// substance of an ambient light. GetId is its key function, so this unit
// holds its RTTI and vtable; the kept copy of its (weak) destructor is in
// TFHNodeObjectLightAmbient.cpp.
#include "game/main/TFHSubstNode.h"

// Applies an ambient light color (unk_80036870).
extern "C" void fn_800387AC(TFHColor* color, u8 kind);

int TFHSubstNodeObjectLightAmbient::Submit(TFHSubstNodeTransform* transform) {
    fn_800387AC(&mColor, mKind);
    return 0;
}

void TFHSubstNodeObjectLightAmbient::InitLightObj(GXLightObj* obj, TFHSubstNodeTransform* transform) {
    while (true) {}
}

u32 TFHSubstNodeObjectLightAmbient::GetId() {
    return mNode->mId;
}

void TFHSubstNodeObjectLightAmbient::Update() {}
