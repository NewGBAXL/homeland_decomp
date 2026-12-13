// The god's game settings (server): a switch menu of the host options
// (subtitles, background music, the volume and a fourth flag), opened by
// MenuGodGame.cpp's settings item. The game items themselves and their
// keyboard callbacks belong to MenuGodGame.cpp's file (they address its
// .bss from its base and follow its __sinit). Names are placeholders.
// NONMATCHING: OpenGameSettings and the switch callbacks address
// sSettings from this file's .bss base (several separate statics in the
// original, one struct here). OpenGameSettings also hoists `li r3,0x44`
// (operator new's size) to the top, so its temps avoid r3; ours puts sFlag3's
// in r3 (autowrap had no candidates).
#include "types.h"
#include "game/common.h"
#include "game/SCreature.h"
#include "game/GodState.h"
#include "game/main/Frame.h"
#include "game/main/Menu.h"
#include "game/main/Pad.h"
#include "game/main/Sheet.h"
#include "game/GodGameMenu.h"

extern "C" {
char* strcpy(char* dst, const char* src);
char* strcat(char* dst, const char* src);
void fn_80012418(void* frame);
void fn_80028DB4(int volume);               // sets the music volume
void fn_80029D50(int sound);                // stops a sound
void fn_80029A78(int sound, int volume, int pan, int a, int b, int c);
void fn_8001B56C(int value, char* out);     // a number's text
extern s32 lbl_804D7B70; // the music volume (0..127)
extern s8 lbl_804D6DFB;  // the host options
extern s8 lbl_804D6DFC;
extern s8 lbl_804D6DFD;
extern s8 lbl_804D6DFF;
}
extern const char* const lbl_4_rodata_263C0[];
extern const char* const lbl_4_rodata_263C4[];
extern const char* const lbl_4_rodata_263C8[];
extern const char* const lbl_4_rodata_263CC[];
extern "C" {
extern const char* const lbl_804D95B8[];
extern const char* const lbl_804D95BC[];
extern const char* const lbl_804D95C0[];
extern const char* const lbl_804D95C4[];
extern const char* const lbl_804D95C8[];
extern const char* const lbl_804D95CC[];
extern const char* const lbl_804D95D0[];
extern const char* const lbl_804D95D4[];
extern const char* const lbl_804D95D8[];
}

// The account ID frame (FrameAccountID.cpp).
class FrameAccountID : public Frame {
public:
    FrameAccountID();
    virtual ~FrameAccountID();
    virtual void Update();
    virtual void Draw();
};

// A point with constructors: copied as a word, returned through memory.
struct SetPos : public MenuPoint {
    SetPos(u16 px, u16 py) {
        x = px;
        y = py;
    }
    SetPos(const SetPos& o) {
        *(u32*)this = *(const u32*)&o;
    }
};

// A message menu (main.dol MenuText; RelMenu.h has it, which can't be
// included here).
class MenuText : public Menu {
public:
    typedef int (*Callback)(void* user, int result);
    MenuText(const MenuPoint& pos, void* user, MenuStack* stack, Callback callback, s16 delay);
    static SetPos Place(MenuPoint pos, const char* text, int fontSize);
    static int TextHeight(const char* text, int fontSize);
    static int TextWidth(const char* text, int fontSize);

    /* 0x10 */ char mText[0xB8];
    u8 unkC8[0xE0 - 0xC8];
};

void SwitchSetting(MenuSwitch* menu, void* user, int sel, u32 dir);
void DrawSetting(MenuSwitch* menu, void* user, int index, const MenuPoint& pos);
int ConfirmSettings(MenuSwitch* menu, void* user, int sel);
int CancelSettings(MenuSwitch* menu, void* user);
void OnSettingsClosed(MenuSwitch* menu);

static const MenuSwitch::Desc sSettingsDesc = {
    {4, 0x14, 0x114, 0x6C, 4, 1},
    SwitchSetting,
    DrawSetting,
    ConfirmSettings,
    CancelSettings,
};
static const u8 sFrameHidden[1] = {0x40};

// The settings being edited (separate statics: the original addresses them
// from this file's .bss base).
static SetPos sPos = SetPos(0xB9, 0xAA);
static SetPos sNoticePos = SetPos(0x140, 0xA0);
static FrameAccountID* sAccount;
static int sOldVolume;
static int sVolume; // 0..100
static s8 sOldMusic;
static s8 sMusic;
static s8 sFlag3;
static s8 sSubtitles;


void OpenGameSettings(MenuStack* stack) {
    static u8 sSettingsEnabled[4] = {1, 1, 1, 1};
    int volume = (lbl_804D7B70 * 100 + 99) / 127;
    sSubtitles = lbl_804D6DFF != 0;
    sMusic = sOldMusic = lbl_804D6DFB != 0;
    sVolume = sOldVolume = volume;
    sFlag3 = lbl_804D6DFD != 0;
    new MenuSwitch(sPos, 0, stack, &sSettingsDesc, OnSettingsClosed, sSettingsEnabled);
    sAccount = new FrameAccountID();
}

void DrawSetting(MenuSwitch* menu, void* user, int index, const MenuPoint& pos) {
    menu->BeginText();
    switch (index) {
    case 0:
        fn_8002DF28(pos.x, pos.y, 0, lbl_4_rodata_263C0[0]);
        fn_8002DF28(pos.x + 0x82, pos.y, 0, sSubtitles ? lbl_804D95D0[0] : lbl_804D95D4[0]);
        break;
    case 1:
        fn_8002DF28(pos.x, pos.y, 0, lbl_4_rodata_263C4[0]);
        fn_8002DF28(pos.x + 0x82, pos.y, 0, sMusic ? lbl_804D95C4[0] : lbl_804D95C8[0]);
        break;
    case 2: {
        fn_8002DF28(pos.x, pos.y, 0, lbl_4_rodata_263C8[0]);
        char text[0x80];
        strcpy(text, sVolume >= 5 ? lbl_804D95BC[0] : lbl_804D95B8[0]);
        if (sVolume < 10) {
            strcat(text, lbl_804D95B8[0]);
            fn_8001B56C(sVolume, text + 4);
        } else {
            strcat(text, lbl_804D95D8[0]);
            fn_8001B56C(sVolume, text + 4);
        }
        strcat(text, sVolume <= 0x5F ? lbl_804D95C0[0] : lbl_804D95B8[0]);
        fn_8002DF28(pos.x + 0x82, pos.y, 0, text);
        break;
    }
    case 3:
        fn_8002DF28(pos.x, pos.y, 0, lbl_4_rodata_263CC[0]);
        fn_8002DF28(pos.x + 0x82, pos.y, 0, sFlag3 ? lbl_804D95C4[0] : lbl_804D95C8[0]);
        break;
    }
}

void SwitchSetting(MenuSwitch* menu, void* user, int sel, u32 dir) {
    switch (sel) {
    case 0:
        switch (dir) {
        case 1:
        case 2:
            if (!sSubtitles) {
                sSubtitles = 1;
                fn_80029D18(4);
            }
            break;
        case 3:
        case 4:
            if (sSubtitles) {
                sSubtitles = 0;
                fn_80029D18(4);
            }
            break;
        }
        break;
    case 1:
        switch (dir) {
        case 1:
        case 2:
            if (!sMusic) {
                sMusic = 1;
                fn_80029D50(0x21C);
                fn_80029A78(0x21C, 100, 0x40, 0, 0, 0);
            }
            break;
        case 3:
        case 4:
            if ((int)(u8)sMusic == 1) {
                sMusic = 0;
                fn_80029D50(0x21C);
            }
            break;
        }
        break;
    case 2:
        switch (dir) {
        case 1:
        case 2:
            if (sVolume <= 0x5F) {
                sVolume += 5;
                fn_80028DB4(sVolume);
                fn_80029D18(4);
            }
            break;
        case 3:
        case 4:
            if (sVolume >= 5) {
                sVolume -= 5;
                fn_80028DB4(sVolume);
                fn_80029D18(4);
            }
            break;
        }
        break;
    case 3:
        switch (dir) {
        case 1:
        case 2:
            if (!sFlag3) {
                sFlag3 = 1;
                fn_80029D18(4);
            }
            break;
        case 3:
        case 4:
            if ((int)(u8)sFlag3 == 1) {
                sFlag3 = 0;
                fn_80029D18(4);
            }
            break;
        }
        break;
    }
}

int ConfirmSettings(MenuSwitch* menu, void* user, int sel) {
    sAccount->mFlags |= sFrameHidden[0];
    lbl_804D6DFF = sSubtitles != 0;
    lbl_804D6DFB = sMusic != 0;
    lbl_804D6DFC = sVolume;
    lbl_804D6DFD = sFlag3 != 0;
    MenuPoint pos = MenuText::Place(sNoticePos, lbl_804D95CC[0], 0x14);
    MenuText* t = new MenuText(pos, 0, menu->mStack, 0, 0);
    strcpy(t->mText, lbl_804D95CC[0]);
    int h = MenuText::TextHeight(t->mText, *(u16*)((u8*)t->mFrame + 0x32));
    int w = MenuText::TextWidth(t->mText, *(u16*)((u8*)t->mFrame + 0x32));
    t->mFrame->SetSize(w, h);
    return 1;
}

int CancelSettings(MenuSwitch* menu, void* user) {
    sAccount->mFlags |= sFrameHidden[0];
    fn_80028DB4(sOldVolume);
    if (sOldMusic != sMusic) {
        if (sOldMusic) {
            fn_80029D50(0x21C);
            fn_80029A78(0x21C, 100, 0x40, 0, 0, 0);
        } else {
            fn_80029D50(0x21C);
        }
    }
    return 1;
}

#pragma push
#pragma optimization_level 1
void OnSettingsClosed(MenuSwitch* menu) {
    FrameAccountID* f = sAccount;
    if (!((f->mFlags >> 6) & 1)) {
        f->mFlags |= sFrameHidden[0];
    }
}
#pragma pop

static u8 sSettingsPlace; // unused
