// main.dol 0x80020950-0x80020B38: KtieEditorAlphabetL, the Latin letter mode
// of the keypad editor: a 4x4 grid of keys, each a string of two-byte cells
// (SJIS characters, or ASCII followed by a zero), with a second set for the
// shifted characters.
#include "game/main/KtieEditor.h"

static const u8 sKeyLength[4][4] = {
    {7, 8, 3, 3},
    {5, 3, 3, 3},
    {5, 4, 3, 4},
    {0, 0, 8, 0},
};

static const char* const sKeys[4][4] = {
    {"\201\224\201\220\201\223\201\225\201\226\201\227\201O", "\201|\201Q\201^\201{\201\201\201\217\201b\201`", "\202`\202a\202b", "\202c\202d\202e"},
    {"\201I\201H\201F\201G\201@", "\202f\202g\202h", "\202i\202j\202k", "\202l\202m\202n"},
    {"\201f\201h\201C\201D\201e", "\202o\202p\202q\202r", "\202s\202t\202u", "\202v\202w\202x\202y"},
    {"", "", "\201i\201j\201\203\201\204\201m\201n\201o\201p", ""},
};

static const char* const sShiftKeys[4][4] = {
    {"\201\224\201\220\201\223\201\225\201\226\201\227\201O", "\201|_\000\201^\201{\201\201\201\217\201b~\000", "\202`\202a\202b", "\202c\202d\202e"},
    {"\201I\201H\201F\201G\201@", "\202f\202g\202h", "\202i\202j\202k", "\202l\202m\202n"},
    {"'\000\042\000,\000.\000`\000", "\202o\202p\202q\202r", "\202s\202t\202u", "\202v\202w\202x\202y"},
    {"", "", "(\000)\000<\000>\000[\000]\000{\000}\000", ""},
};

KtieEditorAlphabetL::KtieEditorAlphabetL() {
    gKtieModeConfig[2] = 0;
    if (gKtieOptions[1] != 0 && gKtieOptions[2] != 0) {
        gKtieModeConfig[0] = gKtieDefaultMode;
        gKtieModeConfig[1] = gKtieDefaultMode;
    } else {
        gKtieModeConfig[0] = 0;
        gKtieModeConfig[1] = 3;
    }
}

u16 KtieEditorAlphabetL::GetChar(s8 col, s8 row, s8 index) {
    return ((const u16*)sKeys[row][col])[index];
}

u16 KtieEditorAlphabetL::ComposeChar(s8 col, s8 row, s8 index) {
    return ((const u16*)sShiftKeys[row][col])[index];
}

int KtieEditorAlphabetL::GetReelLength() {
    return sKeyLength[gKtieRow][gKtieCol];
}

int KtieEditorAlphabetL::GetReelWidth() {
    return 1;
}
