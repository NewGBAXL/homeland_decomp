// main.dol 0x800265A4-0x800267D8: helpers over the save data buffer at
// 0x8031CF80 (defined here): the four slot areas, clearing it, and the
// player name stored in it. Names are guesses.

#include "game/main/MemoryCard.h"

extern "C" {
// The save data buffer (memory card image).
u8 lbl_8031CF80[0x20000] __attribute__((aligned(32)));
void* fn_80024FBC(void);
void fn_80024FF0(void* p);
void* memset(void* dst, int c, unsigned long n);
unsigned long strlen(const char* s);
int strcmp(const char* a, const char* b);
}

void* MemoryCardState::operator new(unsigned long size) {
    return fn_80024FBC();
}

void MemoryCardState::operator delete(void* p) {
    fn_80024FF0(p);
}

u8* SaveGetSlot(int slot) {
    switch (slot) {
    case 0:
        return lbl_8031CF80 + 0x6000;
    case 1:
        return lbl_8031CF80 + 0xC000;
    case 2:
        return lbl_8031CF80 + 0x10000;
    case 3:
        return lbl_8031CF80 + 0x14000;
    }
    while (true) {}
}

void SaveClear() {
    memset(lbl_8031CF80, 0, 0x5870);
}

const char* SaveGetName() {
    char* name = (char*)lbl_8031CF80 + 0x20;
    lbl_8031CF80[0x3F] = 0;
    if (strlen(name) >= 0x20) {
        while (true) {}
    }
    char* def = (char*)lbl_8031CF80 + 0x5850;
    if (strcmp(name, def) != 0) {
        return def;
    }
    return name;
}
