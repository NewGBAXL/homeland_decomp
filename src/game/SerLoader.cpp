// main.dol 0x800199FC-0x80019C8C: SerLoader and SerLoaderBuffered, the base
// loaders. Neither has an out-of-line destructor: the copies here are the
// inline ones, kept because the vtables are emitted here.
#include "game/main/SerLoader.h"

extern "C" void* memcpy(void* dst, const void* src, unsigned long n);

SerLoaderBuffered::SerLoaderBuffered(u32 size, u32 arg) : SerLoader(arg), mSize(size), mBuffer(0), mPos(0) {}

void SerLoaderBuffered::Read(void* dst, u32 size) {
    if (mPos + size > mSize) {
        while (true) {}
    }
    memcpy(dst, mBuffer + mPos, size);
    mPos += size;
}

bool SerLoaderBuffered::IsEnd() {
    return mPos == mSize;
}

void SerLoaderBuffered::Seek(int offset, int whence) {
    if (whence == 1) {
        mPos = 0;
    }
    if (offset >= 0) {
        if (mSize - mPos >= (u32)offset) {
            mPos += offset;
        } else {
            mPos = mSize;
        }
    } else {
        if (mPos >= (u32)-offset) {
            mPos += offset;
        } else {
            mPos = 0;
        }
    }
}
