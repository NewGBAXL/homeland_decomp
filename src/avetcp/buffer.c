/* AVE-TCP: the buffer allocator, a buddy system over one pool. Blocks are
 * multiples of 32 bytes with a 32-byte header; a level's size is
 * sBlockUnits[level] units, and a block of level l splits into levels l-1
 * and l-2. Six free lists (levels 0-5); the pool starts as level-5 blocks.
 * */
#include "types.h"

int OSDisableInterrupts(void);
int OSRestoreInterrupts(int level);

typedef struct Block {
    /* 0x00 */ s32 mUsed;
    /* 0x04 */ u32 mSize;    /* the size asked for */
    /* 0x08 */ s32 mLevel;
    /* 0x0C */ s32 mSplits;  /* how often this block was split (it's a left half) */
    /* 0x10 */ struct Block* mPrev;
    /* 0x14 */ struct Block* mNext;
    /* 0x18 */ void* mData;
} Block;

typedef struct FreeList {
    Block* mHead;
    Block* mTail;
    u32 unk8;
} FreeList;

typedef struct PoolConfig {
    u8 unk0[0x1C];
    u16 mBlocks; /* level-5 blocks wanted */
} PoolConfig;

#define sFree AvailList
#define sBlockUnits BufSize

#define LIST_REMOVE(b, list)                      \
    {                                             \
        s32 li = (list);                          \
        if ((b)->mPrev) {                         \
            (b)->mPrev->mNext = (b)->mNext;       \
        } else {                                  \
            sFree[li].mHead = (b)->mNext;         \
        }                                         \
        if ((b)->mNext) {                         \
            (b)->mNext->mPrev = (b)->mPrev;       \
        } else {                                  \
            sFree[li].mTail = (b)->mPrev;         \
        }                                         \
    }

#define LIST_APPEND(b, list)                      \
    {                                             \
        s32 li = (list);                          \
        (b)->mNext = 0;                           \
        if (sFree[li].mTail) {                    \
            sFree[li].mTail->mNext = (b);         \
            (b)->mPrev = sFree[li].mTail;         \
        } else {                                  \
            sFree[li].mHead = (b);                \
            (b)->mPrev = 0;                       \
        }                                         \
        sFree[li].mTail = (b);                    \
    }

void div_buffer(Block* b, Block** left, Block** right); static FreeList AvailList[6]; /* by level */
static u32 BlockNum; /* the pool's size in units */
static u8* PacketBuffer; /* the pool */
static u8 BufSize[6] = {3, 8, 0xB, 0x13, 0x1E, 0x31}; /* each level's size in 32-byte units */

/* splits a block */

s32 AT_CheckGCBufferParam(PoolConfig* cfg) {
    u32 n = cfg->mBlocks * sBlockUnits[5];

    if (n < 0x31 || n > 0x3100) {
        return -1;
    }
    return 0;
}



u32 AT_GetGCBufferBuffSize(PoolConfig* cfg) {
    return ((cfg->mBlocks * sBlockUnits[5]) << 5) + 0x20;
}



u8* AT_SetGCBufferBuff(PoolConfig* cfg, u32 base, u32 end) {
    u32 n = cfg->mBlocks * sBlockUnits[5];
    u8* p;

    if (n < 0x31 || n > 0x3100) {
        return 0;
    }
    p = (u8*)((base & ~0x1F) + 0x20);
    if ((u32)p > end) {
        return 0;
    }
    PacketBuffer = p;
    p += n << 5;
    if ((u32)p > end) {
        PacketBuffer = 0;
        return 0;
    }
    BlockNum = n;
    return p;
}


/* The list macros on a free-list base held in a local. */
#define FL_REMOVE(fl, b, list)                    \
    {                                             \
        s32 li = (list);                          \
        if ((b)->mPrev) {                         \
            (b)->mPrev->mNext = (b)->mNext;       \
        } else {                                  \
            (fl)[li].mHead = (b)->mNext;          \
        }                                         \
        if ((b)->mNext) {                         \
            (b)->mNext->mPrev = (b)->mPrev;       \
        } else {                                  \
            (fl)[li].mTail = (b)->mPrev;          \
        }                                         \
    }

#define FL_APPEND(fl, b, list)                    \
    {                                             \
        s32 li = (list);                          \
        (b)->mNext = 0;                           \
        if ((fl)[li].mTail) {                     \
            (fl)[li].mTail->mNext = (b);          \
            (b)->mPrev = (fl)[li].mTail;          \
        } else {                                  \
            (fl)[li].mHead = (b);                 \
            (b)->mPrev = 0;                       \
        }                                         \
        (fl)[li].mTail = (b);                     \
    }


void AT_GC_FreeBuffer(void* data) {
    FreeList* fl = sFree;
    int level = OSDisableInterrupts();
    Block* b = (Block*)((u8*)data - 0x20);
    Block* buddy;
    s32 unused[4]; /* the original left these: they size the frame */

    for (;;) {
        if (b->mLevel == 5) {
            FL_APPEND(fl, b, b->mLevel);
            b->mUsed = 0;
            b->mSize = 0;
            OSRestoreInterrupts(level);
            return;
        }
        if (b->mSplits != 0) {
            buddy = (Block*)((u8*)b + (sBlockUnits[b->mLevel] << 5));
            if (buddy->mUsed != 0 || buddy->mLevel != b->mLevel - 1) {
                break;
            }
            FL_REMOVE(fl, buddy, buddy->mLevel);
            buddy->mUsed = 1;
            b->mLevel++;
            b->mSplits--;
        } else {
            buddy = (Block*)((u8*)b - (sBlockUnits[b->mLevel + 1] << 5));
            if (buddy->mUsed != 0 || buddy->mLevel != b->mLevel + 1) {
                break;
            }
            FL_REMOVE(fl, buddy, buddy->mLevel);
            buddy->mUsed = 1;
            b = buddy;
            b->mLevel++;
            b->mSplits--;
        }
    }
    FL_APPEND(fl, b, b->mLevel);
    b->mUsed = 0;
    b->mSize = 0;
    OSRestoreInterrupts(level);
}



void* AT_GC_AllocBuffer(u32 size) {
    Block* left;
    FreeList* fl = sFree;
    s32 i;
    Block* right;
    s32 l;
    Block* found = 0;
    Block* b;
    int level;

    if (size > 0x600) {
        return 0;
    }
    level = OSDisableInterrupts();
    for (i = 0; i < 6; i++) {
        if (size <= (u32)((sBlockUnits[i] - 1) << 5)) {
            break;
        }
    }
    l = i;
    if (fl[l].mHead) {
        found = fl[l].mHead;
    } else {
        for (i = l + 1; i < 6; i++) {
            if (fl[i].mHead) {
                b = fl[i].mHead;
                break;
            }
        }
        if (i < 6) {
            if (i == 1) {
                found = b;
            } else {
                for (;;) {
                    div_buffer(b, &left, &right);
                    if (!left || !right) {
                        break;
                    }
                    if (right->mLevel == l) {
                        found = right;
                        break;
                    }
                    if (left->mLevel == l) {
                        found = left;
                        break;
                    }
                    if (right->mLevel != 1) {
                        b = right;
                    } else {
                        b = left;
                    }
                }
            }
        }
    }
    if (found) {
        FL_REMOVE(fl, found, found->mLevel);
        found->mUsed = 1;
        found->mSize = size;
        OSRestoreInterrupts(level);
        return found->mData;
    }
    OSRestoreInterrupts(level);
    return 0;
}



Block* AT_GC_SeekBufstr(void* data) {
    return (Block*)((u8*)data - 0x20);
}



void AT_GC_BufferTerm(void) {
}



s32 AT_GC_BufferInit(void) {
    u32 i;
    u32 off;
    Block* b;
    FreeList* list = sFree;
    u32 step;
    u32 bytes;

    if (PacketBuffer == 0 || BlockNum == 0) {
        return -1;
    }
    for (i = 0; i < 6; i++) {
        list[i].mHead = 0;
        list[i].mTail = 0;
    }
    off = 0;
    step = sBlockUnits[5];
    bytes = step << 5;
    for (i = 0; i < BlockNum; i += step) {
        b = (Block*)(PacketBuffer + off);
        b->mLevel = 5;
        b->mSplits = 0;
        b->mData = PacketBuffer + ((i + 1) << 5);
        FL_APPEND(list, b, b->mLevel);
        off += bytes;
        b->mUsed = 0;
        b->mSize = 0;
    }
    return 0;
}



void div_buffer(Block* b, Block** left, Block** right) {
    FreeList* fl = sFree;
    s32 l = b->mLevel;
    Block* r;

    if (l < 2) {
        *left = 0;
        *right = 0;
        return;
    }
    FL_REMOVE(fl, b, l);
    b->mUsed = 1;
    b->mLevel = l - 1;
    b->mSplits++;
    FL_APPEND(fl, b, b->mLevel);
    b->mUsed = 0;
    b->mSize = 0;
    *left = b;
    r = (Block*)((u8*)b + (sBlockUnits[l - 1] << 5));
    r->mData = (u8*)r + 0x20;
    r->mLevel = l - 2;
    r->mSplits = 0;
    FL_APPEND(fl, r, r->mLevel);
    r->mUsed = 0;
    r->mSize = 0;
    *right = r;
}
