#ifndef GAME_MAIN_CELLARRAY_H
#define GAME_MAIN_CELLARRAY_H

// Fixed-capacity pool of equal-sized cells with a "used" byte per cell.
// The class name comes from its RTTI string ("CellArray"); its methods are in
// CellArray.cpp and the iterator in cell_array_iterator.cpp. Member and method names are
// guesses. server/GameObject.cpp calls Get (0x80019178) by its address name
// on its client-record pool.
class CellArray {
public:
    enum {
        FLAG_INIT = 1,      // set up
    };
    static const u8 FLAG_OWNS_MEMORY; // 2: the cells were allocated by Create

    CellArray();
    ~CellArray();
    static void operator delete(void*) {}

    // Bytes needed for count cells of cellSize bytes plus the used flags.
    static s32 CalcSize(s32 cellSize, s32 count) {
        return ((count + 3) & ~3) + ((cellSize * count + 3) & ~3);
    }

    void* Alloc(u32 size);
    void* AllocAt(u32 size, int index);
    void* AllocFrom(u32 size, int start);
    void* AllocBefore(u32 size, int end);
    int IndexOf(void* p);
    void* Get(int index);
    void Clear();
    int CountUsed();
    bool Contains(void* p);

    void* CellAt(int i) { return mCells + i * mCellSize; }

    /* 0x00 */ u8 mFlags;  // FLAG_INIT, FLAG_OWNS_MEMORY
    /* 0x04 */ u8* mCells;
    /* 0x08 */ char* mUsed; // one byte per cell
    /* 0x0C */ s32 mCellSize;
    /* 0x10 */ s32 mCount;
    /* 0x14 */ // vtable (data members are declared first)

    virtual void Init(void* mem, s32 cellSize, s32 count, int arg);
    virtual void Create(int heap, s32 cellSize, s32 count, int arg);
    virtual void Release();
    virtual void Free(int index);

    // Walks the used cells.
    class Iterator {
    public:
        Iterator(CellArray* array);
        void First();
        bool IsEnd() const;
        void* Get() const;
        void Next();
        void SkipUnused();

        /* 0x0 */ CellArray* mArray;
        /* 0x4 */ u32 mIndex;
    };
};

// An iterator one word bigger (the god units copy 12 bytes; placeholder
// name, the third word is never set).
class CellArrayIterator3 : public CellArray::Iterator {
public:
    CellArrayIterator3(CellArray* array) : CellArray::Iterator(array) {}
    void* Cur() const { return Get(); }
    /* 0x8 */ u32 m8;
};

#endif
