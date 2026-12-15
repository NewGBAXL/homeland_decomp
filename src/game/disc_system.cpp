// main.dol 0x8002327C-0x80024208: the disc system. Reads are queued as
// DiscLoad requests in a ring of 255 (sQueue) and run one after another from
// the DVD callback; the files are numbered: below 0x3C0F they are pieces of
// "all.bin" (lbl_800E52D4 has their offsets), above it the four RELs by name.
// Also the frame loops that wait for the disc, and the drive error messages.
// The unit's data (the file tables, the zone file ranges lbl_800E2EF8 and
// texts and images other units use by their lbl_ names) is generated into
// disc_system_data.inc. Names are placeholders.
#include "types.h"
#include "game/common.h"
#include "game/main/DiscLoad.h"

#define HANG() while (true) {}

struct DVDFileInfo {
    u8 _0[0x3C];
};
typedef void (*DVDCallback)(s32 result, DVDFileInfo* fileInfo);

void DiscInit();
int DiscOpen(const char* fileName, DVDFileInfo* fileInfo);
int DiscClose(DVDFileInfo* fileInfo);
u32 DiscGetLength(DVDFileInfo* fileInfo);
int DiscReadAsync(DVDFileInfo* fileInfo, void* addr, s32 length, s32 offset, DVDCallback callback);
int DiscCancelAll();
s32 DiscGetDriveStatus();
struct DVDDiskID;
DVDDiskID* DiscGetID();
void InvalidateCaches();
void EndFrame();

extern "C" {
typedef s64 OSTime;
OSTime OSGetTime(void);
int OSGetResetButtonState(void);
int strncmp(const char* a, const char* b, u32 n);
void fn_8000D598(void);
u8 fn_80017F44(void);
void fn_8002D210(int a);
void fn_80030AB0(void);
void fn_8002CBE4(void);
void fn_8000D768(void);
void fn_80030BE0(void);
void fn_8002CBF4(void);
void fn_8000D818(void);
void fn_8000D6C4(const char* msg, int a, int b, int c);
void fn_8000D984(int a, int b);
void* fn_800182A8(int heap, u32 size);
void fn_80018378(void* p);
extern s8 lbl_804D70B0;
extern const char* lbl_804D95DC; // the drive error messages
extern const char* lbl_804D95E0;
extern const char* lbl_804D95E4;
extern const char* lbl_804D95E8;
}

#include "game/disc_system_data.inc"

#define NUM_PACKED 0x3C0F
#define kFileOffsets lbl_800E52D4
#define kNamedFiles ((const char* const*)lbl_8016C460)
#define kPackName lbl_804D5BC0


extern "C" {
DiscLoad* lbl_804D78B0; // the request being read
int lbl_804D78B4;       // the requests finished
u32 lbl_804D78B8;       // when the reads began (high and low words)
u32 lbl_804D78BC;
s8 lbl_804D78C0;        // reads may start
s8 lbl_804D78C1;        // reads are going on
s8 lbl_804D78C2;        // the wait loops may run
s8 lbl_804D78C3;        // set while nothing is loading (no size limit)
s8 lbl_804D78C4;        // the reset button was pressed
s8 lbl_804D78C5;        // watch the drive status
u8 lbl_804D78C6;        // the reads started this frame
}
#define sCurrent lbl_804D78B0

#pragma push
#pragma dont_inline on
static DiscQueue sQueue;
#pragma pop

extern "C" {
void fn_80023320(void);
u32 fn_80023334(int file);
u32 fn_80023394(int file);
u32 fn_800233BC(const char* name);
void fn_80023720(s32 result, DVDFileInfo* fileInfo);
u8 fn_80023B08(void);
u8 fn_80023C10(s32 status);
u8 fn_80023CDC(void);
u8 fn_80023DA8(void);
}

extern "C" void fn_8002327C(void) {
    lbl_804D78C0 = 1;
    lbl_804D78C1 = 0;
    lbl_804D78C2 = 1;
    lbl_804D78C3 = 1;
    lbl_804D78C5 = 1;
    sCurrent = 0;
    lbl_804D78BC = 0;
    lbl_804D78B8 = 0;
    DiscInit();
    fn_8000D598();
}

extern "C" void fn_800232C8(void) {
    if (lbl_804D78C1) {
        HANG();
    }
    lbl_804D78C1 = 1;
    OSTime t = OSGetTime();
    lbl_804D78BC = (u32)t;
    lbl_804D78B8 = (u32)(t >> 32);
    lbl_804D78C6 = 0;
    sQueue.Clear();
}

extern "C" void fn_80023320(void) {
    lbl_804D78C1 = 0;
    lbl_804D78BC = 0;
    lbl_804D78B8 = 0;
}

// A file's size.
extern "C" u32 fn_80023334(int file) {
    if ((u32)file >= NUM_PACKED) {
        return fn_800233BC((const char*)lbl_8016C460[file - NUM_PACKED]);
    }
    return kFileOffsets[file + 1] - kFileOffsets[file];
}

// ... rounded up to 32 bytes.
extern "C" u32 fn_80023394(int file) {
    return (fn_80023334(file) + 0x1F) & ~0x1F;
}

extern "C" u32 fn_800233BC(const char* name) {
    DVDFileInfo info;
    if (!DiscOpen(name, &info)) {
        return 0;
    }
    u32 length = DiscGetLength(&info);
    DiscClose(&info);
    return (length + 0x1F) & ~0x1F;
}

// Queues a read into buffer.
extern "C" int fn_80023414(int file, void* buffer, DiscLoad::Callback callback, u8 heap) {
    DiscLoad* d = new DiscLoad(file, buffer, callback, heap);
    return d ? 1 : 0;
}

// Queues a read into a block of heap 1.
extern "C" void* fn_80023480(int file, DiscLoad::Callback callback) {
    void* buffer = fn_800182A8(1, fn_80023394(file));
    if (buffer) {
        if (!new DiscLoad(file, buffer, callback, 1)) {
            fn_80018378(buffer);
            buffer = 0;
        }
    }
    return buffer;
}

// Queues a read of size bytes at offset (the whole file if 0), into buffer or
// a block of heap 2.
extern "C" void* fn_8002350C(int file, DiscLoad::Callback callback, void* buffer, u32 size, u32 offset) {
    void* p = buffer;
    if (!buffer) {
        p = fn_800182A8(2, size == 0 ? fn_80023394(file) : size);
    }
    if (p) {
        if (!new DiscLoad(file, p, callback, 2, size, offset)) {
            if (!buffer) {
                fn_80018378(p);
            }
            p = 0;
        }
    }
    return p;
}

// The same into heap 4.
extern "C" void* fn_800235D0(int file, DiscLoad::Callback callback, void* buffer, u32 size, u32 offset) {
    void* p = buffer;
    if (!buffer) {
        p = fn_800182A8(4, size == 0 ? fn_80023394(file) : size);
    }
    if (p) {
        if (!new DiscLoad(file, p, callback, 4, size, offset)) {
            if (!buffer) {
                fn_80018378(p);
            }
            p = 0;
        }
    }
    return p;
}

// Queues a read into a block of heap 3.
extern "C" void* fn_80023694(int file, DiscLoad::Callback callback) {
    void* buffer = fn_800182A8(3, fn_80023394(file));
    if (buffer) {
        if (!new DiscLoad(file, buffer, callback, 3)) {
            fn_80018378(buffer);
            buffer = 0;
        }
    }
    return buffer;
}

// The DVD callback: the read is done; start the next one.
extern "C" void fn_80023720(s32 result, DVDFileInfo* fileInfo) {
    if (sCurrent) {
        sCurrent->mState = 4;
    }
    if (!fn_80017F44() && lbl_804D78C0) {
        DiscLoad* next = sQueue.PeekNext();
        if (next) {
            if (!lbl_804D78C3) {
                if (next->GetLoadSize() > 0x19000) {
                    return;
                }
                if (lbl_804D78C6 > 8) {
                    return;
                }
            }
            if (next->mState == 1) {
                sCurrent = next;
                if ((u8)next->Start()) {
                    sQueue.AdvanceRead();
                    lbl_804D78C6++;
                }
            }
        }
    }
}

static inline u8 Reading() {
    return lbl_804D78C1 != 0;
}

// Starts reading a whole file.
extern "C" int fn_800237F4(int file, void* buffer, DVDFileInfo* info) {
    fn_8002D210(0);
    s32 offset = 0;
    fn_80023394(file);
    if (Reading() != 1) {
        HANG();
    }
    if (sQueue.Count() == 0) {
        HANG();
    }
    if ((u32)file >= NUM_PACKED) {
        if (!DiscOpen((const char*)lbl_8016C460[file - NUM_PACKED], info)) {
            HANG();
        }
    } else {
        offset = kFileOffsets[file];
        if (!DiscOpen(kPackName, info)) {
            HANG();
        }
    }
    if (DiscReadAsync(info, buffer, fn_80023394(file), offset, fn_80023720) < 0) {
        HANG();
    }
    return 1;
}

// Starts reading size bytes at offset of a file.
extern "C" int fn_80023908(int file, void* buffer, DVDFileInfo* info, s32 size, s32 offset) {
    fn_8002D210(0);
    if (Reading() != 1) {
        HANG();
    }
    if (sQueue.Count() == 0) {
        HANG();
    }
    if ((u32)file >= NUM_PACKED) {
        if (!DiscOpen((const char*)lbl_8016C460[file - NUM_PACKED], info)) {
            HANG();
        }
    } else {
        offset += kFileOffsets[file];
        if (!DiscOpen(kPackName, info)) {
            HANG();
        }
    }
    if (DiscReadAsync(info, buffer, size, offset, fn_80023720) < 0) {
        HANG();
    }
    return 1;
}

// Runs frames until the reads are done.
extern "C" void fn_80023A14(void) {
    if (!lbl_804D78C2) {
        HANG();
    }
    do {
        if (OSGetResetButtonState()) {
            lbl_804D78C4 = 1;
        }
        fn_80023B08();
        fn_80030AB0();
        fn_8002CBE4();
        fn_8000D768();
        InvalidateCaches();
        fn_80030BE0();
        fn_8002CBF4();
        fn_8000D818();
        EndFrame();
    } while (!fn_80023CDC());
}

// The same, drawing only while the system frames run.
extern "C" void fn_80023A8C(void) {
    if (!lbl_804D78C2) {
        HANG();
    }
    do {
        if (OSGetResetButtonState()) {
            lbl_804D78C4 = 1;
        }
        fn_80023B08();
        if (lbl_804D70B0) {
            fn_80030AB0();
            fn_8000D768();
            InvalidateCaches();
            fn_80030BE0();
            fn_8000D818();
            EndFrame();
        }
    } while (!fn_80023CDC());
}

// The frame update: finishes the reads that are done and starts the next.
extern "C" u8 fn_80023B08(void) {
    if (lbl_804D78C5) {
        fn_80023C10(DiscGetDriveStatus());
    }
    if (fn_80023CDC()) {
        return 1;
    }
    if (fn_80023DA8()) {
        return 0;
    }
    DiscLoad* d;
    for (;;) {
        d = sQueue.PeekHead();
        if (!d || d->mState != 4) {
            break;
        }
        d->Decompress();
        d->Finish();
        delete d;
    }
    lbl_804D78C6 = 0;
    lbl_804D78C0 = 0;
    d = sQueue.PeekHead();
    if (d && d->mState == 1) {
        sCurrent = d;
        if ((u8)d->Start()) {
            sQueue.ResetRead();
        }
    }
    lbl_804D78C0 = 1;
    return 1;
}

// Shows the drive's error, if any.
extern "C" u8 fn_80023C10(s32 status) {
    switch (status) {
    case 5:
        fn_8000D6C4(lbl_804D95DC, 1, 0, 0);
        return 0;
    case 4:
    case 6:
        fn_8000D6C4(lbl_804D95E0, 1, 0, 0);
        return 0;
    case 11:
        fn_8000D6C4(lbl_804D95E4, 1, 0, 0);
        return 0;
    case -1:
        fn_8000D6C4(lbl_804D95E8, 1, 0, 0);
        return 0;
    default:
        if (lbl_804D70B0) {
            fn_8000D984(1, 1);
        }
        return 1;
    }
}

// Whether the reads are all done.
extern "C" u8 fn_80023CDC(void) {
    if (sQueue.Count() == 0) {
        fn_80023320();
        return 1;
    }
    return 0;
}

// Cancels every read.
extern "C" void fn_80023D1C(void) {
    if (sQueue.Count() != 0) {
        lbl_804D78C0 = 0;
        for (;;) {
            DiscLoad* d = sQueue.PeekHead();
            if (!d) {
                break;
            }
            d->Release();
            delete d;
        }
        if (DiscCancelAll()) {
            HANG();
        }
        lbl_804D78C0 = 1;
    }
}

extern "C" u8 fn_80023DA8(void) {
    return DiscGetDriveStatus() == -1;
}

// Whether the drive is in an error state.
extern "C" u8 fn_80023DD4(void) {
    switch (DiscGetDriveStatus()) {
    case -1:
    case 4:
    case 5:
    case 6:
    case 11:
        return 1;
    case 0:
    case 1:
    case 7:
    case 8:
        return 0;
    default:
        return 0;
    }
}

// The time since the reads began, in timer ticks.
extern "C" u32 fn_80023E2C(void) {
    if (fn_80023CDC()) {
        return 0;
    }
    return ((u32)OSGetTime() - lbl_804D78BC) / (*(u32*)0x800000F8 / 4);
}

// Whether the disc is the game's (its game and maker codes).
extern "C" bool fn_80023E78(const char* maker, const char* game) {
    const char* id = (const char*)DiscGetID();
    if (strncmp(id, game, 4) != 0) {
        return 0;
    }
    return !strncmp(id + 4, maker, 2);
}

extern "C" void* fn_80023EE8(unsigned long size) {
    return sQueue.Alloc();
}

extern "C" void fn_80023F10(void) {
    lbl_804D78B4++;
    sQueue.PopHead();
}

extern "C" void* fn_80023F44(void) {
    return sQueue.PeekHead();
}

DiscLoad* DiscQueue::Alloc() {
    u32 i = mTail;
    if (mUsed[i] == 1) {
        return 0;
    }
    mTail++;
    if (mTail >= 255) {
        mTail = 0;
    }
    mUsed[i] = 1;
    return Item(i);
}

DiscLoad* DiscQueue::PeekHead() {
    u32 i = mHead;
    if (mUsed[i] != 1) {
        return 0;
    }
    return Item(i);
}

void DiscQueue::ResetRead() {
    mRead = mHead;
}

DiscLoad* DiscQueue::PeekNext() {
    u32 i = mRead;
    i++;
    if (i >= 255) {
        i = 0;
    }
    if (!mUsed[i]) {
        return 0;
    }
    return Item(i);
}

void DiscQueue::AdvanceRead() {
    mRead++;
    if (mRead >= 255) {
        mRead = 0;
    }
}

void DiscQueue::PopHead() {
    if (mHead >= 255) {
        HANG();
    }
    mUsed[mHead] = 0;
    mHead++;
    if (mHead >= 255) {
        mHead = 0;
    }
}

void DiscQueue::Clear() {
    int i = 255;
    while (i--) {
        mUsed[i] = 0;
    }
    mHead = 0;
    mTail = 0;
    mRead = 0;
}

u32 DiscQueue::Count() {
    u32 head = mHead;
    u32 tail = mTail;
    if (head == tail) {
        return mUsed[head] == 1 ? 255 : 0;
    }
    if (head < tail) {
        return tail - head;
    }
    return tail + (255 - head);
}
