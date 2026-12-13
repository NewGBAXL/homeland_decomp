// SZoneCollectInfoArray (alone unk_10CF60, server unk_064034): a CellArray
// of eight zone collect infos (0x5C bytes each, in this unit's .bss) whose
// cells are also kept in an intrusive list (a pool of eight nodes). Adding
// allocates a cell and appends it; removing unlinks it and frees the cell.
// GameManagerCallA/B keep the names HostCall10D340.cpp calls them by.
// Names are placeholders.
// NONMATCHING: GameManagerCallB (99.9%): the found iterator and its copy
// for Erase take each other's stack slots.
#include "types.h"
#include "game/common.h"
#include "game/main/CellArray.h"
#include "game/ZonePools.h"

#define HANG() while (true) {}

extern "C" void* memset(void* dst, int c, u32 n);

// A zone's collect info (only the fields read here).
// A zone's collect info (only the fields read here); the server's has
// 0x24 more bytes before them.
#ifdef MODULE_SERVER
#define COLLECT_EXTRA 0x24
#else
#define COLLECT_EXTRA 0
#endif
class SZoneCollectInfo {
public:
    u8 unk0[0x34 + COLLECT_EXTRA];
    s8 mBusy;
    u8 unk35[0x58 - 0x35];
    s16 mMap;
    u8 unk5A[2];
};

struct CollectList;

// A list position: the list and a node (0: the end).
struct CollectIter {
    CollectIter() {}
    CollectIter(CollectList* list, CollectNode* node) {
        mList = list;
        mNode = node;
    }
    SZoneCollectInfo*& operator*() {
        if (mNode == 0) {
            HANG();
        }
        return mNode->mInfo;
    }
    void operator++() {
        if (mNode != 0) {
            mNode = mNode->mNext;
        }
    }

    CollectList* mList;
    CollectNode* mNode;
};

struct CollectList {
    CollectNode* AllocNode() {
        CollectNode* n = mNodes;
        for (int i = 0; i < 8; i++, n++) {
            if (n->mUsed == 0) {
                return n;
            }
        }
        return 0;
    }
    CollectIter Begin(u32 skip) {
        CollectNode* n = mHead;
        while (skip != 0 && n != 0) {
            skip--;
            if (n != 0) {
                n = n->mNext;
            }
        }
        return CollectIter(this, n);
    }
    CollectIter End() { return CollectIter(this, 0); }
    CollectIter Find(SZoneCollectInfo* info) {
        for (CollectIter it = CollectIter(this, mHead); it.mNode != 0; ++it) {
            if (*it == info) {
                return it;
            }
        }
        return CollectIter(0, 0);
    }
    void Insert(CollectIter pos, SZoneCollectInfo* info) {
        CollectNode** link = &mHead;
        while (true) {
            if (*link == pos.mNode) {
                CollectNode* n = AllocNode();
                if (n != 0) {
                    n->mUsed = 1;
                    n->mInfo = info;
                    n->mNext = *link;
                    *link = n;
                }
                return;
            }
            if (*link == 0) {
                return;
            }
            link = &(*link)->mNext;
        }
    }
    void Erase(CollectIter pos) {
        if (pos.mList == 0) {
            return;
        }
        CollectNode** link = &mHead;
        while (*link != 0) {
            if (*link == pos.mNode) {
                *link = pos.mNode->mNext;
                if (pos.mNode != 0) {
                    pos.mNode->mUsed = 0;
                    pos.mNode->mNext = 0;
                }
                return;
            }
            link = &(*link)->mNext;
        }
    }

    CollectNode* mHead;
    CollectNode mNodes[8];
};

// The cells and their list (CellArray_10BD68.cpp has the destructor).
struct SZoneCollectInfoArray {
    void Setup();
    u8 HasMap(s16 map);
    u8 AnyBusy();

    TCellArray<SZoneCollectInfo> mCells;
    CollectList mList;
};

// The cells and their used flags.
static u8 sCollectMemory[(sizeof(SZoneCollectInfo) * 8 + 3 & ~3) + 8];

void SZoneCollectInfoArray::Setup() {
    mCells.Init(sCollectMemory, sizeof(SZoneCollectInfo), 8, (int)"SZoneCollectInfoArray");
    mList.mHead = 0;
    memset(mList.mNodes, 0, sizeof(mList.mNodes));
}

// Adds a collect info; size is the cell size asked for.
void* GameManagerCallA(void* manager, void* size) {
    SZoneCollectInfoArray* self = (SZoneCollectInfoArray*)manager;
    SZoneCollectInfo* info = (SZoneCollectInfo*)self->mCells.Alloc((u32)size);
    if (info == 0) {
        HANG();
    }
    CollectIter end = self->mList.End();
    self->mList.Insert(end, info);
    return info;
}

// Removes a collect info.
void GameManagerCallB(void* manager, void* p) {
    SZoneCollectInfoArray* self = (SZoneCollectInfoArray*)manager;
    SZoneCollectInfo* info = (SZoneCollectInfo*)p;
    self->mList.Erase(self->mList.Find(info));
    self->mCells.Free(self->mCells.IndexOf(info));
}

u8 SZoneCollectInfoArray::HasMap(s16 map) {
    for (CollectIter it = mList.Begin(0); it.mNode != 0; ++it) {
        s16 m = (*it)->mMap;
        if (m == map) {
            return 1;
        }
    }
    return 0;
}

u8 SZoneCollectInfoArray::AnyBusy() {
    for (CollectIter it = mList.Begin(0); it.mNode != 0; ++it) {
        if ((*it)->mBusy != 0) {
            return 1;
        }
    }
    return 0;
}
