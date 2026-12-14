// main.dol 0x80042580-0x80042738: TFHReference, a reference from one TFH
// object to another by (id, index), with its resolve, load and skip
// functions. TFH objects embed it (e.g. at +0xC in the constraint nodes).
#include "game/main/TFHFCurve.h"

TFHSubstNode* TFHReference::Resolve(TFHModelSubstance* model, u32 id) {
    if (mId != 0xFFFFFFFF && mId == id && mIndex < model->mCount) {
        return model->GetNode(mIndex);
    }
    return 0;
}

void TFHReference::Load(DataStream* stream, u32* heap) {
    stream->Read(&mId, 4);
    stream->Read(&mIndex, 4);
}

void TFHReference::CalcSize(u32* size, DataStream* stream) {
    stream->Seek(8, 0);
}
