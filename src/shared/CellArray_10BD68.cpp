// The zone manager's pool instantiations (alone unk_10BD68, server
// CellArray.cpp): TCellArray<T> for the zone moves, the passengers (an
// object list's nodes) and the passenger groups (the object lists), with
// their vtables and RTTI, the move list's node, and the passenger pool's
// setup, release and lookup. Names are placeholders.
// NONMATCHING (.data only; every function matches): the original lays out
// the three instantiations' RTTI and vtables as SZoneCollectInfo,
// SZonePassenger, SZonePassengerGroup, each with its type-name strings beside
// it. Ours emits them in the reverse order with the strings first, although
// this file already defines them in the original order. The server split
// also seems to start 0x40 bytes late (its strings sit in the unit before).
#include "types.h"
#include "game/common.h"
#include "game/ZonePools.h"

#ifdef MODULE_SERVER
#define PLAYER_MAX 0x23
#else
#define PLAYER_MAX 0x12
#endif

extern "C" void* fn_80019178(CellArray* array, int index); // CellArray::Get

struct CollectList {
    CollectNode* mHead;
    CollectNode mNodes[8];
};
// The zone moves' array: the cells and their list (members, so it has no
// vtable of its own; its destructor ends with the cells').
struct SZoneCollectInfoArray {
    ~SZoneCollectInfoArray();

    TCellArray<SZoneCollectInfo> mCells;
    CollectList mList;
};

SZoneCollectInfoArray::~SZoneCollectInfoArray() {}

CollectNode::~CollectNode() {
    mUsed = 0;
    mNext = 0;
}

CollectNode::CollectNode() {
    mUsed = 0;
}

SZonePassengerArray::~SZonePassengerArray() {}

SZonePassengerGroupArray::~SZonePassengerGroupArray() {}

void SZonePassengerArray::Setup() {
    mCells.Create(2, 0x28, PLAYER_MAX, (int)"SZonePassengerArray");
}

void SZonePassengerArray::Release() {
    ((CellArray*)&mCells)->Release();
}

SZonePassenger* SZonePassengerArray::Find(void* object) {
    for (int i = 0; i < mCells.mCount; i++) {
        void** cell = (void**)fn_80019178(&mCells, i);
        if (cell != 0 && *cell == object) {
            return (SZonePassenger*)cell;
        }
    }
    return 0;
}
