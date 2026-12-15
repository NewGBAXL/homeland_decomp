// main.dol 0x80027654-0x80027B98: MemoryCardStateLoad, reading a save file
// into the save data buffer and handing one slot to the callback.
#include "game/main/MemoryCard.h"
#include "game/ManualMsgRecver.h"

extern "C" {
char* strcpy(char* dst, const char* src);
int strcmp(const char* a, const char* b);
// memory_card.cpp: the card driver.
extern int lbl_804D79D8; // the last asynchronous result
extern const char lbl_800F4340[]; // the game name in the system area
void fn_800257D8(void);
void fn_80025C6C(const char* fileName, int offset, u32 length, void* buffer);
int fn_80025CE8(void);
void fn_800260B8(int result);
int fn_800260C8(int a);
u8 fn_80026458(void* p, u32 size); // the checksum is good
// save_buffer.cpp: the save data buffer.
extern u8 lbl_8031CF80[];
}
u8* SaveGetSlot(int slot);

// The last result, with -124 counted as success.
static inline int LastResult() {
    return lbl_804D79D8 == -0x7C ? 0 : lbl_804D79D8;
}

MemoryCardStateLoad::MemoryCardStateLoad(int chan, const char* fileName, int slot,
                                         Callback callback) {
    strcpy(mFileName, fileName);
    mSlot = slot;
    mCallback = callback;
    if (!lbl_804D798C) {
        return;
    }
    mStep = 0;
    fn_80025650(chan);
}

void MemoryCardStateLoad::Update() {
    if (!lbl_804D798C) {
        {
            u8* slot = SaveGetSlot(mSlot);
            MemReader reader(slot, -1);
            mCallback(0, &reader);
        }
        delete this;
        return;
    }
    switch (mStep) {
    case 0: {
        int result = fn_80025660();
        if (result == 0) {
            if (fn_80025834(mFileName) == -1) {
                result = -4;
            } else {
                fn_80025C6C(mFileName, 0, 0x6000, lbl_8031CF80);
                mStep = 1;
                break;
            }
        }
        Finish(result);
        break;
    }
    case 1: {
        int result = fn_80025CE8();
        if (result == 0) {
            if (!fn_80026458(lbl_8031CF80, 0x6000)) {
                result = -0x7E;
            } else if (strcmp((char*)lbl_8031CF80 + 0x5840, lbl_800F4340) != 0) {
                result = -0x7F;
            } else {
                fn_80025C6C(mFileName, 0x6000, 0x1A000, lbl_8031CF80 + 0x6000);
                mStep = 2;
                break;
            }
        }
        Finish(result);
        break;
    }
    case 2: {
        int result = fn_80025CE8();
        if (result == 0) {
            u8* slots = lbl_8031CF80 + 0x6000;
            if (fn_80026458(slots, 0x1A000)) {
                mStep = 4;
            } else {
                fn_80025C6C(mFileName, 0x20000, 0x1A000, slots);
                mStep = 3;
            }
            break;
        }
        Finish(result);
        break;
    }
    case 3: {
        int result = fn_80025CE8();
        if (result == 0) {
            if (!fn_80026458(lbl_8031CF80 + 0x6000, 0x1A000)) {
                result = -0x7E;
            } else {
                result = -0x7C;
            }
        }
        Finish(result);
        break;
    }
    case 4:
        fn_800257D8();
        if (fn_800260C8(0) == -1) {
            break;
        }
        switch (LastResult()) {
        case 0:
        case -0x7C:
        case -0x7E:
        case -0x7F: {
            u8* slot = SaveGetSlot(mSlot);
            MemReader reader(slot, -1);
            mCallback(LastResult(), &reader);
            break;
        }
        default:
            mCallback(LastResult(), 0);
            break;
        }
        delete this;
        break;
    }
}

void MemoryCardStateLoad::Finish(int result) {
    if (result != -1) {
        mStep = 4;
        fn_800260B8(result);
    }
}
