// main.dol 0x80019C8C-0x80019FA8: SerLoaderMem, a loader over a list of
// memory blocks read as one stream.
#include "game/main/SerLoader.h"

extern "C" void* memcpy(void* dst, const void* src, unsigned long n);

void SerLoaderMem::Skip(u32 size) {
    while (size != 0) {
        u8* cur = mCur;
        if (cur == 0) {
            return;
        }
        SerMemSegment* seg = mSegment;
        u32 left;
        u8* start = seg->mStart;
        if (cur == start) {
            left = seg->mSize;
        } else {
            left = seg->mSize - (cur - start);
        }
        if (size >= left) {
            size -= left;
            mSegment++;
            mCur = mSegment->mStart;
            mPos += left;
        } else {
            mCur = cur + size;
            mPos += size;
            size = 0;
        }
    }
}

void SerLoaderMem::Read(void* dst, u32 size) {
    while (size != 0) {
        if (mCur == 0) {
            while (true) {}
        }
        u32 n;
        u32 offset = mCur - mSegment->mStart;
        n = size;
        u32 left = mSegment->mSize - offset;
        if (left < size) {
            n = left;
        }
        memcpy(dst, mCur, n);
        offset += n;
        dst = (u8*)dst + n;
        size -= n;
        mCur += n;
        mPos += n;
        if (offset == mSegment->mSize) {
            mSegment++;
            mCur = mSegment->mStart;
        }
    }
}

bool SerLoaderMem::IsEnd() {
    return mCur == 0;
}

void SerLoaderMem::Seek(int offset, int whence) {
    if (whence == 1) {
        Rewind();
    }
    if (offset < 0) {
        offset = mPos >= (u32)-offset ? mPos + offset : 0;
        Rewind();
    }
    Skip(offset);
}
