// The config menu (client and alone): two on/off options, the music and
// sound volumes (0-100 in steps of 5, heard as they change) and (client)
// the bind permission switch, with the account ID shown meanwhile; OK
// stores them and says so, cancel puts the volumes back. Placeholder names.
// NONMATCHING: draft.
#include "types.h"
#ifdef MODULE_ALONE
#include "alone/unk_072470.h"
#endif
#include "game/common.h"
#include "game/main/Frame.h"
#include "game/main/Menu.h"

extern "C" {
char* strcpy(char* dst, const char* src);
char* strcat(char* dst, const char* src);
void fn_8001B56C(int value, char* out); // formats a number (main.dol)
void fn_80028CE0(int volume);           // the music volume
void fn_80028DB4(int volume);           // the sound volume
extern s8 lbl_804D6DFE;                 // the settings (main.dol)
extern s8 lbl_804D6DFF;
extern u8 lbl_804D6E00;
extern u8 lbl_804D6E01;
extern const char* const lbl_3_rodata_26F08; // the row labels
extern const char* const lbl_3_rodata_26F0C;
extern const char* const lbl_3_rodata_26F10;
extern const char* const lbl_3_rodata_26F14;
extern const char* lbl_804D95B8; // the texts (main.dol)
extern const char* lbl_804D95BC;
extern const char* lbl_804D95C0;
extern const char* lbl_804D95C4;
extern const char* lbl_804D95C8;
extern const char* lbl_804D95CC; // "saved"
extern const char* lbl_804D95D0;
extern const char* lbl_804D95D4;
extern const char* lbl_804D95D8;
}

// A menu showing a message (RelMenu.h's, MenuText_Strategy.cpp).
class MenuText : public Menu {
public:
    MenuText(const MenuPoint& pos, void* user, MenuStack* stack, int (*callback)(void* user, int result), s16 delay);
    static int TextHeight(const char* text, int fontSize);
    static int TextWidth(const char* text, int fontSize);

    /* 0x10 */ char mText[0xB8];
    /* 0xC8 */ u8 mStrategy[0x18]; // RelMenu.h
};

// MenuText::Place (MenuText_Strategy.cpp). Its MenuPoint is RelMenu.h's,
// which has constructors, so it is returned through a hidden pointer and the
// position is passed by address. This file's MenuPoint (main/Menu.h) has no
// constructors, so declaring Place with it here would pass the arguments in the
// wrong registers. Declared by its linker name with the real convention.
extern "C" void Place__8MenuTextF9MenuPointPCci(MenuPoint* out, const MenuPoint* pos, const char* text,
                                                int fontSize);

// A menu point built in place (as GodGameMenu.h's).
struct Point : public MenuPoint {
    Point(u16 px, u16 py) {
        x = px;
        y = py;
    }
    Point(const Point& other) { *(u32*)this = *(const u32*)&other; }
};

#ifndef MODULE_ALONE
class FrameAccountID : public Frame {
public:
    FrameAccountID();
    virtual ~FrameAccountID();
    virtual void Update();
    virtual void Draw();
};
#endif

extern "C" {
#ifndef MODULE_ALONE
void fn_3_730C4(void* user);                                                    // the bind switch
void fn_3_730E4(MenuSwitch* menu, void* user, int index, const MenuPoint& pos);
void fn_3_731F4(MenuSwitch* menu, void* user, int sel, u32 dir);
void fn_3_73290();
#endif
void fn_3_728C0(MenuSwitch* menu, void* user, int sel, u32 dir);
void fn_3_72560(MenuSwitch* menu, void* user, int index, const MenuPoint& pos);
int fn_3_72A94(MenuSwitch* menu, void* user, int sel);
int fn_3_72BC8(MenuSwitch* menu, void* user);
void fn_3_72C20(MenuSwitch* menu);
}

// The frames' closed flag.
static const u8 sClosed = 0x40;

#ifdef MODULE_ALONE
static Point sPos = Point(0xA0, 0x64); // (the narrower menu, centred)
#else
static Point sPos = Point(0x8C, 0x64);
#endif
static Point sSavedPos = Point(0x140, 0xA0);
#ifndef MODULE_ALONE
static FrameAccountID* sAccount;
#endif
static int sOldMusic;
static int sMusic;
static int sOldSound;
static int sSound;
static u8 sOption0;
static u8 sOption1;

#ifdef MODULE_ALONE
static const MenuSwitch::Desc sDesc = {{4, 0x14, 0x13C, 0x6C, 4, 1}, fn_3_728C0, fn_3_72560, fn_3_72A94, fn_3_72BC8};

extern "C" void fn_3_72470(MenuStack* stack) {
#else
static u8 sEnabled[8] = {1, 1, 1, 1, 0};
static const MenuSwitch::Desc sDesc = {{5, 0x14, 0x164, 0x83, 5, 1}, fn_3_728C0, fn_3_72560, fn_3_72A94, fn_3_72BC8};

extern "C" void fn_3_72470(MenuStack* stack, void* user) {
#endif
    sMusic = sOldMusic = lbl_804D6E00;
    sSound = sOldSound = lbl_804D6E01;
    sOption0 = lbl_804D6DFE != 0;
    sOption1 = lbl_804D6DFF != 0;
#ifdef MODULE_ALONE
    new MenuSwitch(sPos, 0, stack, &sDesc, fn_3_72C20, 0);
#else
    fn_3_730C4(user);
    new MenuSwitch(sPos, 0, stack, &sDesc, fn_3_72C20, sEnabled);
    sAccount = new FrameAccountID();
#endif
}

// The volume with its arrows.
static inline void VolumeText(char* text, const int& volume) {
    strcpy(text, volume >= 5 ? lbl_804D95BC : lbl_804D95B8);
    if (volume < 10) {
        strcat(text, lbl_804D95B8);
        fn_8001B56C(volume, text + 4);
    } else {
        strcat(text, lbl_804D95D8);
        fn_8001B56C(volume, text + 4);
    }
    strcat(text, volume <= 0x5F ? lbl_804D95C0 : lbl_804D95B8);
}

extern "C" void fn_3_72560(MenuSwitch* menu, void* user, int index, const MenuPoint& pos) {
    menu->BeginText();
    char text[0x80];
    switch (index) {
    case 0:
        fn_8002DF28(pos.x, pos.y, 0, lbl_3_rodata_26F08);
        fn_8002DF28(pos.x + 0xAA, pos.y, 0, sOption0 ? lbl_804D95C4 : lbl_804D95C8);
        break;
    case 1:
        fn_8002DF28(pos.x, pos.y, 0, lbl_3_rodata_26F0C);
        fn_8002DF28(pos.x + 0xAA, pos.y, 0, sOption1 ? lbl_804D95D0 : lbl_804D95D4);
        break;
    case 2:
        fn_8002DF28(pos.x, pos.y, 0, lbl_3_rodata_26F10);
        VolumeText(text, sMusic);
        fn_8002DF28(pos.x + 0xAA, pos.y, 0, text);
        break;
    case 3:
        fn_8002DF28(pos.x, pos.y, 0, lbl_3_rodata_26F14);
        VolumeText(text, sSound);
        fn_8002DF28(pos.x + 0xAA, pos.y, 0, text);
        break;
#ifndef MODULE_ALONE
    case 4:
        fn_3_730E4(menu, user, index, pos);
        break;
#endif
    }
}

extern "C" void fn_3_728C0(MenuSwitch* menu, void* user, int sel, u32 dir) {
    switch (sel) {
    case 0:
        switch (dir) {
        case 1:
        case 2:
            if (!sOption0) {
                sOption0 = 1;
                fn_80029D18(4);
            }
            break;
        case 3:
        case 4:
            if (sOption0) {
                sOption0 = 0;
                fn_80029D18(4);
            }
            break;
        }
        break;
    case 1:
        switch (dir) {
        case 1:
        case 2:
            if (!sOption1) {
                sOption1 = 1;
                fn_80029D18(4);
            }
            break;
        case 3:
        case 4:
            if (sOption1) {
                sOption1 = 0;
                fn_80029D18(4);
            }
            break;
        }
        break;
    case 2:
        switch (dir) {
        case 1:
        case 2:
            if (sMusic <= 0x5F) {
                sMusic += 5;
                fn_80028CE0(sMusic);
            }
            break;
        case 3:
        case 4:
            if (sMusic >= 5) {
                sMusic -= 5;
                fn_80028CE0(sMusic);
            }
            break;
        }
        break;
    case 3:
        switch (dir) {
        case 1:
        case 2:
            if (sSound <= 0x5F) {
                sSound += 5;
                fn_80028DB4(sSound);
                fn_80029D18(4);
            }
            break;
        case 3:
        case 4:
            if (sSound >= 5) {
                sSound -= 5;
                fn_80028DB4(sSound);
                fn_80029D18(4);
            }
            break;
        }
        break;
#ifndef MODULE_ALONE
    case 4:
        fn_3_731F4(menu, user, sel, dir);
        break;
#endif
    }
}

extern "C" int fn_3_72A94(MenuSwitch* menu, void* user, int sel) {
#ifndef MODULE_ALONE
    ((u8*)sAccount)[2] |= sClosed;
#endif
    lbl_804D6DFE = sOption0;
    lbl_804D6DFF = sOption1;
    lbl_804D6E00 = sMusic;
    lbl_804D6E01 = sSound;
#ifndef MODULE_ALONE
    fn_3_73290();
#endif
    MenuPoint from = sSavedPos;
    MenuPoint at;
    Place__8MenuTextF9MenuPointPCci(&at, &from, lbl_804D95CC, 0x14);
    MenuPoint pos = at;
    MenuText* text = new MenuText(pos, 0, menu->mStack, 0, 0);
    strcpy(text->mText, lbl_804D95CC);
    int height = MenuText::TextHeight(text->mText, text->mFrame->mFontSize);
    int width = MenuText::TextWidth(text->mText, text->mFrame->mFontSize);
    text->mFrame->SetSize(width, height);
    return 1;
}

extern "C" int fn_3_72BC8(MenuSwitch* menu, void* user) {
#ifndef MODULE_ALONE
    ((u8*)sAccount)[2] |= sClosed;
#endif
    fn_80028CE0(sOldMusic);
    fn_80028DB4(sOldSound);
    return 1;
}

// Whether a frame is closed (its flag byte's 0x40 bit).
static inline u8 IsClosed(const void* f) {
    return (((const u8*)f)[2] >> 6) & 1;
}

extern "C" void fn_3_72C20(MenuSwitch* menu) {
#ifndef MODULE_ALONE
    if (!IsClosed(sAccount)) {
        ((u8*)sAccount)[2] |= sClosed;
    }
#endif
}
