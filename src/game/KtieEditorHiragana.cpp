// main.dol 0x80020638-0x800207C4: KtieEditorHiragana, the hiragana mode of
// the keypad editor. Its reels: stock phrases and punctuation on the first
// keys, then the kana rows.
#include "game/main/KtieEditor.h"

static const char* const sReel0[] = {"\201\341", "\203I\201[\203P\201[", "\202\240\202\350\202\252\202\306\202\244", "\202\275\202\267\202\257\202\304\201[", "\202\251\202\335\202\263\202\334\201`", "\201\343", "\201\342", "\201\340", "\201\337", 0};
static const char* const sReel1[] = {"\202\301", "\201[", "\201`", "\201d", 0};
static const char* const sReel2[] = {"\201H", "\201I", "\201B", "\201@", 0};
static const char* const sReel3[] = {"\202\240", "\202\242", "\202\244", "\202\246", "\202\250", 0};
static const char* const sReel4[] = {"\202\251", "\202\253", "\202\255", "\202\257", "\202\261", 0};
static const char* const sReel5[] = {"\202\263", "\202\265", "\202\267", "\202\271", "\202\273", 0};
static const char* const sReel6[] = {"\202\275", "\202\277", "\202\302", "\202\304", "\202\306", 0};
static const char* const sReel7[] = {"\202\310", "\202\311", "\202\312", "\202\313", "\202\314", 0};
static const char* const sReel8[] = {"\202\315", "\202\320", "\202\323", "\202\326", "\202\331", 0};
static const char* const sReel9[] = {"\202\334", "\202\335", "\202\336", "\202\337", "\202\340", 0};
static const char* const sReel10[] = {"\202\342", "\202\344", "\202\346", 0};
static const char* const sReel11[] = {"\202\347", "\202\350", "\202\351", "\202\352", "\202\353", 0};
static const char* const sReel12[] = {"\202\355", "\202\360", "\202\361", 0};

static const char* const* sReels[4][4] = {
    {sReel0, sReel3, sReel4, sReel5},
    {sReel1, sReel6, sReel7, sReel8},
    {sReel2, sReel9, sReel10, sReel11},
    {KtieEditorReelWord::sEmptyReel, KtieEditorReelWord::sEmptyReel, sReel12, KtieEditorReelWord::sEmptyReel},
};

KtieEditorHiragana::KtieEditorHiragana() {
    gKtieModeConfig[0] = 2;
    gKtieModeConfig[1] = 2;
    gKtieModeConfig[2] = 0;
}

bool KtieEditorHiragana::IsReady() {
    if (gKtieKana == 1) {
        return gKtieCol == 0 && gKtieRow == 0;
    }
    return false;
}

const char* const* KtieEditorHiragana::GetReel(s8 row, s8 col) {
    return sReels[row][col];
}
