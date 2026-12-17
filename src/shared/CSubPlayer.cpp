// A sub player (client): the second local player on the same console,
// summoned beside the main one. Placeholder names.
// NONMATCHING: all 18 functions written, 17 match. The constructor loads
// sInputMode with addi + lbz 0 in the original (ours folds the low half
// into the lbz). Tried: *sInputMode, a pointer or const u8& local, a u8
// local, a plain (non-static) or const array, a one-field struct read
// through an inline getter. .data scores 63% (not looked into).
#ifdef MODULE_ALONE
#define lbl_3_rodata_26B0C lbl_2_rodata_3A62C // link-all: the alone name (tools/linkall/map_nowhere.py)
#endif
#ifdef MODULE_ALONE
#define fn_3_1CED4 fn_2_389DC // link-all: the alone names (as include/alone/CControllablePlayer.h)
#define fn_3_1CEDC fn_2_389E4
#endif
#ifdef MODULE_ALONE
#define fn_3_1CFB0 fn_2_38AB8 // link-all: the alone names
#define fn_3_37ADC fn_2_52E2C
#define fn_3_37C1C fn_2_52F6C
#define fn_3_37C44 fn_2_52F94
#endif
#include "game/StateCCP.h"
#include "game/StateCC.h"
#include "game/MenuTechnique.h"
#include "game/RelMenu.h"
#include "game/common.h"

// The local player list (unk_037A84). Placeholder names.
struct LocalPlayers;
extern "C" {
LocalPlayers* fn_3_37ADC(int a);                          // the local player list
void fn_3_37C1C(LocalPlayers* list, CControllablePlayer* player); // adds a player
void fn_3_37C44(LocalPlayers* list, CControllablePlayer* player); // removes a player
MenuStack* fn_80015538(int player);                       // a player's menu stack (main.dol)
int fn_3_1CFB0(CControllablePlayer* player, MenuTechnique* menu, u8 id); // CControllablePlayer.cpp
int fn_3_1CED4(void* user);                               // CControllablePlayer.cpp
int fn_3_1CEDC(void* user);                               // CControllablePlayer.cpp
}
extern const char* const lbl_3_rodata_26B0C; // the balloon of an idle player (placeholder)

// A shortcut menu and its layout (MenuShortcut.cpp in main.dol).
struct MenuShortcutDesc {
    /* 0x00 */ u16 mCount;
    /* 0x02 */ u16 mFontSize;
    /* 0x04 */ u16 mWidth;
    /* 0x06 */ u16 mHeight;
    /* 0x08 */ s16 mRows;
    /* 0x0A */ s16 mCols;
    /* 0x0C */ s8* mUsable;
    /* 0x10 */ MenuItemShortcut** mTable;
    /* 0x14 */ int (*mCancel)(void* user);
};
class MenuShortcut : public Menu {
public:
    MenuShortcut(const MenuPoint& pos, void* user, MenuStack* stack, const MenuShortcutDesc* desc);
    virtual ~MenuShortcut();

    /* 0x10 */ u8 unk10[0x18];
    /* 0x28 */ u8 mShowButtons; // MenuStrategyShortcut::mShowButtons
    /* 0x29 */ u8 unk29[0xB];
};

// The status window of another creature (MenuStatusSub_Strategy.cpp).
class MenuStatusSub : public Menu {
public:
    MenuStatusSub(CCreature* creature, MenuStack* stack);

    /* 0x10 */ u8 unk10[0x10];
};

// The technique window of a sub player (MenuTechniqueSub.cpp).
class MenuTechniqueSub : public MenuTechnique {
public:
    MenuTechniqueSub(const MenuPoint& pos, CControllablePlayer* player, MenuStack* stack, SelectHandler onSelect,
                     CancelHandler onCancel);
    virtual ~MenuTechniqueSub();
    virtual Strategy* GetStrategy2();
    virtual Strategy* GetStrategy();

    /* 0x1C */ u8 unk1C[0x60 - 0x1C];
};

class MotionStateCCVanish : public MotionStateCCreature {
public:
    MotionStateCCVanish();

    /* 0x4 */ s16 mFrame;
};

class CSubPlayer : public CControllablePlayer {
public:
    CSubPlayer(int id, int a, int b, int c, int d, int e, s16 f, int type, int g);
    virtual ~CSubPlayer();
    virtual FlagAndValue* V88();
    virtual FlagAndValue* V8C();
    virtual void V90();
    virtual int VD0();
    virtual void VDC();
    virtual PlayerData* GetData();
    virtual void StartWalk();
    virtual void Walk(const Vec2* from, const Vec2* to, u8 a);
    virtual Menu* V11C();
    virtual Menu* V120();
    virtual Menu* OpenMainMenu();
    virtual Menu* V128();
    virtual u8 IsActing();

    void SetWaiting(u8 waiting);
};

extern CSubPlayer* gSubPlayer;
static u8 sInputMode[1] = {1}; // placeholder

// The two shortcut menus: the main one (status, techniques) and the one
// shown while bound (attack, defense, escape, techniques, status).
static CControllablePlayer::ActionMenuItemStatus sItemStatus;
static CControllablePlayer::ActionMenuItemTechnique sItemTechnique;
static CControllablePlayer::BindMenuItemAttack sItemAttack;
static CControllablePlayer::BindMenuItemDefense sItemDefense;
static CControllablePlayer::BindMenuItemEscape sItemEscape;

static MenuItemShortcut* sMainItems[2] = {&sItemStatus, &sItemTechnique};
static s8 sMainUsable[4] = {1, 1, 0, 0};
static MenuShortcutDesc sMainDesc = {2, 0x14, 0x74, 0x3E, 2, 1, sMainUsable, sMainItems, fn_3_1CED4};
static MenuItemShortcut* sBindItems[5] = {&sItemAttack, &sItemDefense, &sItemEscape, &sItemTechnique, &sItemStatus};
static s8 sBindUsable[8] = {1, 1, 1, 1, 1, 0, 0, 0};
static MenuShortcutDesc sBindDesc = {5, 0x14, 0x74, 0x83, 5, 1, sBindUsable, sBindItems, fn_3_1CEDC};

static inline MenuStack* MenuOf(CControllablePlayer* p) { return (MenuStack*)p->mMenu; }

// type (the caller's kind) is unused: a sub player is always 0x4012.
CSubPlayer::CSubPlayer(int id, int a, int b, int c, int d, int e, s16 f, int type, int g)
    : CControllablePlayer(id, 0x4012, a, b, c, d, e, f, (const u8*)g) {
    mDelayedHp = mHp;
    mDelayedPower = mPower;
    mDelayedMaxHp = GetMaxHp();
    mDelayedMaxPower = GetMaxPower();
    SetInputMode(sInputMode[0]);
    fn_3_37C1C(fn_3_37ADC(1), this);
    mMenu = fn_80015538(1);
}

void CSubPlayer::V90() {
    gSubPlayer = 0;
    fn_3_37C44(fn_3_37ADC(1), this);
    CControllablePlayer::V90();
}

void CSubPlayer::SetWaiting(u8 waiting) {
    if (waiting) {
        ChangeState(this, new (this) StateCCPWaitMessage);
    } else {
        ReturnToNormal();
    }
}

void CSubPlayer::VDC() {
    CControllablePlayer::VDC();
}

void CSubPlayer::StartWalk() {
}

void CSubPlayer::Walk(const Vec2* from, const Vec2* to, u8 a) {
}

Menu* CSubPlayer::OpenMainMenu() {
    GetBalloon()->Set(lbl_3_rodata_26B0C);
    MenuShortcut* menu = new MenuShortcut(MenuPoint(500, 0x178), this, MenuOf(this), &sMainDesc);
    menu->mShowButtons = 0;
    menu->mFrame->mWrap = 0;
    menu->mFrame->mStyle = 1;
    return menu;
}

Menu* CSubPlayer::V128() {
    GetBalloon()->Set(lbl_3_rodata_26B0C);
    MenuShortcut* menu = new MenuShortcut(MenuPoint(500, 0x13C), this, MenuOf(this), &sBindDesc);
    menu->mShowButtons = 0;
    menu->mFrame->mWrap = 0;
    menu->mFrame->mStyle = 1;
    return menu;
}

Menu* CSubPlayer::V11C() {
    return new MenuStatusSub(this, MenuOf(this));
}

Menu* CSubPlayer::V120() {
    return new MenuTechniqueSub(MenuPoint(0x16E, 0xEC), this, MenuOf(this), fn_3_1CFB0, 0);
}

u8 CSubPlayer::IsActing() {
    return 0;
}

// Vanishes (a packet handler; CSocketPS.cpp calls it by address).
#ifdef MODULE_ALONE
#define SubPlayerVanish fn_2_527A8
#else
#define SubPlayerVanish fn_3_377B4
#endif
extern "C" void SubPlayerVanish(CSubPlayer* player) {
    player->mActive49 = 0;
    player->m4B = 1;
    player->ChangeMotion(new ((CCreature*)player) MotionStateCCVanish);
}

CSubPlayer::~CSubPlayer() {
}

PlayerData* CSubPlayer::GetData() {
    return (PlayerData*)fn_3_37ADC(1);
}

int CSubPlayer::VD0() {
    return 0;
}

FlagAndValue* CSubPlayer::V8C() {
    return 0;
}

FlagAndValue* CSubPlayer::V88() {
    return 0;
}
