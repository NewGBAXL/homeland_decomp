#ifndef AVETCP_VPTR_H
#define AVETCP_VPTR_H

#include "avetcp/avetcp.h"

typedef struct Slot {
    /* 0x00 */ s16 mUsed;
    /* 0x02 */ u8 unk2[0x9C - 0x2];
} Slot;

typedef struct SlotTable {
    /* 0x0 */ s16 mCount;
    /* 0x4 */ Slot* mSlots;
} SlotTable;


#endif
