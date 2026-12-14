#ifndef AVETCP_DL_H
#define AVETCP_DL_H

#include "avetcp/avetcp.h"

typedef s32 (*IfOp)();

/* A driver's operations (0x2C bytes, copied in when an interface is added). */
typedef struct IfOps {
    /* 0x00 */ IfOp mOp8;
    /* 0x04 */ IfOp mOpC;
    /* 0x08 */ IfOp mOp10;
    /* 0x0C */ IfOp mMtu;
    /* 0x10 */ IfOp mOp18;
    /* 0x14 */ IfOp mOp1C;
    /* 0x18 */ IfOp mOp20;
    /* 0x1C */ IfOp mOp24;
    /* 0x20 */ IfOp mOutput;
    /* 0x24 */ IfOp mOp2C;
    /* 0x28 */ IfOp mOp30;
} IfOps;

typedef struct IfEntry {
    /* 0x00 */ s16 mUsed;
    /* 0x02 */ s16 mFlags;
    /* 0x04 */ s16 mMtu; /* 0: the driver's */
    /* 0x06 */ u8 unk6[2];
    /* 0x08 */ IfOps mOps;
} IfEntry;

typedef struct IfTable {
    /* 0x0 */ s16 mCount;
    /* 0x4 */ IfEntry* mEntries;
} IfTable;


#endif
