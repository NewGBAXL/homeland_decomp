// main.dol 0x800267D8-0x80026C24: MemoryCardStateCreate, writing a new save
// file (the system area plus two copies of the slot areas) to the memory
// card.
#include "game/main/MemoryCard.h"

extern "C" {
char* strcpy(char* dst, const char* src);
void* memcpy(void* dst, const void* src, unsigned long n);
// The game heap (heaps.cpp).
void* fn_800182A8(int heap, u32 size);
void fn_80018378(void* p);
// system_message_box.cpp: the notice window.
extern const u32 lbl_804D9630;
void fn_8000D6C4(u32 msg, int a, int b, int c);
void fn_8000D984(int a, int b);
void fn_8002D210(int a);
// memory_card.cpp: the card driver.
extern int lbl_804D79D8; // the last asynchronous result
void fn_800257D8(void);
void fn_800258C8(const char* fileName, int offset, u32 length, void* buffer);
int fn_80025928(void);
void fn_800260B8(int result);
int fn_800260C8(int a);
// save_buffer.cpp: the save data buffer.
extern u8 lbl_8031CF80[];
void fn_80026414(void* p, u32 size);
}

// The last result, with -124 counted as success.
static inline int LastResult() {
    return lbl_804D79D8 == -0x7C ? 0 : lbl_804D79D8;
}

MemoryCardStateCreate::MemoryCardStateCreate(int chan, const char* fileName, Callback callback) {
    strcpy(mFileName, fileName);
    mCallback = callback;
    if (!lbl_804D798C) {
        return;
    }
    fn_8002D210(1);
    fn_80025650(chan);
    mStep = 0;
    fn_8000D6C4(lbl_804D9630, 2, 0, 0);
    mData = 0;
}

MemoryCardStateCreate::~MemoryCardStateCreate() {
    fn_8000D984(2, 1);
}

void MemoryCardStateCreate::Update() {
    if (!lbl_804D798C) {
        mCallback(0);
        delete this;
        return;
    }
    switch (mStep) {
    case 0: {
        int result = fn_80025660();
        if (result == 0) {
            u8* slots = lbl_8031CF80 + 0x6000;
            fn_80026414(slots, 0x1A000);
            mData = (u8*)fn_800182A8(4, 0x3A000);
            memcpy(mData, lbl_8031CF80, 0x6000);
            memcpy(mData + 0x6000, slots, 0x1A000);
            memcpy(mData + 0x20000, slots, 0x1A000);
            fn_800258C8(mFileName, 0, 0x3A000, mData);
            mStep = 1;
        } else {
            Finish(result);
        }
        break;
    }
    case 1:
        Finish(fn_80025928());
        break;
    case 2:
        if (fn_800260C8(1) != 0) {
            break;
        }
        fn_800257D8();
        mCallback(LastResult());
        delete this;
        break;
    }
}

void MemoryCardStateCreate::Finish(int result) {
    if (result != -1) {
        mStep = 2;
        if (mData) {
            fn_80018378(mData);
        }
        mData = 0;
        fn_800260B8(result);
    }
}
