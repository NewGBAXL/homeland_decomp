// main.dol 0x800176F0-0x80017894: SysMsgSheet, the log of system messages:
// a hundred lines read back from the newest.
#include "game/main/Sheet.h"

SysMsgSheet gSysMsgSheet;

void SysMsgSheet::Load(u16 len, const char* text, int arg) {
    ChargeSheet::Load(len, text, arg);
}

const char* SysMsgSheet::GetLine(int i) {
    return ChargeSheet::GetLine(mHead - i - 1);
}

u16 SysMsgSheet::GetLine2(int i) {
    return ChargeSheet::GetLine2(mHead - i - 1);
}

char* SysMsgSheet::GetEntry(int i) {
    return mEntries[i];
}

int SysMsgSheet::GetCapacity() {
    return 100;
}

void SysMsgSheet::SetTag(int i, int tag) {
    mTags[i] = tag;
}

u16 SysMsgSheet::GetTag(int i) {
    return mTags[i];
}
