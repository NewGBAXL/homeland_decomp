// main.dol 0x80026FA8-0x80027274: MemoryCardStateRemove, deleting a file
// from the memory card.
#include "game/main/MemoryCard.h"

extern "C" {
char* strcpy(char* dst, const char* src);
s32 CARDDelete(s32 chan, const char* fileName);
}

MemoryCardStateRemove::MemoryCardStateRemove(int chan, const char* fileName, Callback callback) {
    strcpy(mFileName, fileName);
    mCallback = callback;
    if (!lbl_804D798C) {
        return;
    }
    mStep = 0;
    fn_80025650(chan);
}

void MemoryCardStateRemove::Update() {
    if (!lbl_804D798C) {
        mCallback(0);
        delete this;
        return;
    }
    switch (mStep) {
    case 0:
        int result = fn_80025660();
        if (result == -1) {
            return;
        }
        if (result == 0) {
            Remove();
        } else {
            mCallback(result);
        }
        delete this;
        break;
    }
}

void MemoryCardStateRemove::Remove() {
    int result;
    if (fn_80025834(mFileName) >= 0) {
        result = CARDDelete(lbl_804D79B8, mFileName);
    } else {
        result = -4;
    }
    mCallback(result);
}
