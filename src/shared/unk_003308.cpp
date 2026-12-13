// The error texts (client, alone and server): an error code's message
// (network errors from 1000 by number, the others by search; a text
// starting with '*' is shown with its number), the second table's, and
// the disc, memory card and network cable check. Placeholder names.
#include "types.h"
#ifdef MODULE_ALONE
#include "alone/unk_003308.h"
#endif
#ifdef MODULE_SERVER
#include "server/unk_003308.h"
#endif
#include "game/common.h"

extern "C" {
int sprintf(char* s, const char* format, ...);
s32 CARDProbeEx(s32 chan, s32* memSize, s32* sectorSize);
s16 AT_LinkUpStatus();
}
u8 DiscCheck();
s32 DiscGetDriveStatus();
extern "C" u8 fn_3_746E0(); // the network is in use (CNetStartupTask.cpp)

struct ErrorText {
    int mCode;
    char mText[0x100];
};

extern "C" {
extern const char lbl_3_rodata_5D78[56][0x80]; // the network errors (1000-1055)
extern const ErrorText lbl_3_rodata_3CF8[32];  // the other errors
extern const ErrorText lbl_3_rodata_7978[25];
}

// The error texts (generated from the asm).
#include "shared/ErrorTexts.inc"

static char sText[0x100];
static char sText2[0x104];
static char sFormat[] = "\x83\x47\x83\x89\x81\x5B\x83\x52\x81\x5B\x83\x68:[%d]\n%s";

// The message of an error code.
extern "C" const char* fn_3_3308(int code) {
    int shown = 0;
    const char* text = 0;
    if (code >= 1000) {
        if (code - 1000 < 0x38) {
            text = lbl_3_rodata_5D78[code - 1000];
            shown = code + 20000;
        }
    } else {
        for (int i = 0; i < 32; i++) {
            if (code == lbl_3_rodata_3CF8[i].mCode) {
                shown = code + 10000;
                text = lbl_3_rodata_3CF8[i].mText;
                break;
            }
        }
    }
    if (!text) {
        shown = code + 20000;
        text = lbl_3_rodata_5D78[0x37];
    }
    if (*text == '*') {
        sprintf(sText, sFormat, shown, text + 1);
        return sText;
    }
    return text;
}

#ifndef MODULE_ALONE
// The disc, memory card and network cable check (0: fine).
extern "C" int fn_3_33E0() {
    DiscCheck();
    switch (DiscGetDriveStatus()) {
    case 5:
        return 0x400;
    case -1:
    case 4:
    case 6:
    case 11:
        return 0x401;
    }
    if (CARDProbeEx(0, 0, 0) == -3) {
        return 0x402;
    }
    if (fn_3_746E0() && AT_LinkUpStatus() != 1) {
        return 0x404;
    }
    return 0;
}
#endif

extern "C" const char* fn_3_3480(int code) {
    const char* text = 0;
    for (int i = 0; i < 25; i++) {
        if (code == lbl_3_rodata_7978[i].mCode) {
            text = lbl_3_rodata_7978[i].mText;
            break;
        }
    }
    if (!text) {
        text = lbl_3_rodata_7978[-996].mText; // (sic)
    }
    if (*text == '*') {
        sprintf(sText2, sFormat, code + 30000, text + 1);
        return sText2;
    }
    return text;
}
