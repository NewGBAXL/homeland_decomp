// main.dol 0x800207C4-0x80020950: KtieEditorKatakana, the katakana mode of
// the keypad editor. Its reels: stock phrases and punctuation on the first
// keys, then the kana rows (as Hiragana, KtieEditorHiragana.cpp).
#include "game/main/KtieEditor.h"

static const char* const sReel0[] = {"\201\341", "\203I\201[\203P\201[", "\202\240\202\350\202\252\202\306\202\244", "\202\275\202\267\202\257\202\304\201[", "\202\251\202\335\202\263\202\334\201`", "\201\343", "\201\342", "\201\340", "\201\337", 0};
static const char* const sReel1[] = {"\203b", "\201[", "\201`", "\201d", 0};
static const char* const sReel2[] = {"\201H", "\201I", "\201B", "\201@", 0};
static const char* const sReel3[] = {"\203A", "\203C", "\203E", "\203G", "\203I", 0};
static const char* const sReel4[] = {"\203J", "\203L", "\203N", "\203P", "\203R", 0};
static const char* const sReel5[] = {"\203T", "\203V", "\203X", "\203Z", "\203\134", 0};
static const char* const sReel6[] = {"\203^", "\203`", "\203c", "\203e", "\203g", 0};
static const char* const sReel7[] = {"\203i", "\203j", "\203k", "\203l", "\203m", 0};
static const char* const sReel8[] = {"\203n", "\203q", "\203t", "\203w", "\203z", 0};
static const char* const sReel9[] = {"\203}", "\203~", "\203\200", "\203\201", "\203\202", 0};
static const char* const sReel10[] = {"\203\204", "\203\206", "\203\210", 0};
static const char* const sReel11[] = {"\203\211", "\203\212", "\203\213", "\203\214", "\203\215", 0};
static const char* const sReel12[] = {"\203\217", "\203\222", "\203\223", 0};

static const char* const* sReels[4][4] = {
    {sReel0, sReel3, sReel4, sReel5},
    {sReel1, sReel6, sReel7, sReel8},
    {sReel2, sReel9, sReel10, sReel11},
    {KtieEditorReelWord::sEmptyReel, KtieEditorReelWord::sEmptyReel, sReel12, KtieEditorReelWord::sEmptyReel},
};

KtieEditorKatakana::KtieEditorKatakana() {
    gKtieModeConfig[0] = 1;
    gKtieModeConfig[1] = 1;
    gKtieModeConfig[2] = 0;
}

bool KtieEditorKatakana::IsReady() {
    if (gKtieKana == 1) {
        return gKtieCol == 0 && gKtieRow == 0;
    }
    return false;
}

const char* const* KtieEditorKatakana::GetReel(s8 row, s8 col) {
    return sReels[row][col];
}
