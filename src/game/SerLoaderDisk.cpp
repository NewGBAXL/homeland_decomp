// main.dol 0x80019FA8-0x8001A1A4: SerLoaderDisk, a buffered loader over a
// whole disc file read into a heap block.
#include "game/main/SerLoader.h"

// The disc file system (disc_system.cpp).
extern "C" {
void fn_800232C8(void);                                     // locks the disc
u32 fn_80023394(int file);                                  // file size
void fn_80023414(int file, void* dst, u32 offset, int arg); // reads a file
void fn_80023A14(void);                                     // unlocks the disc
void* fn_800182A8(int heap, u32 size);                      // heap alloc
}

SerLoaderDisk::SerLoaderDisk(int file, u32 arg, int heap) : SerLoaderBuffered(0, arg) {
    fn_800232C8();
    mSize = fn_80023394(file);
    mData = fn_800182A8(heap, mSize);
    if (mData == 0) {
        while (true) {}
    }
    fn_80023414(file, mData, 0, heap);
    fn_80023A14();
    mBuffer = (u8*)mData;
}

SerLoaderDisk::~SerLoaderDisk() {
    if (mData != 0) {
        fn_80018378(mData);
        mData = 0;
    }
}
