#ifndef GAME_MAIN_TFHSUBSTNODEUPDATED_H
#define GAME_MAIN_TFHSUBSTNODEUPDATED_H

#include "game/main/TFHSubstNode.h"

// The "updated this frame" flag (cleared by Vfunc20), a one-byte object in
// .sdata2 like the ready flag (see TFHSubstNodeReady.h). The kept copy is
// the first one (TFHSubstNodeObjectPolygon.cpp), so only the units that set it include this.
inline void TFHSubstNode::SetUpdated() {
    static const u8 updated = 2;
    mFlags |= updated;
}

#endif
