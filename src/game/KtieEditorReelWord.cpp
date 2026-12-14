// main.dol 0x800203F4-0x80020638: KtieEditorReelWord, the base of the keypad
// modes whose reels are lists of strings.
#include "game/main/KtieEditor.h"

extern "C" unsigned long strlen(const char* s);

const char* const KtieEditorReelWord::sEmptyReel[1] = {0};

u16 KtieEditorReelWord::GetChar(s8 col, s8 row, s8 index) {
    return *(u16*)GetReel(row, col)[index];
}

const char* KtieEditorReelWord::GetString(s8 col, s8 row, s8 index) {
    return GetReel(row, col)[index];
}

int KtieEditorReelWord::GetReelLength() {
    const char* const* reel = GetReel(gKtieRow, gKtieCol);
    int n;
    for (n = 0; reel[n] != 0; n++) {}
    return n;
}

int KtieEditorReelWord::GetReelWidth() {
    const char* const* reel = GetReel(gKtieRow, gKtieCol);
    int width = 0;
    for (int i = 0; reel[i] != 0; i++) {
        int len = strlen(reel[i]);
        if (len > width) {
            width = len;
        }
    }
    return width / 2;
}
