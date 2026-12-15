// main.dol 0x8001A354-0x8001A608: SerLoaderPackTfhFile, a buffered loader
// over one entry of a TFH pack file: the file is read whole, and the entry
// is looked up by id in its table of big-endian offsets.
#include "game/main/SerLoader.h"

// The disc file system (disc_system.cpp).
extern "C" {
void fn_800232C8(void);                                     // locks the disc
u32 fn_80023394(int file);                                  // file size
void fn_80023414(int file, void* dst, u32 offset, int arg); // reads a file
void fn_80023A14(void);                                     // unlocks the disc
void* fn_800182A8(int heap, u32 size);                      // heap alloc
}

SerLoaderPackTfhFile::SerLoaderPackTfhFile(int file, u32 id, u32 arg) : SerLoaderBuffered(0, arg) {
    fn_800232C8();
    mFileSize = fn_80023394(file);
    mData = (u8*)fn_800182A8(4, mFileSize);
    if (mData == 0) {
        while (true) {}
    }
    fn_80023414(file, mData, 0, 4);
    fn_80023A14();
    u32 count = ReadU32(0);
    u32 pos;
    u32 i = 0;
    pos = 4;
    for (; i < count; i++) {
        u32 entry = ReadU32(pos);
        pos += 4;
        if (id == ReadU32(entry)) {
            mBuffer = mData + entry;
            mSize = ReadU32(pos) - entry;
            return;
        }
    }
    while (true) {}
}

SerLoaderPackTfhFile::~SerLoaderPackTfhFile() {
    if (mData != 0) {
        fn_80018378(mData);
        mData = 0;
    }
}

u32 SerLoaderPackTfhFile::ReadU32(u32 offset) {
    if (offset + 4 > mFileSize) {
        while (true) {}
    }
    return (mData[offset] << 24) | (mData[offset + 1] << 16) | (mData[offset + 2] << 8) | mData[offset + 3];
}
