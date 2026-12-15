// main.dol 0x80020B38-0x80020D54: the digit and symbol mode of the keypad
// editor (a KtieEditorReelWord). Its RTTI name and the last row of its reel
// table were overwritten by the fan translation's text, so the class name is
// a placeholder and the unit's .data can't match.
#include "game/main/KtieEditor.h"

class KtieEditorNumber : public KtieEditorReelWord {
public:
    KtieEditorNumber();
    virtual bool IsReady();
    virtual const char* const* GetReel(s8 row, s8 col);
};

static const char* const sReel0[] = {"\203{\203\213", "\202\261", "\202\251\202\242", 0};
static const char* const sReel1[] = {"\202\302", "\201[", "\201`", "\201d", 0};
static const char* const sReel2[] = {"\201H", "\201I", "\201B", "\201@", 0};
static const char* const sReel3[] = {"\202P", 0};
static const char* const sReel4[] = {"\202Q", 0};
static const char* const sReel5[] = {"\202R", 0};
static const char* const sReel6[] = {"\202S", 0};
static const char* const sReel7[] = {"\202T", 0};
static const char* const sReel8[] = {"\202U", 0};
static const char* const sReel9[] = {"\202V", 0};
static const char* const sReel10[] = {"\202W", 0};
static const char* const sReel11[] = {"\202X", 0};
static const char* const sReel12[] = {"\202O", 0};

static const char* const* sReels[4][4] = {
    {sReel0, sReel3, sReel4, sReel5},
    {sReel1, sReel6, sReel7, sReel8},
    {sReel2, sReel9, sReel10, sReel11},
    {KtieEditorReelWord::sEmptyReel, KtieEditorReelWord::sEmptyReel, sReel12, KtieEditorReelWord::sEmptyReel},
};

KtieEditorNumber::KtieEditorNumber() {
    if (!gKtieOptions[3] && gKtieOptions[1] && gKtieOptions[2]) {
        gKtieModeConfig[0] = gKtieDefaultMode;
        gKtieModeConfig[1] = 1;
        gKtieModeConfig[2] = 2;
    } else if (gKtieOptions[3] && gKtieOptions[1] && gKtieOptions[2]) {
        gKtieModeConfig[0] = gKtieDefaultMode;
        gKtieModeConfig[1] = gKtieDefaultMode;
        gKtieModeConfig[2] = 3;
    } else {
        gKtieModeConfig[0] = 3;
        gKtieModeConfig[1] = 3;
        gKtieModeConfig[2] = 0;
    }
}

bool KtieEditorNumber::IsReady() {
    if (gKtieKana == 2 && gKtieCol == 0 && gKtieRow >= 0 && gKtieRow <= 2) {
        return true;
    }
    return false;
}

const char* const* KtieEditorNumber::GetReel(s8 row, s8 col) {
    return sReels[row][col];
}
