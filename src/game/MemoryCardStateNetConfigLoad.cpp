// main.dol 0x80027FC0-0x80028354: MemoryCardStateNetConfigLoad, reading the
// network settings file from the memory card.
#include "game/main/MemoryCard.h"

extern "C" {
// The game heap (unk_80017D84).
void* fn_800182A8(int heap, u32 size);
void fn_80018378(void* p);
// unk_80024F80: the card driver.
extern int lbl_804D79D8; // the last asynchronous result
void fn_800257D8(void);
void fn_800257FC(int fileNo, void* stat);
void fn_80025CC8(u16 fileNo, int offset, u32 length, void* buffer);
int fn_80025CE8(void);
void fn_800260B8(int result);
int fn_800260C8(int a);
int fn_800262B0(void); // the settings file's number, or -1
}

// The part of CARDStat used here (dolphin/card.h).
struct CardStat {
    /* 0x00 */ char fileName[0x20];
    /* 0x20 */ u32 length;
    /* 0x24 */ u8 _24[0x6C - 0x24];
};

// The last result, with -124 counted as success.
static inline int LastResult() {
    return lbl_804D79D8 == -0x7C ? 0 : lbl_804D79D8;
}

MemoryCardStateNetConfigLoad::MemoryCardStateNetConfigLoad(int chan, Callback callback) {
    mCallback = callback;
    mStep = 0;
    fn_80025650(chan);
    mData = 0;
}

MemoryCardStateNetConfigLoad::~MemoryCardStateNetConfigLoad() {
    if (mData) {
        fn_80018378(mData);
    }
}

void MemoryCardStateNetConfigLoad::Update() {
    switch (mStep) {
    case 0: {
        int result = fn_80025660();
        if (result == 0) {
            int fileNo = fn_800262B0();
            if (fileNo == -1) {
                mStep = 3;
            } else {
                CardStat stat;
                fn_800257FC(fileNo, &stat);
                mData = fn_800182A8(4, stat.length);
                mSize = stat.length;
                fn_80025CC8(fileNo, 0, stat.length, mData);
                mStep = 1;
            }
        } else {
            Finish(result);
        }
        break;
    }
    case 1:
        Finish(fn_80025CE8());
        break;
    case 2:
        fn_800257D8();
        if (fn_800260C8(0) == -1) {
            break;
        }
        switch (LastResult()) {
        case 0:
            mCallback(LastResult(), mData, mSize);
            break;
        default:
            mCallback(LastResult(), 0, 0);
            break;
        }
        delete this;
        break;
    case 3:
        fn_800257D8();
        mCallback(-0x7D, 0, 0);
        delete this;
        break;
    }
}

void MemoryCardStateNetConfigLoad::Finish(int result) {
    if (result != -1) {
        mStep = 2;
        fn_800260B8(result);
    }
}
