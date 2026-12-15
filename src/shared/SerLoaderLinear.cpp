// The zone disc loader (alone unk_107200; server SerLoaderLinear.cpp, the
// original file name). Zones to load wait in a queue of three; the first
// one's files are read from the disc one by one (the header, the first
// file, and then each further file through a table of loader methods of
// the zone's map), and when all are in the zone is told. SerLoaderLinear
// (a loader over a block in memory) is defined inline; the server keeps its
// weak destructor and Tell here, alone's copies went to
// AppearanceCCreature. Names are placeholders.
// NONMATCHING: ZoneLoad (90%): the original's queue iterator lives in
// memory without the copy ours makes; OnZoneHeader (92%): register
// allocation in the copies.
#include "types.h"
#include "game/common.h"
#include "game/main/CellArray.h"
#include "game/main/SerLoader.h"
#include "game/SCreature.h"
#include "game/Camera.h"

#define HANG() while (true) {}

#ifdef MODULE_SERVER
#define ZONE_QUEUE_MAX 0x24
// The server's SZone has 0x44 more bytes before its map fields and 0x40
// before its name.
#define ZONE_MAP_DELTA 0x44
#define ZONE_NAME_DELTA 0x40
#else
#define ZONE_QUEUE_MAX 3
#define ZONE_MAP_DELTA 0
#define ZONE_NAME_DELTA 0
#endif

// Reads from a block of memory.
class SerLoaderLinear : public SerLoaderBuffered {
public:
    SerLoaderLinear(void* data, u32 size) : SerLoaderBuffered(size, 0) {
        mData = (u8*)data;
        mBuffer = (u8*)data;
    }
    virtual ~SerLoaderLinear() {}
    virtual u32 Tell() {
        return mPos;
    }

    /* 0x14 */ u8* mData;
};

// A zone's files in main.dol's table (0x1C bytes each).
struct ZoneFiles {
    u16 mFirst;
    u16 mCount;
    u8 unk4[0x18];
};

typedef void (*DiscCallback)(int a, int b, void* data);

extern "C" {
void fn_800232C8(void);
u8 fn_80023CDC(void);                                         // the disc is free
void fn_80023414(int file, int a, DiscCallback done, int b); // reads a file
u32 fn_80023394(void);                                        // the size read
void* fn_80019178(CellArray* array, int index);               // CellArray::Get
}
extern CellArray sZones;
extern ZoneFiles lbl_800E2EF8[];
extern s32 lbl_804D6DA4; // nonzero: two players
extern s8 lbl_804D78C3;  // set while nothing is loading

#ifdef MODULE_SERVER
extern "C" void fn_4_12E54(void* p, int a, void* b);
extern "C" void LoadScript__5SZoneFPUc(SZone* zone, void* data);
#define ZoneReadName fn_4_12E54
#define ZoneReadFile1 LoadScript__5SZoneFPUc
#else
extern "C" void fn_2_18E2C(void* p, int a, void* b);
extern "C" void LoadScript__5SZoneFPUc(SZone* zone, void* data);
#define ZoneReadName fn_2_18E2C
#define ZoneReadFile1 LoadScript__5SZoneFPUc
#endif

// Unreferenced file statics (as in SaveLoad14A8CC).
static u32 sRed = 0xA40025FF;
static u32 sYellow = 0xFFD63FFF;
static u32 sGreen = 0x67CC67FF;
static u8 sUnkC = 1;
static f64 sUnk10 = 3.0;
static f64 sUnk18 = 0.5;

// A ring of zone indices.
struct ZoneQueue {
    ZoneQueue() {
        mHead = 0;
        mCount = 0;
    }

    struct ZoneQueueIter Begin();

    u8 mItems[ZONE_QUEUE_MAX];
    u32 mHead;
    int mCount;
};

struct ZoneQueueIter {
    u8& operator*() {
        if (mIndex >= mQueue->mCount) {
            HANG();
        }
        u32 i = mQueue->mHead + mIndex;
        if (i >= ZONE_QUEUE_MAX) {
            i -= ZONE_QUEUE_MAX;
        }
        return mQueue->mItems[i];
    }
    void operator++() {
        if (mIndex < mQueue->mCount) {
            mIndex++;
        }
    }

    ZoneQueue* mQueue;
    int mIndex;
};

inline ZoneQueueIter ZoneQueue::Begin() {
    ZoneQueueIter it;
    it.mQueue = this;
    it.mIndex = 0;
    return it;
}

static ZoneQueue sQueue;
static int sState; // 1: a zone waits, 2: loading
static u16 sLoaded;
static u16 sTotal;
static SZone* sZone;

static void (CameraField::*sFileLoaders[4])(SerLoader*, int) = {
    &CameraField::LoadFile3,
    &CameraField::LoadFile4,
    &CameraField::LoadFile5,
    &CameraField::LoadFile6,
};

void FileLoaded();
void StartZoneLoad();

void ResetZoneLoader() {
    sState = 0;
    sQueue.mHead = 0;
    sQueue.mCount = 0;
    sLoaded = 0;
    sTotal = 0;
    sZone = 0;
}

static inline int QueueFind(ZoneQueue* q, u8 id) {
    int pos = 0;
    for (ZoneQueueIter it = q->Begin(); it.mIndex < it.mQueue->mCount; ++it, pos++) {
        if (*it == id) {
            return pos;
        }
    }
    return -1;
}

void ZoneLoad(SZone* zone) {
    if ((u32)sQueue.mCount >= ZONE_QUEUE_MAX) {
        HANG();
    }
    u8 id = sZones.IndexOf(zone);
    if (QueueFind(&sQueue, id) != -1) {
        HANG();
    }
    if ((u32)sQueue.mCount < ZONE_QUEUE_MAX) {
        u32 i = sQueue.mHead + sQueue.mCount;
        if (i >= ZONE_QUEUE_MAX) {
            i -= ZONE_QUEUE_MAX;
        }
        sQueue.mItems[i] = id;
        sQueue.mCount++;
    }
    lbl_804D78C3 = 0;
    if (sQueue.mCount == 1) {
        if (sState != 0) {
            HANG();
        }
        sState = 1;
    }
}

void UpdateZoneLoader() {
    if (sQueue.mCount != 0) {
        switch (sState) {
        case 0:
            break;
        case 1:
            if (fn_80023CDC()) {
                StartZoneLoad();
            }
            break;
        case 2:
            break;
        }
    }
}

void FileLoaded() {
    u16 n = ++sLoaded;
    if (n >= sTotal) {
        if (sZone == 0) {
            HANG();
        }
        sZone->OnDiscLoaded();
        ZoneQueue* q = &sQueue;
        if (q->mCount > 0) {
            q->mCount--;
            if (++q->mHead >= ZONE_QUEUE_MAX) {
                q->mHead = 0;
            }
        }
        sZone = 0;
        sLoaded = 0;
        sTotal = 0;
        if (q->mCount > 0) {
            sState = 1;
        } else {
            sState = 0;
            lbl_804D78C3 = 1;
        }
    }
}

int ZoneLoaderIdle() {
    return sQueue.mCount == 0 ? 1 : 0;
}

void OnZoneHeader(int a, int b, void* data);
void OnZoneFile1(int a, int b, void* data);
void OnZoneFile(int a, int b, void* data);
void OnZoneFileSkipped(int a, int b, void* data);

void StartZoneLoad() {
    fn_800232C8();
    sZone = (SZone*)fn_80019178(&sZones, (s8)sQueue.mItems[sQueue.mHead]);
    int map = *(int*)((u8*)sZone + 0xC0 + ZONE_MAP_DELTA);
    if (map == -1) {
        HANG();
    }
    sLoaded = 0;
    ZoneFiles* files = &lbl_800E2EF8[map];
    sTotal = files->mCount;
    for (int i = 0; i < sTotal; i++) {
        switch (i) {
        case 0:
            fn_80023414(files->mFirst + i, 0, OnZoneHeader, 3);
            break;
        case 1:
            if (lbl_804D6DA4 == 0) {
                fn_80023414(files->mFirst + i, 0, OnZoneFile1, 3);
            } else {
                fn_80023414(files->mFirst + i, 0, OnZoneFileSkipped, 3);
            }
            break;
        case 2:
            if (lbl_804D6DA4 == 1) {
                fn_80023414(files->mFirst + i, 0, OnZoneFile1, 3);
            } else {
                fn_80023414(files->mFirst + i, 0, OnZoneFileSkipped, 3);
            }
            break;
        default:
            fn_80023414(files->mFirst + i, 0, OnZoneFile, 3);
            break;
        }
    }
    sState = 2;
}

// A zone file's header (only the fields read here).
struct ZoneHeader {
    u8 mName[0xC];
    u8 unkC[4];
    Color mColors[4];
    u8 unk20[9];
    u8 mNameKind;
    u8 unk2A[2];
    u8 mNameData[0x38];
    u32 m64;
};

// The zone fields the header fills.
struct ZoneHeaderView {
    u8 unk0[0x23D + ZONE_NAME_DELTA];
    u8 mName[0xC];
    u8 unk249[0x50E - 0x249];
    Color mColors[4];
    Color mBaseColors[4];
    u8 unk52E[0x539 - 0x52E];
    u8 mFlag539;
};
#define ZONE_VIEW ((ZoneHeaderView*)sZone)

// The zone header: its name, its four palettes and a flag.
void OnZoneHeader(int a, int b, void* data) {
    ZoneHeader* hdr = (ZoneHeader*)data;
    u8* src = hdr->mName;
    for (int i = 0; i < 0xC; i++) {
        ZONE_VIEW->mName[i] = *src++;
    }
    ZoneReadName((u8*)sZone + 0xCC + ZONE_MAP_DELTA, hdr->mNameKind, hdr->mNameData);
    Color c0 = hdr->mColors[0];
    ZONE_VIEW->mBaseColors[0] = c0;
    ZONE_VIEW->mColors[0] = ZONE_VIEW->mBaseColors[0];
    Color c1 = hdr->mColors[1];
    ZONE_VIEW->mBaseColors[1] = c1;
    ZONE_VIEW->mColors[1] = ZONE_VIEW->mBaseColors[1];
    Color c2 = hdr->mColors[2];
    ZONE_VIEW->mBaseColors[2] = c2;
    ZONE_VIEW->mColors[2] = ZONE_VIEW->mBaseColors[2];
    Color c3 = hdr->mColors[3];
    ZONE_VIEW->mBaseColors[3] = c3;
    ZONE_VIEW->mColors[3] = ZONE_VIEW->mBaseColors[3];
    if (hdr->m64 != 0xFFFFFFFF) { // -1: none
        ZONE_VIEW->mFlag539 = 1;
    }
    fn_80018378(data);
    FileLoaded();
}

void OnZoneFile1(int a, int b, void* data) {
    ZoneReadFile1(sZone, data);
    fn_80018378(data);
    FileLoaded();
}

void OnZoneFile(int a, int b, void* data) {
    SerLoaderLinear loader(data, fn_80023394());
    CameraField* map = (CameraField*)((u8*)sZone + 0xC4 + ZONE_MAP_DELTA);
    (map->*sFileLoaders[sLoaded - 3])(&loader, 3);
    fn_80018378(data);
    FileLoaded();
}

void OnZoneFileSkipped(int a, int b, void* data) {
    fn_80018378(data);
    FileLoaded();
}
