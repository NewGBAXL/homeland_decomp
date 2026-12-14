// main.dol 0x80019524-0x800199FC: ObjArray (the class name from its RTTI), a
// CellArray whose cells are addressed by 16-bit IDs: the cell index shifted
// left by two plus a 2-bit generation that changes each time the cell is
// freed, so stale IDs stop resolving. The REL sources call fn_800197F8 (ID
// of a cell) and fn_8001983C (cell by ID) by address. Other names are
// guesses.
#include "game/main/CellArray.h"

extern "C" {
// unk_80017D84: the game heap.
void* fn_800182A8(int heap, u32 size);
}

#define CELL_ASSERT(cond) \
    if (!(cond)) {        \
        while (true) {}   \
    }

class ObjArray : public CellArray {
public:
    ObjArray();

    virtual void Init(void* mem, s32 cellSize, s32 count, int arg);
    virtual void Create(int heap, s32 cellSize, s32 count, int arg);
    virtual void Release();
    virtual void Free(int index);

    // Bytes for count cells plus their used flags and generations.
    static s32 CalcObjSize(s32 cellSize, s32 count) {
        return ((count + 3) & ~3) + CalcSize(cellSize, count);
    }

    void InitGenerations();
    void* AllocId(u32 size, u16 id);
    int IndexOfId(u16 id);
    u16 IdOf(int index);

    /* 0x18 */ u8* mGenerations; // after the cells and the used flags
};

extern "C" {
u16 fn_800197F8(ObjArray* array, void* p);
void* fn_8001983C(ObjArray* array, u16 id);
}

ObjArray::ObjArray() {}

void ObjArray::Init(void* mem, s32 cellSize, s32 count, int arg) {
    if (mFlags & FLAG_INIT) {
        Release();
    }
    CellArray::Init(mem, cellSize, count, arg);
    InitGenerations();
}

void ObjArray::Create(int heap, s32 cellSize, s32 count, int arg) {
    if (mFlags & FLAG_INIT) {
        Release();
    }
    void* mem = fn_800182A8(heap, CalcObjSize(cellSize, count));
    CellArray::Init(mem, cellSize, count, arg);
    mFlags |= FLAG_OWNS_MEMORY;
    InitGenerations();
}

void ObjArray::InitGenerations() {
    mGenerations = mCells + ((mCellSize * mCount + 3) & ~3) + ((mCount + 3) & ~3);
    // The declaration order sets the register allocation.
    s32 count;
    s32 flags; // the used flags' size (CalcObjSize written out)
    u8* generations;
    s32 size;
    count = mCount;
    CELL_ASSERT((u32)count <= 0x3FFF);
    flags = (count + 3) & ~3;
    size = flags + (flags + ((mCellSize * count + 3) & ~3));
    generations = mGenerations;
    CELL_ASSERT(((u32)generations & 3) == 0);
    CELL_ASSERT(generations + count <= mCells + size);
    while (count != 0) {
        mGenerations[--count] = 0;
    }
}

void ObjArray::Release() {
    CellArray::Release();
}

void* ObjArray::AllocId(u32 size, u16 id) {
    if (id == 0xFFFF) {
        return 0;
    }
    int index = IndexOfId(id);
    void* p = AllocAt(size, index);
    if (p) {
        mGenerations[index] = id & 3;
    }
    return p;
}

int ObjArray::IndexOfId(u16 id) {
    return (id >> 2) & 0x3FFF;
}

u16 ObjArray::IdOf(int index) {
    return (index << 2) | mGenerations[index];
}

extern "C" u16 fn_800197F8(ObjArray* array, void* p) {
    if (p == 0) {
        while (true) {
        }
    }
    return array->IdOf(array->IndexOf(p));
}

extern "C" void* fn_8001983C(ObjArray* array, u16 id) {
    if (id == 0xFFFF) {
        return 0;
    }
    int index = array->IndexOfId(id);
    if (array->mUsed[index] && array->IdOf(index) == id) {
        return array->CellAt(index);
    }
    return 0;
}

void ObjArray::Free(int index) {
    CellArray::Free(index);
    mGenerations[index]++;
    if (mGenerations[index] > 3) {
        mGenerations[index] = 0;
    }
}
