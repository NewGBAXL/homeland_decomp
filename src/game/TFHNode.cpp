// main.dol 0x8003B73C-0x8003B87C: TFHNode::Load and CalcSize, which read and
// skip the node id. Load is TFHNode's key function, so this unit owns the
// TFHNode vtable and RTTI; the inline destructor it emits is a weak copy of
// the one at 0x8003AD14 (TFHModule.cpp) and is dropped at link.
#include "game/main/TFHNode.h"

void TFHNode::Load(DataStream* stream, u32* heap) {
    stream->Read(&mId, 4);
}

void TFHNode::CalcSize(u32* size, DataStream* stream) {
    stream->Seek(4, 0);
}
