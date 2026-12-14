// The world creation menu (server; RTTI "MenuWorldCreate" with its
// "MenuWorldCreateStrategy"): the new world's location, password, comment
// (two lines), start delay and repeat, each row with a help caption.
// Choosing a row opens its choices (a location list, text entry, or a
// fixed list); "OK" asks to confirm and calls back with the record, "back"
// asks to quit. The rows edit a static copy of the record (the server
// counterpart of the client's MenuWorldFilterStrategy). Placeholder names.
// NONMATCHING: Choose (96.6%: the yes/no position and case 5 scheduling),
// DrawItem (97.7%), the static
// initializer (81%) and the constructors (99%).
#include "types.h"
#include "game/common.h"
#include "game/main/Menu.h"
#include "game/main/Pad.h"

// A menu's stack, read through a call (loaded before the points are built).
static inline MenuStack* MenuStackOf(Menu* menu) { return menu->mStack; }

extern "C" {
int sprintf(char* s, const char* format, ...);
char* strcpy(char* dst, const char* src);
MenuStack* fn_80015538(int port); // the player's menu stack (main.dol)
void fn_8001BCF4(int kind, int port, void (*onChange)(), void (*onDone)(int result), int a, char* text, int c,
                 int d);       // start text entry (main.dol)
void fn_8001BF98(int port);    // end text entry (main.dol)
const char* fn_8001C28C();     // the text entered so far (main.dol)
void fn_8001B854(char** lines, int count, int width, const char* text); // splits text into lines (main.dol)
extern s16 lbl_804D58A8;       // text entry window position (main.dol)
extern s16 lbl_804D58AA;
extern u8 lbl_804D7639;
extern TextColor lbl_804D5C98; // value colour
int fn_4_E02A0(int world);         // the world's group (placeholder)
unsigned long fn_4_E0268();        // number of groups (placeholder)
const char* fn_4_E0308(int world); // the world's name (placeholder)
const char* fn_4_E0340(int group); // the group's name (placeholder)
void fn_4_5570(const MenuPoint& pos, void* user, MenuStack* stack, void (*onPick)(void* user, int world),
               int a); // opens the location list (placeholder)
}
// The delay choices' labels (another unit's rodata).
extern const char* const lbl_4_rodata_262C8;
extern const char* const lbl_4_rodata_262CC;
extern const char* const lbl_4_rodata_262D0;
extern const char* const lbl_4_rodata_262D4;
extern const char* const lbl_4_rodata_262D8;
extern const char* const lbl_4_rodata_262DC;
extern const char* const lbl_4_rodata_262E0;
extern const char* const lbl_4_rodata_262E4; // no password

// The host units' unreferenced file statics (as in SerLoaderLinear).
static u32 sRed = 0xA40025FF;
static u32 sYellow = 0xFFD63FFF;
static u32 sGreen = 0x67CC67FF;
static u8 sUnkC = 1;
static f64 sUnk10 = 3.0;
static f64 sUnk18 = 0.5;

// The rows' labels and help texts.
static const char* sRowLabels[9] = {
    "\x82\xB5\x82\xE5\x82\xB4\x82\xA2\x82\xBF\x81" "F", // location:
    "\x82\xA0\x82\xA2\x82\xB1\x82\xC6\x82\xCE\x81" "F", // password:
    "\x83R\x83\x81\x83\x93\x83g\x81" "F",               // comment:
    "",
    "\x83X\x83^\x81[\x83g\x81" "F",                     // start:
    "\x82\xAD\x82\xE8\x82\xA9\x82\xA6\x82\xB5\x81" "F", // repeat:
    "",
    "\x82\xB1\x82\xEA\x82\xC5\x82n\x82j",               // OK
    "\x82\xE0\x82\xC7\x82\xE9",                         // back
};
static const char* sCreateHelp[9] = {
    "\x83z\x81[\x83\x80\x83\x89\x83\x93\x83h\x82\xF0\x82\xC2\x82\xAD\x82\xE9 \x82\xA0\x82\xC8\x82\xBD\x82\xCC\x83Q\x81[\x83\x80\x83L\x83\x85\x81[\x83u\x82\xAA \x82\xA0\x82\xE9\x82\xC6\x82\xB1\x82\xEB",
    "\x82\xB1\x82\xCC\x82\xA0\x82\xA2\x82\xB1\x82\xC6\x82\xCE\x82\xF0 \x82\xB5\x82\xC1\x82\xC4\x82\xA2\x82\xE9\x82\xD0\x82\xC6\x82\xBE\x82\xAF\x82\xAA\x0A\x82\xA0\x82\xC8\x82\xBD\x82\xCC\x83z\x81[\x83\x80\x83\x89\x83\x93\x83h\x82\xC9 \x82\xCD\x82\xA2\x82\xEA\x82\xE9\x82\xE6\x82\xA4\x82\xC9\x82\xB5\x82\xDC\x82\xB7",
    "\x82\xA0\x82\xC8\x82\xBD\x82\xCC\x83z\x81[\x83\x80\x83\x89\x83\x93\x83h\x82\xCC \x82\xB6\x82\xB1\x82\xB5\x82\xE5\x82\xA4\x82\xA9\x82\xA2",
    "",
    "\x82\xB6\x82\xC1\x82\xB3\x82\xA2\x82\xC9 \x82\xDA\x82\xA4\x82\xAF\x82\xF1\x82\xAA \x82\xC5\x82\xAB\x82\xE9\x82\xE6\x82\xA4\x82\xC9\x82\xC8\x82\xE9\x82\xDC\x82\xC5\x82\xCC \x82\xDC\x82\xBF\x82\xB6\x82\xA9\x82\xF1",
    "\x82\xDA\x82\xA4\x82\xAF\x82\xF1\x82\xAA \x82\xA8\x82\xED\x82\xE8\x82\xF0\x82\xDE\x82\xA9\x82\xA6\x82\xBD\x82\xC6\x82\xAB\x0A\x82\xB7\x82\xAE\x82\xC9\x82\xDC\x82\xBD \x83z\x81[\x83\x80\x83\x89\x83\x93\x83h\x82\xF0\x82\xC2\x82\xAD\x82\xC1\x82\xC4 \x82\xCD\x82\xB6\x82\xDF\x82\xE9\x82\xA9\x82\xC7\x82\xA4\x82\xA9",
    "",
    "\x82\xB1\x82\xCC\x82\xB9\x82\xC1\x82\xC4\x82\xA2\x82\xC5 \x82\xA0\x82\xC8\x82\xBD\x82\xCC\x83z\x81[\x83\x80\x83\x89\x83\x93\x83h\x82\xF0 \x82\xC2\x82\xAD\x82\xE8\x82\xDC\x82\xB7",
    "\x83z\x81[\x83\x80\x83\x89\x83\x93\x83h\x82\xF0\x82\xC2\x82\xAD\x82\xE7\x82\xB8\x82\xC9 \x82\xD6\x82\xE2\x82\xC9\x82\xE0\x82\xC7\x82\xE8\x82\xDC\x82\xB7",
};

// The world's record (SSocketMS.h's MsWorldRecord, whose header clashes
// with Frame.h).
struct MsWorldRecord {
    /* 0x00 */ s16 location;
    /* 0x02 */ char password[0x11];
    /* 0x13 */ char comment[0x65];
    /* 0x78 */ int startDelay;
    /* 0x7C */ bool repeat;
};

typedef void (*WorldCreatedCallback)(void* ctx, const MsWorldRecord* world);
typedef void (*WorldCancelCallback)(void* ctx);

// The shortcut frame of the menu (main.dol MenuFrameWorldCreate.cpp).
class MenuFrameWorldCreate : public MenuFrameDiscrete {
public:
    MenuFrameWorldCreate(const MenuPoint& pos, const MenuShortcutDesc* desc, Menu* menu, MenuStrategy* strategy) {
        Init(pos, desc, menu, strategy);
    }
    void Init(const MenuPoint& pos, const MenuShortcutDesc* desc, Menu* menu, MenuStrategy* strategy);

    virtual ~MenuFrameWorldCreate();
    virtual void Draw();
    virtual int Input(PlayerPad* pad);
    virtual void DrawCursor();
    virtual void DrawBar(const MenuPos& pos);
};

class MenuWorldCreate;

// A MenuPoint built in place (main.dol's MenuPoint has no constructor).
struct Point : MenuPoint {
    Point(u16 ax, u16 ay) {
        x = ax;
        y = ay;
    }
};

class MenuWorldCreateStrategy : public MenuStrategy {
public:
    MenuWorldCreateStrategy(MenuWorldCreate* menu, void* ctx, WorldCreatedCallback done, WorldCancelCallback cancel);
    ~MenuWorldCreateStrategy();

    void ShowHelp(int sel);

    virtual int Input(int sel, PlayerPad* pad);
    virtual void DrawItem(int index, const MenuPoint& pos, MenuFrame* frame) const;
    virtual int Choose(int sel);

    static void OnLocation(void* user, int location);
    static void OnPasswordChange();
    static void OnPasswordDone(int result);
    static void OnCommentChange();
    static void OnCommentDone(int result);
    static int OnDelay(void* user, MenuFix* menu, int sel);
    static int OnDelayCancel(void* user, MenuFix* menu);
    static int OnRepeat(void* user, MenuFix* menu, int sel);
    static int OnConfirm(void* user, int choice);
    static int OnQuit(void* user, int choice);

    /* 0x08 */ MenuWorldCreate* mMenu;
    /* 0x0C */ void* mCtx;
    /* 0x10 */ WorldCreatedCallback mDone;
    /* 0x14 */ WorldCancelCallback mCancel;
    /* 0x18 */ FrameText* mCaption;
    /* 0x1C */ s8 m1C;
};

class MenuWorldCreate : public Menu {
public:
    MenuWorldCreate(void* ctx, MenuStack* stack, WorldCreatedCallback done, WorldCancelCallback cancel,
                    const MsWorldRecord* world);

    /* 0x10 */ MenuWorldCreateStrategy mStrategy;
};

// MenuFix::Desc and MenuShortcutDesc as plain aggregates (they derive
// from MenuGrid).
struct FixDesc {
    MenuGrid mGrid;
    const MenuFix::Strategy::Item* mItems;
    MenuFix::Strategy::CancelHandler mCancel;
};
struct ShortcutDesc {
    MenuGrid mGrid;
    const s8* mCells;
};

// Which cells of the 9 rows hold an item.
static const s8 sCells[9] = {1, 1, 1, 0, 1, 1, 0, 1, 1};
static MenuFix::Strategy::Item sDelayItems[7] = {
    {lbl_4_rodata_262C8, MenuWorldCreateStrategy::OnDelay}, {lbl_4_rodata_262CC, MenuWorldCreateStrategy::OnDelay},
    {lbl_4_rodata_262D0, MenuWorldCreateStrategy::OnDelay}, {lbl_4_rodata_262D4, MenuWorldCreateStrategy::OnDelay},
    {lbl_4_rodata_262D8, MenuWorldCreateStrategy::OnDelay}, {lbl_4_rodata_262DC, MenuWorldCreateStrategy::OnDelay},
    {lbl_4_rodata_262E0, MenuWorldCreateStrategy::OnDelay},
};
static const FixDesc sDelayDesc = {{7, 0x14, 0x9C, 0xB1, 7, 1}, sDelayItems, MenuWorldCreateStrategy::OnDelayCancel};
static const MenuFix::Strategy::Item sRepeatItems[2] = {
    {"\x82\xC8\x82\xB5", MenuWorldCreateStrategy::OnRepeat}, // no
    {"\x82\xA0\x82\xE8", MenuWorldCreateStrategy::OnRepeat}, // yes
};
static const FixDesc sRepeatDesc = {{2, 0x14, 0xD8, 0x3E, 2, 1}, sRepeatItems, 0};
static const ShortcutDesc sShortcutDesc = {{9, 0x14, 0x254, 0xDF, 9, 1}, sCells};

// The menu's state, kept between openings.
MsWorldRecord sWorld;
// The menu's position (set up at start; the word after it is unused).
struct MenuPlace {
    MenuPlace(u16 x, u16 y) {
        mPos.x = x;
        mPos.y = y;
    }
    MenuPoint mPos;
    u32 m4;
};
MenuPlace sPlace(0x1E, 0x1E);
#define sPos sPlace.mPos
MenuWorldCreate* sMenu;
s16 sCaptionX;
s8 sCaptionSet;

// The item colours as Colors (copied member by member).
#define kItemColor (*(const Color*)&lbl_804D919C)

MenuWorldCreate::MenuWorldCreate(void* ctx, MenuStack* stack, WorldCreatedCallback done, WorldCancelCallback cancel,
                                 const MsWorldRecord* world)
    : Menu(stack), mStrategy(this, ctx, done, cancel) {
    sMenu = this;
    sWorld = *world;
    mFrame = new MenuFrameWorldCreate(sPos, (const MenuShortcutDesc*)&sShortcutDesc, this, &mStrategy);
    Show();
}

MenuWorldCreateStrategy::MenuWorldCreateStrategy(MenuWorldCreate* menu, void* ctx, WorldCreatedCallback done,
                                                 WorldCancelCallback cancel) {
    if (!sCaptionSet) {
        sCaptionSet = 1;
        sCaptionX = sPos.x;
    }
    mMenu = menu;
    mCtx = ctx;
    mDone = done;
    mCancel = cancel;
    mCaption = new FrameAttachmentCaption(sCaptionX, 0x140, "", (Menu*)menu);
    m1C = 0;
}

// The frame flag that closes it.
static inline const u8* FrameCloseFlag() {
    static const u8 kClose = 0x40;
    return &kClose;
}

MenuWorldCreateStrategy::~MenuWorldCreateStrategy() {
    mCaption->mFlags |= *FrameCloseFlag();
}

int MenuWorldCreateStrategy::Input(int sel, PlayerPad* pad) {
    ShowHelp(sel);
    if (PadConfirmHeld(pad)) {
        mResult = sel;
        fn_80029D18(0x10);
        return Choose(sel);
    }
    PadCancelHeld(pad);
    return 0;
}

void MenuWorldCreateStrategy::ShowHelp(int sel) {
    mCaption->SetCode((int)sCreateHelp[sel]);
}

void MenuWorldCreateStrategy::DrawItem(int index, const MenuPoint& pos, MenuFrame* frame) const {
    char buf[0x64];
    Color color = kItemColor;
    GXSetChanMatColor(4, *(const TextColor*)&color);
    fn_8002DF28(pos.x, pos.y, 0, sRowLabels[index]);
    const char* text = 0;
    MenuPoint p = pos;
    p.x += (frame->mFontSize - 2) * 6;
    switch (index) {
    case 0: {
        s16 location = sWorld.location;
        int group = fn_4_E02A0(location);
        if (fn_4_E0268() > 1 && strlen(fn_4_E0308(location)) <= 0x18) {
            sprintf(buf, "%s\x81@%s", fn_4_E0340(group), fn_4_E0308(location));
            text = buf;
        } else {
            text = fn_4_E0308(location);
        }
        break;
    }
    case 1:
        if (sWorld.password[0]) {
            sprintf(buf, "%s", sWorld.password);
        } else {
            sprintf(buf, "%s", lbl_4_rodata_262E4);
        }
        text = buf;
        break;
    case 2:
    case 3: {
        char lines[2][0x33];
        char* ptrs[2];
        for (int i = 0; i < 2; i++) {
            ptrs[i] = lines[i];
        }
        fn_8001B854(ptrs, 2, 0x33, sWorld.comment);
        if (index == 2) {
            sprintf(buf, "%s", lines[0]);
        } else {
            sprintf(buf, "%s", lines[1]);
        }
        text = buf;
        break;
    }
    case 4:
        sprintf(buf, "%s", sDelayItems[sWorld.startDelay].mLabel);
        text = buf;
        break;
    case 5:
        sprintf(buf, "%s", sRepeatItems[sWorld.repeat ? 1 : 0].mLabel);
        text = buf;
        break;
    }
    if (text) {
        GXSetChanMatColor(4, lbl_804D5C98);
        fn_8002DF28(p.x, p.y, 0, text);
    }
}

int MenuWorldCreateStrategy::Choose(int sel) {
    MenuFrameRowCol* frame = (MenuFrameRowCol*)mMenu->mFrame;
    MenuPoint yes;
    int y = frame->mY + (sel * frame->mItemHeight + 8);
    int x = frame->mX + ((frame->mFontSize - 2) * 7 + 8);
    yes.x = x;
    yes.y = y;
    switch (sel) {
    case 0: {
        MenuStack* stack = fn_80015538(0);
        MenuPoint p;
        p.x = 0x9C;
        p.y = 0x64;
        fn_4_5570(p, this, stack, OnLocation, 1);
        break;
    }
    case 1:
        fn_8001BCF4(8, 0, OnPasswordChange, OnPasswordDone, 0, sWorld.password, -1, 3);
        lbl_804D58A8 = 0x9A;
        lbl_804D58AA = 0x76;
        lbl_804D7639 = 1;
        break;
    case 2:
        fn_8001BCF4(0x32, 0, OnCommentChange, OnCommentDone, 0, sWorld.comment, -1, 3);
        lbl_804D58A8 = 0x9A;
        lbl_804D58AA = 0xA5;
        lbl_804D7639 = 1;
        break;
    case 4: {
        MenuStack* stack = fn_80015538(0);
        new MenuFix(Point(0x9A, 0xC0), this, stack, (const MenuFix::Desc*)&sDelayDesc);
        break;
    }
    case 5:
        new MenuFix(Point(0x9A, 0xD7), this, MenuStackOf(mMenu), (const MenuFix::Desc*)&sRepeatDesc);
        break;
    case 7:
        new MenuYesNo(yes, this, MenuStackOf(mMenu), OnConfirm, 1, 0);
        break;
    case 8:
        new MenuYesNo(yes, this, MenuStackOf(mMenu), OnQuit, 1, 0);
        break;
    }
    return 0;
}

void MenuWorldCreateStrategy::OnLocation(void* user, int location) {
    sWorld.location = location;
}

void MenuWorldCreateStrategy::OnPasswordChange() {
    strcpy(sWorld.password, fn_8001C28C());
}

void MenuWorldCreateStrategy::OnPasswordDone(int result) {
    strcpy(sWorld.password, fn_8001C28C());
    fn_8001BF98(0);
}

void MenuWorldCreateStrategy::OnCommentChange() {
    strcpy(sWorld.comment, fn_8001C28C());
}

void MenuWorldCreateStrategy::OnCommentDone(int result) {
    strcpy(sWorld.comment, fn_8001C28C());
    fn_8001BF98(0);
}

int MenuWorldCreateStrategy::OnDelay(void* user, MenuFix* menu, int sel) {
    sWorld.startDelay = sel;
    return 1;
}

int MenuWorldCreateStrategy::OnDelayCancel(void* user, MenuFix* menu) {
    return 1;
}

int MenuWorldCreateStrategy::OnRepeat(void* user, MenuFix* menu, int sel) {
    sWorld.repeat = sel == 1;
    return 1;
}

int MenuWorldCreateStrategy::OnConfirm(void* user, int choice) {
    MenuWorldCreateStrategy* s = (MenuWorldCreateStrategy*)user;
    if (choice == 1) {
        s->mDone(s->mCtx, &sWorld);
        return 2;
    }
    return 1;
}

int MenuWorldCreateStrategy::OnQuit(void* user, int choice) {
    MenuWorldCreateStrategy* s = (MenuWorldCreateStrategy*)user;
    if (choice == 1) {
        s->mCancel(s->mCtx);
        return 2;
    }
    return 1;
}
