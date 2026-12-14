// main.dol 0x80018CF0-0x80019344: CellArray, a fixed pool of equal-sized
// cells with one "used" byte per cell. The cells either live in memory the
// caller provides (Init) or are allocated from a heap (Create). Get keeps its
// address name (fn_80019178) because server/GameObject.cpp calls it by that.
#include "game/main/CellArray.h"

extern "C" {
void* fn_800182A8(int heap, u32 size); // heap alloc
void fn_80018378(void* p);             // heap free
}

#define CELL_ASSERT(cond) \
    if (!(cond)) {        \
        while (true) {}   \
    }

const u8 CellArray::FLAG_OWNS_MEMORY = 2;

CellArray::CellArray() {
    mFlags = 0;
}

CellArray::~CellArray() {
    if (mFlags & FLAG_INIT) {
        Release();
    }
}

void CellArray::Init(void* mem, s32 cellSize, s32 count, int arg) {
    if (mFlags & FLAG_INIT) {
        Release();
    }
    mFlags = FLAG_INIT;
    mCellSize = cellSize;
    mCount = count;
    mCells = (u8*)mem;
    mUsed = (char*)(mCells + ((mCellSize * mCount + 3) & ~3));
    u8* cells = mCells;
    CELL_ASSERT(((u32)cells & 3) == 0);
    char* used = mUsed;
    CELL_ASSERT(((u32)used & 3) == 0);
    s32 size = CalcSize(mCellSize, mCount);
    CELL_ASSERT(size % 4 == 0);
    CELL_ASSERT(used + mCount <= (char*)cells + size);
    for (int i = mCount; i != 0;) {
        mUsed[--i] = 0;
    }
}

void CellArray::Create(int heap, s32 cellSize, s32 count, int arg) {
    if (mFlags & FLAG_INIT) {
        Release();
    }
    void* mem = fn_800182A8(heap, CalcSize(cellSize, count));
    CELL_ASSERT(mem != 0);
    Init(mem, cellSize, count, arg);
    mFlags |= FLAG_OWNS_MEMORY;
}

void CellArray::Release() {
    if (mFlags & FLAG_OWNS_MEMORY) {
        fn_80018378(mCells);
    }
    mFlags = 0;
}

void* CellArray::Alloc(u32 size) {
    CELL_ASSERT(size <= mCellSize);
    for (int i = 0; i < mCount; i++) {
        if (mUsed[i] == 0) {
            mUsed[i] = 1;
            return CellAt(i);
        }
    }
    return 0;
}

void* CellArray::AllocAt(u32 size, int index) {
    CELL_ASSERT(size <= mCellSize);
    CELL_ASSERT(index >= 0 && index < mCount);
    if (mUsed[index] == 0) {
        mUsed[index] = 1;
        return CellAt(index);
    }
    return 0;
}

void* CellArray::AllocFrom(u32 size, int start) {
    CELL_ASSERT(size <= mCellSize);
    CELL_ASSERT(start >= 0 && start < mCount);
    for (int i = start; i < mCount; i++) {
        if (mUsed[i] == 0) {
            mUsed[i] = 1;
            return CellAt(i);
        }
    }
    return 0;
}

void* CellArray::AllocBefore(u32 size, int end) {
    CELL_ASSERT(size <= mCellSize);
    CELL_ASSERT(end >= 0 && end <= mCount);
    for (int i = 0; i < end; i++) {
        if (mUsed[i] == 0) {
            mUsed[i] = 1;
            return CellAt(i);
        }
    }
    return 0;
}

int CellArray::IndexOf(void* p) {
    CELL_ASSERT(mCells <= p && p < mCells + mCellSize * mCount);
    int offset = (u8*)p - mCells;
    CELL_ASSERT(offset % mCellSize == 0);
    int index = offset / mCellSize;
    CELL_ASSERT(mUsed[index] != 0);
    return index;
}

extern "C" void* fn_80019178(CellArray* array, int index) {
    CELL_ASSERT(index >= 0 && index < array->mCount);
    if (array->mUsed[index] != 0) {
        return array->CellAt(index);
    }
    return 0;
}

void CellArray::Free(int index) {
    mUsed[index] = 0;
}

void CellArray::Clear() {
    for (int i = mCount; i != 0;) {
        mUsed[--i] = 0;
    }
}

int CellArray::CountUsed() {
    int n = 0;
    int count = mCount;
    char* used = mUsed + count;
    for (int i = count; i != 0; i--) {
        if (*--used != 0) {
            n++;
        }
    }
    return n;
}

bool CellArray::Contains(void* p) {
    if (mCells <= p && p < mCells + mCellSize * mCount) {
        CELL_ASSERT((u32)((u8*)p - mCells) % mCellSize == 0);
        return true;
    }
    return false;
}
