#ifndef GAME_MAIN_TFHSUBSTNODEREADY_H
#define GAME_MAIN_TFHSUBSTNODEREADY_H

#include "game/main/TFHSubstNode.h"

// The "set up successfully" flag is a real one-byte object in .sdata2, so
// mwcc reloads it every time. As a static local of an inline function it is
// weak and emitted in every TU that sees this definition, even unused; the
// kept copy is the first one (TFHNodeObjectLightAmbient.cpp), so only the units that build a
// TFHSubstNode inline include this header.
inline void TFHSubstNode::SetReady() {
    static const u8 ready = 1;
    mFlags |= ready;
}

#endif
