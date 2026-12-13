// The god screens' base (server GodState): the name frame of the picked
// thing, the message and hint frames and the points panel, the fade, the
// cursor moved with the stick, picking the panel under it, and the god's
// menus: the command ring (the ring items of GodCmiRingChase.cpp), their
// button shortcuts, the start countdown menu and the game menu. Names are
// placeholders.
// NONMATCHING: register and branch-layout details (Exit 82%: the original
// addresses the two frame-flag bytes separately); .data: our MenuRing and
// GodCommandMenu vtables come out in the other order. OpenCommandMenu
// (96.7%): the MenuRing constructor's arguments are scheduled differently
// (the original materialises sEmpty first and &center last). Batch 60 tried
// the center by value (49%), a (const char*) cast on sEmpty, and autowrap.
#include "types.h"
static const u32 sRodataMask[2] = {0xEBEBEBE6, 0x10101010};
static const u32 sGodUnk[8] = {0x6000, 0x6000, 0xC000, 0x4000, 0x10000, 0x4000, 0x14000, 0xC000};
static const u32 sRodataHead[2] = {0, 0};
static const u32 sRodataHead6[2] = {6, 0};
#include "game/common.h"
#include "game/SCreature.h"
#include "game/GodState.h"
#include "game/GodFrames.h"
#include "game/main/Menu.h"
#include "game/main/Pad.h"
#include "game/GodRingItems.h"

extern "C" {
unsigned long strlen(const char* s);
void* fn_80015A68(MenuStack* stack);  // a menu is open
void fn_80015854(MenuStack* stack); // closes the menus
void fn_80021EEC(int a, const PlayerPad* pad);
void fn_80031240(int frames);      // starts a fade
void fn_80031268(void);
void fn_80030E50(int a, int b, int c);
void* fn_4_A1718(void* mem, s16 x, s16 y, const char* text); // the points panel (a FrameText)
GodZone* fn_4_57FA4(int zone);
int fn_4_145F4(void);
void fn_4_64E48(int a);
void fn_80029A78(int sound, int volume, int pan, int a, int b, int c);
extern int lbl_4_bss_53FAC; // the game's phase (placeholder)
extern int lbl_4_bss_53FB4;
extern int gWorldId;
extern int lbl_804D7984;
}
extern s8 sCooldown;                          // unk_09E528
extern const char* const lbl_4_rodata_262E8[]; // the countdown's title
u8 WorldQuery1();
// A menu point built in place.
struct Pt : public MenuPoint {
    Pt(u16 px, u16 py) {
        x = px;
        y = py;
    }
};
Pt RingCenter(GodState* s); // returned through a hidden pointer, like RelMenu.h's MenuPoint
class MenuGodGame;
MenuGodGame* OpenGodGameMenu(int mode); // MenuGodGame.cpp

// The god's pad (port 0).
extern const PlayerPad lbl_4_rodata_29E70 = {0};
// The frame flags set: hidden, closed.
static inline const u8* FrameHideFlag() {
    static const u8 kHide = 0x20;
    return &kHide;
}
static inline const u8* FrameCloseFlag() {
    static const u8 kClose = 0x40;
    return &kClose;
}
#define sFrameHide (FrameHideFlag())
#define sFrameClose (FrameCloseFlag())

static char sEmpty[] = ""; // the frames' and the ring's text

static FrameText* sCountdownTitle;
int lbl_4_bss_5A158; // the dungeon map shown

void GodState::Enter(GodSystem* owner) {
    mFrame = new FrameGodNameText(0x1E, 0x12C, sEmpty);
    mFrame->mFlags |= sFrameHide[0];
    void* mem = Frame::operator new(0x120);
    if (mem != 0) {
        mem = fn_4_A1718(mem, 0x14, 0x88, sEmpty);
    }
    mPanel = (Frame*)mem;
    mPanel->mFlags |= sFrameHide[0];
    mMessage = 0;
    m14 = 0;
    mHint = 0;
    mMenusOn = 1;
}

void GodState::Exit(GodSystem* owner) {
    mFrame->mFlags |= sFrameClose[0];
    CloseMenus();
    if (mMessage != 0) {
        mMessage->mFlags |= sFrameClose[0];
    }
    if (mHint != 0) {
        mHint->mFlags |= sFrameClose[0];
    }
    if (mPanel != 0) {
        mPanel->mFlags |= sFrameClose[0];
    }
}

void GodState::Tick() {
    if (sCooldown) {
        sCooldown--;
    }
    if (m14 >= 0) {
        m14--;
    } else if (mMessage != 0) {
        mMessage->mFlags |= sFrameClose[0];
        mMessage = 0;
    }
    if (mPanel != 0) {
        ScreenPos c;
        GetCursor(&c);
        Frame* p = mPanel;
        int px = p->mX;
        int cx = c.x;
        if (cx < 0xAA && px == 0x14) {
            p->Move(0x1F4, 0x88);
        } else if (cx > 0x1C2 && px == 0x1F4) {
            p->Move(0x14, 0x88);
        }
        if (WorldQuery1()) {
            mPanel->mFlags &= ~0x20;
        } else {
            mPanel->mFlags |= sFrameHide[0];
        }
    }
}

void GodState::Update(GodSystem* owner) {
    Tick();
    if (TickFade()) {
        return;
    }
    if (fn_80015A68((MenuStack*)((GodStateHandler*)owner)->m1BC) != 0) {
        return;
    }
    fn_80021EEC(1, &lbl_4_rodata_29E70);
    fn_80022DE0((PlayerPad*)&lbl_4_rodata_29E70);
    ScreenPos c;
    GetCursor(&c);
    s8 sx = fn_80022DE0((PlayerPad*)&lbl_4_rodata_29E70) ? (u8)lbl_8030A138[lbl_4_rodata_29E70.mPort].mStickX : 0;
    c.x = (f32)c.x + 0.08f * sx;
    s8 sy = fn_80022DE0((PlayerPad*)&lbl_4_rodata_29E70) ? (u8)lbl_8030A138[lbl_4_rodata_29E70.mPort].mStickY : 0;
    c.y = (f32)c.y - 0.08f * sy;
    if (c.x < 0) {
        c.x = 0;
    }
    if (c.x > 0x260) {
        c.x = 0x260;
    }
    if (c.y < 0) {
        c.y = 0;
    }
    if (c.y > 0x1C0) {
        c.y = 0x1C0;
    }
    SetCursor(&c);
    if (PadConfirmHeld((PlayerPad*)&lbl_4_rodata_29E70)) {
        OpenMenuIfIdle(owner);
    } else {
        HandleShortcuts();
    }
    if (mPicked != 0) {
        mPicked->mBlink = 0;
    }
    mPicked = PanelAt(&c);
    if (mPicked != 0) {
        ShowPanel(mPicked);
        mPicked->mBlink = 1;
        ScreenPos at;
        mPicked->GetPos(&at);
        ShowLabel(mPicked->Label(), at);
    } else {
        mFrame->mFlags |= sFrameHide[0];
    }
}

void GodState::UpdateTexts() {
    DrawLines();
    DrawPanels();
}

void GodState::FadeOut(void (*done)(int a, int b, void* data)) {
    fn_80031240(0xF);
    mNext = 0xF;
    mFadeDone = done;
}

u8 GodState::TickFade() {
    if (!mNext) {
        return 0;
    }
    mNext--;
    if (!mNext) {
        ((void (*)())mFadeDone)();
        fn_80031268();
        fn_80030E50(0, 1, 5);
    }
    return 1;
}

void GodState::ShowLabel(const char* text, ScreenPos at) {
    if (text == 0) {
        return;
    }
    mFrame->SetCode((int)text);
    if (text[0]) {
        Frame* f = mFrame;
        f->Move(at.x - (f->mRight - f->mX) / 2, at.y - (f->mBottom - f->mY) + 0x28);
        mFrame->mFlags &= ~0x20;
    } else {
        mFrame->mFlags |= sFrameHide[0];
    }
    ((FrameGodNameText*)mFrame)->Widen();
}

void GodState::OnZoneAdded(SZone* zone) {
    GodPanels97FC4(zone);
}

void GodState::OnZoneRemoved(SZone* zone) {}

void GodState::OnPlayerJoined(SCreature* player) {
    if (lbl_4_bss_53FAC != 0 && fn_4_145F4() == 1) {
        CloseMenus();
    }
}

void GodState::OnPlayerLeft(SCreature* player) {
    if (lbl_4_bss_53FAC != 0 && fn_4_145F4() == 1) {
        CloseMenus();
    }
}

void GodState::MenusOn2() {
    CloseMenus();
    mMenusOn = 1;
}

void GodState::MenusOff3() {
    CloseMenus();
    mMenusOn = 0;
}

void GodState::MenusOn4() {
    CloseMenus();
    mMenusOn = 1;
}

void GodState::MenusOff5() {
    CloseMenus();
    mMenusOn = 0;
}

void GodState::MenusOn6() {
    CloseMenus();
    mMenusOn = 1;
}

void GodState::MenusOff7() {
    CloseMenus();
    mMenusOn = 0;
}

int GodState::GameMenuMode() {
    if (!mMenusOn) {
        return 0;
    }
    if (lbl_4_bss_53FAC == 0) {
        return 1;
    }
    if (lbl_4_bss_53FB4 == 1) {
        return 2;
    }
    GodZone* z = fn_4_57FA4(0x102);
    int n = 0;
    if (z != 0) {
        n = ((SZone*)z)->CountPlayers();
    }
    if (gWorldId != -1 && n > 0) {
        return 3;
    }
    return 0;
}

int GodState::MenuKind() {
    if (!mMenusOn) {
        return 0;
    }
    if (lbl_4_bss_53FAC == 0) {
        return 1;
    }
    if (lbl_4_bss_53FB4 == 1) {
        int n = fn_4_145F4();
        int kind = 2;
        if (n > 0) {
            kind = 1;
        }
        return kind;
    }
    return 1;
}

void GodState::OpenMenuIfIdle(GodSystem* owner) {
    if (fn_80015A68((MenuStack*)((GodStateHandler*)owner)->m1BC) == 0 && lbl_804D7984 == 0) {
        OpenMenu();
    }
}

void GodState::OpenMenu() {
    CloseMenus();
    switch (MenuKind()) {
    case 0:
        break;
    case 1:
        OpenCommandMenu();
        break;
    case 2:
        OpenCountdownMenu();
        break;
    }
}

void GodState::CloseMenus() {
    if (sCountdownTitle != 0) {
        sCountdownTitle->mFlags |= sFrameClose[0];
        sCountdownTitle = 0;
    }
    fn_80015854((MenuStack*)gActingList.m1BC);
}

// GodState::ShowMessage; the other units call it by this name.
extern "C" void fn_4_99890(GodState* s, const char* text) {
    if (s->mMessage == 0) {
        s->mMessage = new FrameText(0x140, 0x12C, text, 1);
    }
    s->mMessage->SetCode((int)text);
    s->m14 = 0x46;
}

void GodState::ShowHint(const char* text) {
    if (mHint == 0) {
        mHint = new FrameText(text);
        mHint->Move(mHint->mX, 0x48);
    }
    mHint->SetCode((int)text);
}

void GodState::HideHint() {
    if (mHint != 0) {
        mHint->mFlags |= sFrameClose[0];
        mHint = 0;
    }
}

// Where the god's ring goes: at the cursor, kept on the screen.
Pt RingCenter(GodState* s) {
    struct Bounds {
        Bounds(f32 x0, f32 y0, f32 x1, f32 y1) {
            mX0 = x0;
            mY0 = y0;
            mX1 = x1;
            mY1 = y1;
        }
        f32 mX0, mY0, mX1, mY1;
    };
    ScreenPos c;
    gActingList.GetScreenCursor(&c);
    static Bounds sBounds(174.0f, 86.0f, 466.0f, 394.0f);
    if (c.x < sBounds.mX0) {
        c.x = sBounds.mX0;
    } else if (c.x > sBounds.mX1) {
        c.x = sBounds.mX1;
    }
    if (c.y < sBounds.mY0) {
        c.y = sBounds.mY0;
    } else if (c.y > sBounds.mY1) {
        c.y = sBounds.mY1;
    }
    return Pt(c.x, c.y);
}

// The ring items (GodCmiRingChase.cpp).
static GodCmiRingChargeSheet sChargeSheetItem;
static GodCmiRingGodTechnique sTechniqueItem;
static GodCmiRingDown sDownItem;
static GodCmiRingUp sUpItem;
static GodCmiRingChase sChaseItem;
static GodCmiRingTalk sTalkItem;

int OnCommandRingDone(GodState* s);

static MenuLayout sCommandLayout = {
    {&sUpItem, 0, &sTechniqueItem, &sChaseItem, &sDownItem, &sChargeSheetItem, &sTalkItem, 0},
    (void*)OnCommandRingDone,
    96.0f,
};
static MenuItemRing* sShortcuts[5] = {&sUpItem, &sTechniqueItem, &sChaseItem, &sChargeSheetItem, &sTalkItem};

int OnCountdownChosen(void* user, MenuFix* menu, int sel);
int OnCountdownCancel(void* user, MenuFix* menu);

static MenuFix::Strategy::Item sCountdownItems[7] = {
    {"\x82\x50\x82\x4F\x82\xD5\x82\xF1\x82\xB2\x82\xC9 \x82\xA9\x82\xA2\x82\xB5", OnCountdownChosen},
    {"\x82\x51\x82\x4F\x82\xD5\x82\xF1\x82\xB2\x82\xC9 \x82\xA9\x82\xA2\x82\xB5", OnCountdownChosen},
    {"\x82\x52\x82\x4F\x82\xD5\x82\xF1\x82\xB2\x82\xC9 \x82\xA9\x82\xA2\x82\xB5", OnCountdownChosen},
    {"\x82\x53\x82\x4F\x82\xD5\x82\xF1\x82\xB2\x82\xC9 \x82\xA9\x82\xA2\x82\xB5", OnCountdownChosen},
    {"\x82\x54\x82\x4F\x82\xD5\x82\xF1\x82\xB2\x82\xC9 \x82\xA9\x82\xA2\x82\xB5", OnCountdownChosen},
    {"\x82\x55\x82\x4F\x82\xD5\x82\xF1\x82\xB2\x82\xC9 \x82\xA9\x82\xA2\x82\xB5", OnCountdownChosen},
    {"\x82\xA2\x82\xDC\x82\xB7\x82\xAE \x82\xA9\x82\xA2\x82\xB5", OnCountdownChosen},
};
// MenuFix::Desc's layout (it derives from MenuGrid, which can't be
// initialized as an aggregate).
struct CountdownDesc {
    MenuGrid mGrid;
    const MenuFix::Strategy::Item* mItems;
    MenuFix::Strategy::CancelHandler mCancel;
};
static CountdownDesc sCountdownDesc = {
    {7, 0x14, 0x100, 0xB1, 7, 1},
    sCountdownItems,
    OnCountdownCancel,
};

// The god's command ring.
class GodCommandMenu : public MenuRing {
public:
    GodCommandMenu(const MenuPoint& center, void* user, MenuStack* stack)
        : MenuRing(center, user, stack, &sCommandLayout, 4, 1, Pt(0, 0), sEmpty) {}
    virtual ~GodCommandMenu();
};


void GodState::OpenCommandMenu() {
    fn_80029A78(0x14, 0x64, 0x40, 0, 0, 0);
    new GodCommandMenu(RingCenter(this), this, (MenuStack*)gActingList.m1BC);
}

void GodState::OnCommandMenuClosed() {}

int OnCommandRingDone(GodState* s) {
    s->CloseMenus();
    return 1;
}

void GodState::HandleShortcuts() {
    if (MenuKind() == 1) {
        for (u32 i = 0; i < 5; i++) {
            MenuItemRing* item = sShortcuts[i];
            u32 mask = item->m0;
            if (PadButtonsHeld((PlayerPad*)&lbl_4_rodata_29E70, mask) && strlen(item->GetLabel(this)) != 0 &&
                (u8)item->IsEnabled(this)) {
                fn_80029A78(0x14, 0x64, 0x40, 0, 0, 0);
                item->Run(this, 0);
                return;
            }
        }
    }
    GodZone* z = fn_4_57FA4(0x102);
    if (z != 0) {
        ((SZone*)z)->CountPlayers();
    }
    if (GameMenuMode() != 0 &&
        (u8)(fn_80022DE0((PlayerPad*)&lbl_4_rodata_29E70)
             ? (lbl_8030A138[lbl_4_rodata_29E70.mPort].mButtons >> 12) & 1
             : 0)) {
        OpenGodGameMenu(GameMenuMode());
    }
}

// The start countdown menu's place.
struct InitPt : public MenuPoint {
    InitPt(u16 px, u16 py) {
        MenuPoint t;
        t.x = px;
        t.y = py;
        *(u32*)this = *(u32*)&t;
    }
};
static InitPt sCountdownPos(0x78, 0x28);

void GodState::OpenCountdownMenu() {
    sCountdownTitle = new FrameText(sCountdownPos.x, sCountdownPos.y, lbl_4_rodata_262E8[0]);
    MenuPoint p;
    *(u32*)&p = *(u32*)&sCountdownPos;
    p.y += 0x24;
    new MenuFix(p, this, (MenuStack*)gActingList.m1BC, (const MenuFix::Desc*)&sCountdownDesc);
    fn_80029A78(0x14, 0x64, 0x40, 0, 0, 0);
}

int OnCountdownChosen(void* user, MenuFix* menu, int sel) {
    if (sel != 6) {
        fn_4_64E48((sel + 1) * 0x4650);
    } else {
        fn_4_64E48(0);
    }
    ((GodState*)user)->CloseMenus();
    return 3;
}

int OnCountdownCancel(void* user, MenuFix* menu) {
    ((GodState*)user)->CloseMenus();
    return 1;
}

GodCommandMenu::~GodCommandMenu() {
    if (gActingList.mState != 0) {
        ((GodState*)gActingList.mState)->OnCommandMenuClosed();
    }
}

void GodState::Cancel() {}
