// main.dol 0x80027274-0x80027654: MemoryCardStateSave, writing the save data
// buffer back to an existing save file (both copies of the slot areas, then
// the system area if it changed).
#include "game/main/MemoryCard.h"

extern "C" {
char* strcpy(char* dst, const char* src);
// system_message_box.cpp: the notice window.
extern const u32 lbl_804D9630;
void fn_8000D6C4(u32 msg, int a, int b, int c);
void fn_8000D984(int a, int b);
void fn_8002D210(int a);
// memory_card.cpp: the card driver.
extern int lbl_804D79D8; // the last asynchronous result
void fn_8002501C(void);
void fn_800257D8(void);
void fn_80025B28(const char* fileName, int offset, u32 length, void* buffer);
int fn_80025B88(void);
void fn_800260B8(int result);
int fn_800260C8(int a);
// save_buffer.cpp: the save data buffer.
extern u8 lbl_8031CF80[];
extern s8 lbl_804D79F4; // the system area changed
void fn_80026414(void* p, u32 size);
}

// The last result, with -124 counted as success.
static inline int LastResult() {
    return lbl_804D79D8 == -0x7C ? 0 : lbl_804D79D8;
}

MemoryCardStateSave::MemoryCardStateSave(int chan, const char* fileName, Callback callback) {
    strcpy(mFileName, fileName);
    mCallback = callback;
    mStep = 0;
    fn_8002D210(1);
    fn_80025650(chan);
    fn_8000D6C4(lbl_804D9630, 2, 0, 0);
}

MemoryCardStateSave::~MemoryCardStateSave() {
    fn_8000D984(2, 1);
}

void MemoryCardStateSave::Update() {
    switch (mStep) {
    case 0: {
        int result = fn_80025660();
        if (result == 0) {
            u8* slots = lbl_8031CF80 + 0x6000;
            fn_80026414(slots, 0x1A000);
            fn_80025B28(mFileName, 0x6000, 0x1A000, slots);
            mStep = 1;
        } else {
            Finish(result);
        }
        break;
    }
    case 1: {
        int result = fn_80025B88();
        if (result == 0) {
            fn_80025B28(mFileName, 0x20000, 0x1A000, lbl_8031CF80 + 0x6000);
            mStep = 2;
        } else {
            Finish(result);
        }
        break;
    }
    case 2: {
        int result = fn_80025B88();
        if (result == 0 && lbl_804D79F4) {
            fn_80026414(lbl_8031CF80, 0x6000);
            fn_80025B28(mFileName, 0, 0x6000, lbl_8031CF80);
            mStep = 3;
        } else {
            Finish(result);
        }
        break;
    }
    case 3:
        Finish(fn_80025B88());
        break;
    case 4:
        if (fn_800260C8(1) != 0) {
            break;
        }
        fn_8002501C();
        mCallback(LastResult());
        delete this;
        break;
    }
}

void MemoryCardStateSave::Finish(int result) {
    if (result != -1) {
        fn_800257D8();
        mStep = 4;
        fn_800260B8(result);
    }
}
