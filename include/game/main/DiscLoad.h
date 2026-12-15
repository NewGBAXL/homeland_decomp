#ifndef GAME_MAIN_DISCLOAD_H
#define GAME_MAIN_DISCLOAD_H

#include "types.h"

// One queued file read of the disc system (main.dol disc_system.cpp), allocated
// from its queue (DiscLoad.cpp has the methods). The class name is from its
// RTTI; method and member names are guesses.
class DiscLoad {
public:
    typedef void (*Callback)(int file, int a, void* data);

    static void* operator new(unsigned long size);
    static void operator delete(void* p);

    DiscLoad(int file, void* buffer, Callback callback, u8 heap);
    DiscLoad(int file, void* buffer, Callback callback, u8 heap, u32 size, u32 offset);
    ~DiscLoad();

    void Init(int file, void* buffer, Callback callback, u8 heap) {
        mState = 0;
        mFile = file;
        mHeap = heap;
        mBuffer = buffer;
        mC = 0;
        mCallback = callback;
        m10 = 0;
        mState = 1;
    }

    u32 GetFileSize();
    u32 GetLoadSize();
    void Decompress();
    void Finish();
    void Release();

    /* 0x00 */ int mFile;
    /* 0x04 */ int mState; // 1: queued, 2: reading
    /* 0x08 */ void* mBuffer;
    /* 0x0C */ int mC;
    /* 0x10 */ int m10;
    /* 0x14 */ Callback mCallback;
    /* 0x18 */ u8 mHeap;
    /* 0x1C */ u32 mRequest[0xF]; // the DVD request
    /* 0x58 */ u32 mSize; // 0: the whole file
    /* 0x5C */ u32 mOffset;
    /* 0x60 */ // vtable (data members are declared first)

    virtual int Start();
};

// The request ring of the disc system (disc_system.cpp). Its constructor is
// the first function of DiscLoad.cpp, right after disc_system.cpp's __sinit.
class DiscQueue {
public:
    DiscQueue();

    DiscLoad* Alloc();
    DiscLoad* PeekHead();
    void ResetRead();
    DiscLoad* PeekNext();
    void AdvanceRead();
    void PopHead();
    void Clear();
    u32 Count();

    DiscLoad* Item(u32 i) { return (DiscLoad*)mItems[i]; }

    /* 0x0000 */ u8 mItems[255][0x64];
    /* 0x639C */ u8 mUsed[255];
    /* 0x649C */ u32 mHead; // the oldest request
    /* 0x64A0 */ u32 mRead; // the one being read
    /* 0x64A4 */ u32 mTail; // the next free slot
    /* 0x64A8 */ u32 unk64A8;
};

#endif
