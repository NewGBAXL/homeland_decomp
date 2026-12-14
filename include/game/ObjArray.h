#ifndef GAME_OBJARRAY_H
#define GAME_OBJARRAY_H
// ObjArray (main.dol ObjArray.cpp, which has its own copy): a CellArray
// addressed by 16-bit IDs, and TObjArray<T>, the typed pools the REL code
// embeds (TObjArray<SItem>, TObjArray<AmeThread>, ...; class names from
// their RTTI). Both destructors are implicit.
#include "game/main/CellArray.h"

class ObjArray : public CellArray {
public:
    ObjArray();

    // A cell for the object with a given ID (main.dol 0x80019758).
    void* AllocId(u32 size, u16 id);

    virtual void Init(void* mem, s32 cellSize, s32 count, int arg);
    virtual void Create(int heap, s32 cellSize, s32 count, int arg);
    virtual void Release();
    virtual void Free(int index);

    /* 0x18 */ u8* mGenerations;
};

template <class T>
class TObjArray : public ObjArray {
public:
    TObjArray() {}
};

#endif
