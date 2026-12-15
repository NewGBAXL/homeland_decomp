#ifndef GAME_MAIN_KTIEEDITOR_H
#define GAME_MAIN_KTIEEDITOR_H

// The phone-keypad ("keitai") text entry of main.dol: KtieEditor
// (KtieEditor.cpp) and its input modes, one TU each: KtieEditorReelWord
// (KtieEditorReelWord.cpp), KtieEditorHiragana (KtieEditorHiragana.cpp), KtieEditorKatakana
// (KtieEditorKatakana.cpp), KtieEditorAlphabetL (KtieEditorAlphabetL.cpp) and one more reel mode
// (ktie_editor_digits.cpp, whose RTTI name the fan translation overwrote). Class names
// come from their RTTI; method and member names are guesses. The editor
// state is static (globals in KtieEditor.cpp); the mode objects only carry a
// vtable.

// The cursor on the 4x4 grid of reels.
extern s8 gKtieCol; // lbl_804D7632
extern s8 gKtieRow; // lbl_804D7633
extern int gKtieKana; // lbl_804D7624: 1 while entering kana
extern s8 gKtieOptions[4];
extern int gKtieDefaultMode;
// Per-mode settings (KtieEditor.cpp's .data, initially -1).
extern int gKtieModeConfig[3];

class KtieEditor {
public:
    static void* operator new(unsigned long size);
    static void operator delete(void* p);
    KtieEditor();
    ~KtieEditor();

    virtual bool IsReady();
    // The character (SJIS) at position index of the reel at (col, row).
    virtual u16 GetChar(s8 col, s8 row, s8 index) = 0;
    // GetChar with a following (han)dakuten mark applied to the previous
    // character.
    virtual u16 ComposeChar(s8 col, s8 row, s8 index);
    virtual const char* GetString(s8 col, s8 row, s8 index);
    virtual int GetReelLength() = 0;
    virtual int GetReelWidth() = 0;
};

// A mode whose reels are null-terminated lists of strings.
class KtieEditorReelWord : public KtieEditor {
public:
    virtual u16 GetChar(s8 col, s8 row, s8 index);
    virtual const char* GetString(s8 col, s8 row, s8 index);
    virtual int GetReelLength();
    virtual int GetReelWidth();
    // The reel (a null-terminated list) at (col, row).
    virtual const char* const* GetReel(s8 row, s8 col) = 0;

    // An empty reel.
    static const char* const sEmptyReel[1];
};

class KtieEditorHiragana : public KtieEditorReelWord {
public:
    KtieEditorHiragana();
    virtual bool IsReady();
    virtual const char* const* GetReel(s8 row, s8 col);
};

class KtieEditorKatakana : public KtieEditorReelWord {
public:
    KtieEditorKatakana();
    virtual bool IsReady();
    virtual const char* const* GetReel(s8 row, s8 col);
};

class KtieEditorAlphabetL : public KtieEditor {
public:
    KtieEditorAlphabetL();
    virtual u16 GetChar(s8 col, s8 row, s8 index);
    // The shifted character.
    virtual u16 ComposeChar(s8 col, s8 row, s8 index);
    virtual int GetReelLength();
    virtual int GetReelWidth();
};

#endif
