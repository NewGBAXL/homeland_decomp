// main.dol 0x800241D8-0x80024600: DiscLoad (the class name from its RTTI), one
// queued file read of the disc system (disc_system.cpp), allocated from its own
// pool. The unit opens with the constructor of disc_system.cpp's request ring
// (DiscQueue), which that unit's __sinit calls out of line. Method and member
// names are guesses.

extern "C" {
// disc_system.cpp: the disc system.
void* fn_80023EE8(unsigned long size); // the request pool
void fn_80023F10(void);
void* fn_80023F44(void);
u8 fn_80023CDC(void);
void fn_80023320(void);
u32 fn_80023334(int file);
u32 fn_80023394(int file);
int fn_800237F4(int file, void* buffer, void* request);
int fn_80023908(int file, void* buffer, void* request, u32 size, u32 offset);
extern int lbl_804D78B4;
// heaps.cpp: the game heap.
void* fn_800182A8(int heap, u32 size);
void fn_80018378(void* p);
extern u8 lbl_804D73E1;
// AMemManager.cpp: decompression.
void* fn_800248C8(void* data, u32 size);
}

#include "game/main/DiscLoad.h"

DiscQueue::DiscQueue() {
    Clear();
}

void* DiscLoad::operator new(unsigned long size) {
    return fn_80023EE8(size);
}

void DiscLoad::operator delete(void* p) {
    if (fn_80023F44() != p) {
        while (true) {
        }
    }
    fn_80023F10();
    if (fn_80023CDC()) {
        fn_80023320();
    }
}

DiscLoad::DiscLoad(int file, void* buffer, Callback callback, u8 heap) {
    Init(file, buffer, callback, heap);
    mSize = 0;
    mOffset = 0;
}

DiscLoad::DiscLoad(int file, void* buffer, Callback callback, u8 heap, u32 size, u32 offset) {
    Init(file, buffer, callback, heap);
    mSize = size;
    mOffset = offset;
}

DiscLoad::~DiscLoad() {
    mState = 0;
    mBuffer = 0;
    mC = 0;
}

u32 DiscLoad::GetFileSize() {
    return fn_80023334(mFile);
}

u32 DiscLoad::GetLoadSize() {
    if (mSize == 0) {
        return fn_80023394(mFile);
    }
    return mSize;
}

int DiscLoad::Start() {
    int result = 0;
    mState = 2;
    if (mBuffer == 0) {
        if (mHeap == 3) {
            lbl_804D73E1 = 1;
        }
        mBuffer = fn_800182A8(mHeap, GetLoadSize());
        if (mHeap == 3) {
            lbl_804D73E1 = 0;
        }
    }
    if (mBuffer) {
        if (mSize == 0) {
            result = fn_800237F4(mFile, mBuffer, mRequest);
        } else {
            result = fn_80023908(mFile, mBuffer, mRequest, mSize, mOffset);
        }
    }
    return result;
}

void DiscLoad::Decompress() {
    void* data = fn_800248C8(mBuffer, GetFileSize());
    if (data != mBuffer) {
        fn_80018378(mBuffer);
    }
    mBuffer = data;
}

void DiscLoad::Finish() {
    if (mCallback) {
        mCallback(mFile, lbl_804D78B4, mBuffer);
    }
    mCallback = 0;
}

void DiscLoad::Release() {
    mC = 0;
    mBuffer = 0;
    mCallback = 0;
}
