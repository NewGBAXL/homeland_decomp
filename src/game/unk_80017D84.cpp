// main.dol 0x80017D84-0x80018648: the game heaps. Six OS heaps carved from
// the arena (5 shares heap 4's handle; its blocks are tracked and capped at
// 3 MiB), operator new/delete, and placement allocation. The REL sources
// call fn_800182A8 (allocate) and fn_80018378 (free) by address, and
// DiscLoad.cpp sets lbl_804D73E1; other names are guesses.

typedef int OSHeapHandle;

extern "C" {
void* OSGetArenaLo(void);
void* OSGetArenaHi(void);
void OSSetArenaLo(void* addr);
void* OSInitAlloc(void* lo, void* hi, int maxHeaps);
OSHeapHandle OSCreateHeap(void* start, void* end);
void OSDestroyHeap(OSHeapHandle heap);
OSHeapHandle OSSetCurrentHeap(OSHeapHandle heap);
void* OSAllocFromHeap(OSHeapHandle heap, u32 size);
void* OSAllocFromHeapTail(OSHeapHandle heap, u32 size);
void OSFreeToHeap(OSHeapHandle heap, void* ptr);
long OSReferentCellSize(void* ptr);

void* fn_80017D84(void);
void* fn_80017DDC(u32 size, void* buffer, u32 bufferSize);
void fn_80017E38(void* p);
void fn_80017E58(void);
u8 fn_80017F44(void);
void fn_80017F5C(int layout);
int fn_80018048(int heap, u32 size);
int fn_8001818C(int heap, u8 clearTable);
u8 fn_80018224(void* p, int heap);
void* fn_800182A8(int heap, u32 size);
void fn_80018378(void* p);
void fn_80018438(void);
void fn_80018460(void* p);
void fn_800184C0(void* p);
bool fn_80018544(void* p);
}

#define HEAP_COUNT 6
#define TRACKED_HEAP 5
#define TABLE_SIZE 4000
#define ARENA_END 0x81800000

// The bss block is addressed from one base; the words before the handles
// are not referenced.
static u8 sUnused[0x24];
static OSHeapHandle sHeaps[HEAP_COUNT];
static u32 sHeapLo[HEAP_COUNT];
static u32 sHeapHi[HEAP_COUNT];
static void* sTracked[TABLE_SIZE]; // the blocks of heap 5
static s8 sInitialized;
s8 lbl_804D73E1; // allocate from the tail of the heap
static s8 sBusy;
static s32 sTrackedSize;

// Allocation failed.
extern "C" void* fn_80017D84(void) {
    fn_80017E58();
    while (true) {
    }
}

void* operator new(unsigned long size, int heap) {
    fn_80017E58();
    return fn_800182A8(heap, size);
}

// Placement allocation into a caller's buffer.
extern "C" void* fn_80017DDC(u32 size, void* buffer, u32 bufferSize) {
    if (buffer) {
        if (size > bufferSize) {
            while (true) {
            }
        }
        return buffer;
    }
    return fn_80017D84();
}

void operator delete(void* p) {
    fn_80018378(p);
}

extern "C" void fn_80017E38(void* p) {
    fn_80018378(p);
}

extern "C" void fn_80017E58(void) {
    if (!sInitialized) {
        for (int i = 0; i < HEAP_COUNT; i++) {
            sHeaps[i] = -1;
            sHeapLo[i] = 0;
            sHeapHi[i] = 0;
        }
        fn_80018438();
        void* lo = OSGetArenaLo();
        void* hi = OSGetArenaHi();
        if ((u32)hi > ARENA_END) {
            hi = (void*)ARENA_END;
        }
        OSSetArenaLo(OSInitAlloc(lo, hi, HEAP_COUNT));
        fn_80018048(0, 0x100);
        fn_80018048(1, 0xA0000);
        fn_80018048(2, 0xE10000);
        fn_80018048(3, 0x64000);
        fn_80018048(4, 0xFFFFFFFF);
        sInitialized = 1;
    }
}

extern "C" u8 fn_80017F44(void) {
    return sBusy != 0;
}

// Re-lays out heaps 2-4.
extern "C" void fn_80017F5C(int layout) {
    switch (layout) {
    case 0x3C0F:
        fn_80018048(2, 0x120000);
        fn_80018048(3, 0);
        fn_80018048(4, 0xFFFFFFFF);
        break;
    case 0x3C10:
        fn_80018048(2, 0xE10000);
        fn_80018048(3, 0x64000);
        fn_80018048(4, 0xFFFFFFFF);
        break;
    case 0x3C11:
        fn_80018048(2, 0xD80000);
        fn_80018048(3, 0);
        fn_80018048(4, 0xFFFFFFFF);
        break;
    case 0x3C12:
        fn_80018048(2, 0x1080000);
        fn_80018048(3, 0xFFFFFFFF);
        fn_80018048(4, 0);
        break;
    default:
        while (true) {
        }
    }
}

// Creates the heap from the arena (size 0xFFFFFFFF: all of it).
extern "C" int fn_80018048(int heap, u32 size) {
    if (sHeaps[heap] != -1) {
        return 0;
    }
    if (size == 0) {
        sHeaps[heap] = -1;
        sHeapLo[heap] = 0;
        sHeapHi[heap] = 0;
        return 0;
    }
    u32 lo = (u32)OSGetArenaLo();
    u32 hi = (u32)OSGetArenaHi();
    if (hi > ARENA_END) {
        hi = ARENA_END;
    }
    lo = (lo + 31) & ~31;
    hi = hi & ~31;
    if (lo >= hi) {
        while (true) {
        }
    }
    if (size == 0xFFFFFFFF) {
        size = hi - lo;
    } else if (size >= hi - lo) {
        size = hi - lo;
    }
    size = (lo + size) & ~31;
    sHeaps[heap] = OSCreateHeap((void*)lo, (void*)size);
    sHeapLo[heap] = lo;
    sHeapHi[heap] = size;
    if (sHeaps[heap] == -1) {
        while (true) {
        }
    }
    OSSetCurrentHeap(sHeaps[heap]);
    OSSetArenaLo((void*)size);
    if (heap == 4) {
        sHeaps[5] = sHeaps[4];
    }
    lbl_804D73E1 = 0;
    sBusy = 0;
    return 1;
}

// Destroys the heap, which must be the last one carved from the arena.
extern "C" int fn_8001818C(int heap, u8 clearTable) {
    if (sHeaps[heap] == -1) {
        return 0;
    }
    if (clearTable) {
        fn_80018438();
    }
    if (sHeapHi[heap] == (u32)OSGetArenaLo()) {
        OSDestroyHeap(sHeaps[heap]);
        sHeaps[heap] = -1;
        OSSetArenaLo((void*)sHeapLo[heap]);
    } else {
        while (true) {
        }
    }
    return 1;
}

// Whether p belongs to the heap.
extern "C" u8 fn_80018224(void* p, int heap) {
    if (fn_80018544(p)) {
        return heap == TRACKED_HEAP;
    }
    u8 in = 0;
    if (sHeapLo[heap] <= (u32)p && (u32)p < sHeapHi[heap]) {
        in = 1;
    }
    return in;
}

extern "C" void* fn_800182A8(int heap, u32 size) {
    if (sBusy) {
        while (true) {
        }
    }
    sBusy = 1;
    if (sHeaps[heap] == -1) {
        sBusy = 0;
        return 0;
    }
    if (heap == TRACKED_HEAP && sTrackedSize + size > 0x300000) {
        sBusy = 0;
        return 0;
    }
    void* p;
    if (lbl_804D73E1) {
        p = OSAllocFromHeapTail(sHeaps[heap], size);
    } else {
        p = OSAllocFromHeap(sHeaps[heap], size);
    }
    if (heap == TRACKED_HEAP && p) {
        fn_80018460(p);
    }
    sBusy = 0;
    return p;
}

extern "C" void fn_80018378(void* p) {
    int heap;
    if (p == 0) {
        return;
    }
    if (sBusy) {
        while (true) {
        }
    }
    sBusy = 1;
    heap = 0;
    for (int i = 0; i < HEAP_COUNT; heap++, i++) {
        if (sHeapLo[i] <= (u32)p && (u32)p < sHeapHi[i]) {
            if (heap == 4) {
                fn_800184C0(p);
            }
            OSFreeToHeap(sHeaps[i], p);
            sBusy = 0;
            return;
        }
    }
    while (true) {
    }
}

extern "C" void fn_80018438(void) {
    for (int i = 0; i < TABLE_SIZE; i++) {
        sTracked[i] = 0;
    }
}

extern "C" void fn_80018460(void* p) {
    for (int i = 0; i < TABLE_SIZE; i++) {
        if (sTracked[i] == 0) {
            sTracked[i] = p;
            sTrackedSize += OSReferentCellSize(p);
            return;
        }
    }
    while (true) {
    }
}

extern "C" void fn_800184C0(void* p) {
    for (int i = 0; i < TABLE_SIZE; i++) {
        if (sTracked[i] == p) {
            sTracked[i] = 0;
            sTrackedSize -= OSReferentCellSize(p);
            if (sTrackedSize < 0) {
                sTrackedSize = 0;
            }
        }
    }
}

extern "C" bool fn_80018544(void* p) {
    for (int i = 0; i < TABLE_SIZE; i++) {
        if (sTracked[i] == p) {
            return true;
        }
    }
    return false;
}
