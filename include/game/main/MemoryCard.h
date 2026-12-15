#ifndef GAME_MAIN_MEMORYCARD_H
#define GAME_MAIN_MEMORYCARD_H

// The memory card operations of main.dol (memory_card.cpp through
// MemoryCardStateNetConfigLoad.cpp). Each operation is a MemoryCardState (class names from the
// RTTI) living in one static buffer; Update runs it a step at a time and
// deletes it once the callback has been told the result. Method and member
// names are guesses.

extern "C" {
// memory_card.cpp: the card driver.
extern s8 lbl_804D798C;  // a card is in use
extern s32 lbl_804D79B8; // its channel
void fn_80025650(int chan);
int fn_80025660(void); // -1 while busy, else the result
int fn_80025834(const char* fileName);
// disc_system.cpp: whether a file belongs to this game.
u8 fn_80023E78(const char* company, const char* gameName);
}

class MemoryCardState {
public:
    // The state buffer (save_buffer.cpp).
    static void* operator new(unsigned long size);
    static void operator delete(void* p);

    virtual ~MemoryCardState() {}
    virtual void Update() = 0;

    /* 0x04 */ int mStep; // 0: waiting for the card
};

// Writes a new save file (MemoryCardStateCreate.cpp): the system area and two copies of
// the slot areas.
class MemoryCardStateCreate : public MemoryCardState {
public:
    // The result: 0 or a CARD error code (negative).
    typedef void (*Callback)(int result);

    MemoryCardStateCreate(int chan, const char* fileName, Callback callback);
    virtual ~MemoryCardStateCreate();
    virtual void Update();

    void Finish(int result);

    /* 0x08 */ char mFileName[0x20];
    /* 0x28 */ Callback mCallback;
    /* 0x2C */ u8 _2C[4];
    /* 0x30 */ u8* mData;
};

// Writes the save data buffer back to an existing save file (MemoryCardStateSave.cpp):
// both copies of the slot areas, then the system area if it changed.
class MemoryCardStateSave : public MemoryCardState {
public:
    typedef void (*Callback)(int result);

    MemoryCardStateSave(int chan, const char* fileName, Callback callback);
    virtual ~MemoryCardStateSave();
    virtual void Update();

    void Finish(int result);

    /* 0x08 */ char mFileName[0x20];
    /* 0x28 */ Callback mCallback;
};

class MemReader;

// Reads a save file into the save data buffer and hands one slot to the
// callback (MemoryCardStateLoad.cpp).
class MemoryCardStateLoad : public MemoryCardState {
public:
    // The result: 0 (or a checksum/name error, still with the slot), or a
    // CARD error code with no reader.
    typedef void (*Callback)(int result, MemReader* reader);

    MemoryCardStateLoad(int chan, const char* fileName, int slot, Callback callback);
    virtual void Update();

    void Finish(int result);

    /* 0x08 */ char mFileName[0x20];
    /* 0x28 */ int mSlot;
    /* 0x2C */ Callback mCallback;
};

// Asks twice whether to format the card, then formats it (MemoryCardStateFormat.cpp).
class MemoryCardStateFormat : public MemoryCardState {
public:
    // The result: 0 (formatted, or cancelled at the second question) or -6
    // (cancelled at the first).
    typedef void (*Callback)(int result);

    MemoryCardStateFormat(Callback callback);
    virtual void Update();

    static int OnConfirm(void* user, int choice);
    static int OnReconfirm(void* user, int choice);
    void ShowResult(int result);
    static void OnResultClosed(void*);

    /* 0x08 */ Callback mCallback;
};

// Deletes a file (MemoryCardStateRemove.cpp).
class MemoryCardStateRemove : public MemoryCardState {
public:
    // The result: 0 or a CARD error code (negative).
    typedef void (*Callback)(int result);

    MemoryCardStateRemove(int chan, const char* fileName, Callback callback);
    virtual void Update();

    void Remove();

    /* 0x08 */ char mFileName[0x20];
    /* 0x28 */ Callback mCallback;
};

// A file found on the card.
struct MemoryCardFile {
    /* 0x00 */ char mName[0x20];
    /* 0x20 */ s64 mTime;
};

// Lists this game's files whose names start with (or, if exact, are) the
// given name (MemoryCardStateFind.cpp).
class MemoryCardStateFind : public MemoryCardState {
public:
    typedef void (*Callback)(int result, MemoryCardFile* files, int count);

    MemoryCardStateFind(int chan, const char* fileName, Callback callback, int exact);
    virtual void Update();

    void Find();

    /* 0x008 */ char mFileName[0x20];
    /* 0x028 */ int mExact;
    /* 0x02C */ int mCount;
    /* 0x030 */ MemoryCardFile mFiles[10];
    /* 0x1C0 */ Callback mCallback;
};

// Loads the network settings file (MemoryCardStateNetConfigLoad.cpp) into a heap buffer that
// lives as long as the state.
class MemoryCardStateNetConfigLoad : public MemoryCardState {
public:
    typedef void (*Callback)(int result, void* data, u32 size);

    MemoryCardStateNetConfigLoad(int chan, Callback callback);
    virtual ~MemoryCardStateNetConfigLoad();
    virtual void Update();

    void Finish(int result);

    /* 0x08 */ Callback mCallback;
    /* 0x0C */ u8 _0C[4];
    /* 0x10 */ void* mData;
    /* 0x14 */ u32 mSize;
};

#endif
