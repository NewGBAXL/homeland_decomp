// main.dol 0x8003F5BC-0x8003F948: TFHNodeObjectLightAmbient's instance
// functions. Its TFHSubstNodeObjectLightAmbient is built inline, so the unit
// holds the kept weak vtables of TFHSubstNodeObject and
// TFHSubstNodeObjectLight.
#include "game/main/TFHSubstNodeReady.h"

void TFHNodeObjectLightAmbient::CalcInstanceSize(u32* heap) {
    *heap += sizeof(TFHSubstNodeObjectLightAmbient);
}

void* TFHNodeObjectLightAmbient::CreateInstance(u32* heap, TFHModelSubstance* owner) {
    TFHSubstNodeObjectLightAmbient* inst = new (heap) TFHSubstNodeObjectLightAmbient(this, heap, owner);
    if (inst != 0 && !(inst->mFlags & 1)) {
        inst->~TFHSubstNodeObjectLightAmbient();
        inst = 0;
    }
    return inst;
}
