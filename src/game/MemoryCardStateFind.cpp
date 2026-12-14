// main.dol 0x80026C24-0x80026FA8: MemoryCardStateFind, listing this game's
// save files on the memory card.
#include "game/main/MemoryCard.h"

extern "C" {
char* strcpy(char* dst, const char* src);
unsigned long strlen(const char* s);
int strcmp(const char* a, const char* b);
int memcmp(const void* a, const void* b, unsigned long n);
}

// The part of CARDStat used here (dolphin/card.h).
struct CardStat {
    /* 0x00 */ char fileName[0x20];
    /* 0x20 */ u32 length;
    /* 0x24 */ u32 time;
    /* 0x28 */ u8 gameName[4];
    /* 0x2C */ u8 company[2];
    /* 0x2E */ u8 _2E[0x6C - 0x2E];
};
extern "C" s32 CARDGetStatus(s32 chan, s32 fileNo, CardStat* stat);

MemoryCardStateFind::MemoryCardStateFind(int chan, const char* fileName, Callback callback,
                                         int exact) {
    mStep = 0;
    strcpy(mFileName, fileName);
    mExact = exact;
    mCount = 0;
    mCallback = callback;
    fn_80025650(chan);
}

void MemoryCardStateFind::Update() {
    switch (mStep) {
    case 0:
        int result = fn_80025660();
        if (result == -1) {
            return;
        }
        if (result == 0) {
            Find();
        } else {
            mCallback(result, 0, 0);
        }
        delete this;
        break;
    }
}

void MemoryCardStateFind::Find() {
    CardStat stat;
    for (int i = 0; i < 127; i++) {
        if (CARDGetStatus(lbl_804D79B8, i, &stat) != 0) {
            continue;
        }
        if (!fn_80023E78((const char*)stat.company, (const char*)stat.gameName)) {
            continue;
        }
        bool match;
        if (mExact == 0) {
            match = memcmp(mFileName, stat.fileName, strlen(mFileName)) == 0;
        } else {
            match = strcmp(mFileName, stat.fileName) == 0;
        }
        if (!match) {
            continue;
        }
        strcpy(mFiles[mCount].mName, stat.fileName);
        mFiles[mCount].mTime = stat.time;
        mCount++;
        if (mCount >= 10) {
            break;
        }
    }
    if (mCount > 0) {
        // (debug output of the list, compiled out)
        for (int j = 0; j < mCount; j++) {
        }
    }
    mCallback(mCount > 0 ? 0 : -4, mFiles, mCount);
}
