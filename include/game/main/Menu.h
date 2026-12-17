#ifndef GAME_MAIN_MENU_H
#define GAME_MAIN_MENU_H

// The menus of main.dol (Menu.cpp through MenuRingYesNo.cpp) and the frames
// they draw in (MenuFrame, MenuFrame.cpp onwards). Class names come from their
// RTTI; method and member names are guesses.
//
// A Menu is the logic (0x10 bytes plus subclass data, from the menu heap); it
// owns a MenuFrame (the window, from the frame heap) and sits on a player's
// MenuStack.

#include "game/main/Frame.h"
#include "game/main/MenuList.h"

class Menu;
class MenuFrame;

// A point or size in screen pixels.
struct MenuPoint {
    u16 x;
    u16 y;
};

// A player's open menus, bottom first (menu_stack.cpp; no RTTI).
class MenuStack : public MenuList {
public:
    MenuStack() { mFocused = 1; }

    // The top menu (the end if none).
    Iterator Last() {
        Iterator it = Begin();
        while (it.HasNext()) {
            ++it;
        }
        return it;
    }

    // MenuList::Advance again (menu_stack.cpp has its own copy).
    Iterator Advance(Iterator it, s16 n, bool wrap);

    /* 0x7C */ PlayerPad mPad;
    /* 0x84 */ s8 mFocused;
};

extern "C" {
// MenuManager.cpp (MenuManager): the menu heap and the list of live menus.
void* fn_8000996C(unsigned long size);
void fn_80009998(void* p);
bool fn_800099E0(Menu* menu);
bool fn_80009A98(Menu* menu);

// menu_stack.cpp (MenuStack).
bool fn_80015558(MenuStack* stack, Menu* menu); // push
void fn_800156A4(MenuStack* stack, Menu* menu); // remove
void fn_800158C4(MenuStack* stack, Menu* menu);
void fn_800159E8(MenuStack* stack, Menu* menu);
Menu* fn_80015AAC(MenuStack* stack, Menu* menu, s16 offset);

// Menu's operator new (the REL code calls it by this name).
void* fn_80013694(unsigned long size);
}

// The window of a menu (MenuFrame.cpp).
class MenuFrame : public Frame {
public:
    static void* operator new(unsigned long size);

    MenuFrame() {
        mMenu = 0;
        mStrategy = 0;
        mCaption = 0;
    }

    // Sets up the window at pos, size big, items fontSize pixels high.
    void Init(const MenuPoint& pos, const MenuPoint& size, Menu* menu, MenuStrategy* strategy,
              u16 fontSize);
    // Draws the window (with its opening animation and the "more" arrow).
    void DrawWindow();
    // Sets the item text size and color.
    void BeginText() const;
    // Draws an icon in the window's color.
    void DrawIcon(u8* texture, s16 x0, s16 y0, s16 x1, s16 y1, int flags);
    // Closes the menu after frames frames (0: never); unless fixed, any
    // button press restarts the count.
    void SetTimeout(s16 frames, s8 fixed);
    void ResetTimeout();
    // Counts the timeout down; closes the menu when it runs out.
    int CheckTimeout(PlayerPad* pad);
    // Shows a caption at (x, y).
    void SetCaption(s16 x, s16 y, const char* text);

    virtual ~MenuFrame();
    virtual void Update();
    virtual void Draw();
    virtual bool IsVisible() const;
    virtual void SetCursor(int cursor);
    // Cancels the menu (through the strategy).
    virtual int Close();
    // Reacts to the pad: 0 nothing, 1 close, 2 back, 3 chosen.
    virtual int Input(PlayerPad* pad);

    /* 0x18 */ Menu* mMenu;
    /* 0x1C */ MenuStrategy* mStrategy;
    /* 0x20 */ FrameText* mCaption;
    /* 0x24 */ int mStyle;
    /* 0x28 */ int mPadMode;
    /* 0x2C */ u8 mAnimate;   // play the opening animation
    /* 0x2D */ u8 mShowArrow; // the bobbing "more" arrow
    /* 0x2E */ s16 mArrowTimer;
    /* 0x30 */ s16 mArrowFrame;
    /* 0x32 */ u16 mFontSize;
    /* 0x34 */ s16 mCursor;
    /* 0x36 */ u8 mWrap;       // the cursor wraps around
    /* 0x37 */ u8 mShowCursor; // draw the cursor bar
    /* 0x38 */ s16 mTimeout;
    /* 0x3A */ s16 mTimeLeft;
    /* 0x3C */ u16 mOpenTimer;
    /* 0x3E */ u16 mFrameFlags; // 1: focused
    /* 0x40 */ s8 mTimeoutFixed;
};

// The grid of a row/column menu (12 bytes; often copied from .rodata).
struct MenuGrid {
    // Sizes the window for count items of chars characters (unused).
    void Set(u16 count, s16 rows, s16 cols, int chars, int fontSize);

    /* 0x0 */ u16 mCount;
    /* 0x2 */ u16 mFontSize;
    /* 0x4 */ u16 mWidth;
    /* 0x6 */ u16 mHeight;
    /* 0x8 */ s16 mRows;
    /* 0xA */ s16 mCols;
};

// A screen position with signed coordinates.
struct MenuPos {
    s16 x;
    s16 y;
};

// A row/column menu frame (MenuFrameRowCol.cpp): mRows x mCols cells of
// mItemWidth x mItemHeight, the item cursor (mCursor) moved with the pad.
class MenuFrameRowCol : public MenuFrame {
public:
    MenuFrameRowCol() {}
    MenuFrameRowCol(const MenuPoint& pos, const MenuGrid* grid, Menu* menu, MenuStrategy* strategy) {
        Init(pos, grid, menu, strategy);
    }
    virtual ~MenuFrameRowCol() {}
    virtual void Draw();
    virtual int Input(PlayerPad* pad);
    virtual void SetCount(int count);
    virtual void GetRowCol(int* row, int* col, int index);
    // Whether the items leave room for the cursor arrow on their left.
    virtual bool HasCursorColumn() { return true; }
    // The item shown in the top left cell.
    virtual int GetFirstItem() { return 0; }
    virtual void DrawCursor();
    // Draws the highlight bar behind the cursor's row.
    virtual void DrawBar(const MenuPos& pos);

    void Init(const MenuPoint& pos, const MenuGrid* grid, Menu* menu, MenuStrategy* strategy);
    int ColsInRow(int row);
    int RowsInCol(int col);
    // Draws the cursor arrow at pos (sliding while it moves).
    void DrawArrow(const MenuPoint& pos);

    /* 0x44 */ u16 mItemWidth;
    /* 0x46 */ u16 mItemHeight;
    /* 0x48 */ u16 mCount;
    /* 0x4A */ s16 mRows;
    /* 0x4C */ s16 mCols;
    /* 0x4E */ s16 mBarInset;
    /* 0x50 */ s16 mMoveTimer;
    /* 0x52 */ s16 mMoveDY;
    /* 0x54 */ s16 mMoveDX;
    /* 0x56 */ u8 m56;
    /* 0x58 */ f32 mScrollY;
};

// A row/column frame that scrolls through more items than it shows
// (MenuFrameScroll.cpp).
class MenuFrameScroll : public MenuFrameRowCol {
public:
    MenuFrameScroll(const MenuPoint& pos, const MenuGrid* grid, Menu* menu, MenuStrategy* strategy) {
        Init(pos, grid, menu, strategy);
    }
    virtual ~MenuFrameScroll();
    virtual void Draw();
    virtual void SetCursor(int cursor);
    virtual int Input(PlayerPad* pad);
    virtual void SetCount(int count);
    virtual void GetRowCol(int* row, int* col, int index);
    virtual int GetFirstItem();
    virtual void DrawCursor();

    void Init(const MenuPoint& pos, const MenuGrid* grid, Menu* menu, MenuStrategy* strategy);

    /* 0x5C */ s16 mLines;      // rows of items in all
    /* 0x5E */ s16 mTop;        // first row shown
    /* 0x60 */ s8 mPaging;      // left/right turn pages
    /* 0x64 */ f32 mScrollStep; // smooth scrolling speed
};

// The REL code calls these by their address names.
extern "C" {
// Moves mScrollY back to 0 by mScrollStep.
void fn_8000F920(MenuFrameScroll* frame);
// Whether a scrolling frame has rows out of view.
bool fn_8000FA7C(MenuFrameScroll* frame);
}

// The items of a shortcut menu: a grid plus its entries.
class MenuShortcutItem;
struct MenuShortcutDesc : MenuGrid {
    /* 0x0C */ void* mItems;
    /* 0x10 */ MenuShortcutItem** mTable;
    /* 0x14 */ int (*mCancel)(void* user);
};

// A row/column frame whose cursor jumps between items (MenuFrameDiscrete.cpp).
class MenuFrameDiscrete : public MenuFrameRowCol {
public:
    MenuFrameDiscrete(const MenuPoint& pos, const MenuShortcutDesc* desc, Menu* menu,
                      MenuStrategy* strategy) {
        Init(pos, desc, menu, strategy);
    }
    MenuFrameDiscrete() {} // (for subclasses with their own Init)
    virtual ~MenuFrameDiscrete() {}
    virtual void Draw();
    virtual int Input(PlayerPad* pad);

    void Init(const MenuPoint& pos, const MenuShortcutDesc* desc, Menu* menu, MenuStrategy* strategy);

    /* 0x5C */ void* mCells;  // s8 per cell, nonzero if it holds an item
    /* 0x60 */ u8 mCanSlide;     // button 9 toggles between the positions
    /* 0x61 */ bool mSlid;       // at mAway
    /* 0x62 */ MenuPoint mPos;   // current position (slides to the target)
    /* 0x66 */ MenuPoint mAway;
    /* 0x6A */ MenuPoint mHome;
};

// An item of a ring menu. Its virtuals are inline: the kept copies are in
// MenuFrameRing.cpp (after its first virtual calls), the vtable in MenuRingYesNo.cpp.
class MenuItemRing {
public:
    MenuItemRing() : m0(0) {}

    /* 0x0 */ int m0;
    /* 0x4 */ // vtable (data members are declared first)

    virtual const char* GetLabel(void* user) = 0;
    virtual void Update(void* user, Menu* menu) {}
    virtual int IsEnabled(void* user) { return 1; }
    // Runs the item (menu is the ring menu); returns the menu code.
    virtual int Run(void* user, Menu* menu) = 0;
    virtual const char* GetHelp(void* user) { return 0; }
};

// The layout of a ring menu: its items around the ring, the callback run on
// a choice and the ring's radius. The items are MenuItemRing objects
// (MenuFrameRing.cpp; not declared yet).
struct MenuLayout {
    /* 0x00 */ void* mItems[8];
    /* 0x20 */ void* mCallback;
    /* 0x24 */ f32 mRadius;
};

// The window of a ring menu (MenuFrameRing.cpp).
extern "C" unsigned long strlen(const char* s);

class MenuFrameRing : public MenuFrame {
public:
    MenuFrameRing(const MenuPoint& center, void* user, MenuLayout* layout, Menu* menu, int dir,
                  u8 flag, const MenuPoint& offset, const char* caption) {
        Init(center, user, layout, menu, dir, flag, offset, caption);
    }
    virtual ~MenuFrameRing();
    virtual void Draw();
    virtual int Close();
    virtual int Input(PlayerPad* pad);

    void Init(const MenuPoint& center, void* user, const MenuLayout* layout, Menu* menu, int dir,
              u8 flag, const MenuPoint& offset, const char* caption);
    void SetCenter(const MenuPoint& center);
    // Whether item i is there and has a label.
    u8 ItemShown(u32 i) {
        if (i >= 8) {
            while (true) {
            }
        }
        u8 shown = 0;
        MenuItemRing* item = mItems[i];
        if (item != 0 && strlen(item->GetLabel(mUser)) != 0) {
            shown = 1;
        }
        return shown;
    }

    /* 0x044 */ MenuItemRing* mItems[8]; // around the ring, by direction / 2
    /* 0x064 */ int (*mCallback)(void* user, Menu* menu, int choice); // cancelled (-1) or closed (-2)
    /* 0x068 */ MenuPoint mCaptionPos;
    /* 0x06C */ s16 mHelpX; // the help box (none while negative)
    /* 0x06E */ s16 mHelpY;
    /* 0x070 */ void* mUser;
    /* 0x074 */ int mState; // 0 opening, 1 open, 2 chosen, 3 closing, 4 closed
    /* 0x078 */ u32 mSel;
    /* 0x07C */ s8 mStickDir;
    /* 0x080 */ f32 mAngle; // where the ring is turned to
    /* 0x084 */ s16 mTimer;
    /* 0x088 */ int mChoice; // the chosen item (-1 cancelled, -2 closed)
    /* 0x08C */ f32 mRadius;
    /* 0x090 */ f32 mAlpha;
    /* 0x094 */ f32 mScale[8]; // each item's size (the selection grows)
    /* 0x0B4 */ s8 mLocked;
    /* 0x0B5 */ s8 mCancelable;
    /* 0x0B6 */ s8 mPaused; // input waits for a press (see fn_800123F4)
    /* 0x0B7 */ char mText[0x81];
};

// Base of the menus (Menu.cpp).
class Menu {
public:
    static void* operator new(unsigned long size) { return fn_80013694(size); }
    static void operator delete(void* p);

    Menu(MenuStack* stack);

    void SetFocus(bool focus);
    void Close();
    void Show();
    void Hide();
    bool IsShown();
    // Closes the menu after frames frames (see MenuFrame::SetTimeout).
    void SetTimeout(s16 frames, s8 fixed);

    /* 0x0 */ u32 mFlags; // 1: focused, 2: closed, 4: shown, 8: skip a frame
    /* 0x4 */ MenuStack* mStack;
    /* 0x8 */ MenuFrame* mFrame;
    /* 0xC */ // vtable (data members are declared first)

    virtual ~Menu();
    virtual void Update();
    virtual int GetResult();
};

// An entry of a shortcut menu (subclasses elsewhere; no RTTI here).
class MenuShortcutItem {
public:
    virtual void Draw(const MenuPoint& pos, MenuFrame* frame);
    virtual int Run(void* user);
    virtual void DrawButton(const MenuPoint& pos);
    // The pad buttons that choose this entry directly (0: none).
    virtual u32 GetButton();
    virtual bool IsUsable(void* user);
};

// The pad handling of a shortcut menu (MenuStrategyShortcut.cpp): besides confirm on
// the cursor, each entry's own buttons choose it.
class MenuStrategyShortcut : public MenuStrategy {
public:
    typedef int (*CancelHandler)(void* user);

    MenuStrategyShortcut(int count, MenuShortcutItem** table, Menu* menu, void* user,
                         CancelHandler cancel);

    int Choose(int sel);

    virtual int Input(int sel, PlayerPad* pad);
    virtual void DrawItem(int index, const MenuPoint& pos, MenuFrame* frame) const;

    /* 0x08 */ int mCount;
    /* 0x0C */ Menu* mMenu;
    /* 0x10 */ void* mUser;
    /* 0x14 */ MenuShortcutItem** mTable;
    /* 0x18 */ u8 mShowButtons;
    /* 0x1C */ CancelHandler mCancel;
};

// A menu of shortcuts (MenuShortcut.cpp).
class MenuShortcut : public Menu {
public:
    MenuShortcut(const MenuPoint& pos, void* user, MenuStack* stack, const MenuShortcutDesc* desc);
    virtual ~MenuShortcut();

    /* 0x10 */ MenuStrategyShortcut mStrategy;
    /* 0x30 */ u8 m30;
};

extern "C" {
// Draws text at (x, y) on the 2D layer (Font.cpp).
void fn_8002DF28(s16 x, s16 y, int color, const char* format, ...);
}

template <class T, class M>
struct TMenuFixDesc;

// The pad handling of a fixed list menu: each item has a label and a handler
// run when it is chosen; cancel runs the cancel handler (or just closes).
template <class T, class M>
class TMenuStrategyFix : public MenuStrategy {
public:
    typedef int (*Handler)(T* user, M* menu, int sel);
    typedef int (*CancelHandler)(T* user, M* menu);
    struct Item {
        const char* mLabel;
        Handler mHandler;
    };

    TMenuStrategyFix(M* menu, T* user, const TMenuFixDesc<T, M>* desc) {
        mMenu = menu;
        mUser = user;
        mItems = desc->mItems;
        mCancel = desc->mCancel;
    }

    virtual int Input(int sel, PlayerPad* pad);
    virtual int Close();
    virtual void DrawItem(int index, const MenuPoint& pos, MenuFrame* frame) const;

    /* 0x08 */ M* mMenu;
    /* 0x0C */ T* mUser;
    /* 0x10 */ const Item* mItems;
    /* 0x14 */ CancelHandler mCancel;
};

template <class T, class M>
int TMenuStrategyFix<T, M>::Input(int sel, PlayerPad* pad) {
    if (PadConfirmHeld(pad)) {
        mResult = sel;
        fn_80029D18(0x10);
        if (mItems[sel].mHandler) {
            return mItems[sel].mHandler(mUser, mMenu, sel);
        }
        return 3;
    }
    if (PadCancelHeld(pad)) {
        int result = mCancel ? mCancel(mUser, mMenu) : 1;
        if (result) {
            fn_80029D18(3);
        }
        mResult = -1;
        return result;
    }
    return 0;
}

template <class T, class M>
int TMenuStrategyFix<T, M>::Close() {
    mResult = -3;
    return mCancel ? mCancel(mUser, mMenu) : 1;
}

template <class T, class M>
void TMenuStrategyFix<T, M>::DrawItem(int index, const MenuPoint& pos, MenuFrame* frame) const {
    if (index >= 0) {
        fn_8002DF28(pos.x, pos.y, 0, mItems[index].mLabel);
    }
}

// The description of a fixed list menu: its grid, items and cancel handler.
template <class T, class M>
struct TMenuFixDesc : MenuGrid {
    /* 0x0C */ const typename TMenuStrategyFix<T, M>::Item* mItems;
    /* 0x10 */ typename TMenuStrategyFix<T, M>::CancelHandler mCancel;
};

// A fixed list menu (MenuFix.cpp).
class MenuFix : public Menu {
public:
    typedef TMenuStrategyFix<void, MenuFix> Strategy;
    typedef TMenuFixDesc<void, MenuFix> Desc;

    MenuFix(const MenuPoint& pos, void* user, MenuStack* stack, const Desc* desc);
    virtual ~MenuFix() {}
    virtual int GetResult() { return mStrategy.mResult; }

    /* 0x10 */ Strategy mStrategy;
};

// Text colors (Font.cpp).
extern TextColor lbl_804D5C8C; // normal
extern TextColor lbl_804D5CA4; // greyed out

extern "C" void GXSetChanMatColor(u32 chan, TextColor color);

// Item colors (MenuFrame.cpp).
extern const TextColor lbl_804D919C; // lit
extern const TextColor lbl_804D91A0; // unlit

// Sets the color of a menu item's text.
inline void MenuSetItemColor(bool lit) {
    GXSetChanMatColor(4, lit ? lbl_804D919C : lbl_804D91A0);
}

// A fixed list whose items can be greyed out: mEnabled[i] == 0 disables
// item i.
template <class T, class M>
class TMenuStrategyGray : public TMenuStrategyFix<T, M> {
public:
    TMenuStrategyGray(M* menu, T* user, const TMenuFixDesc<T, M>* desc, const s8* enabled)
        : TMenuStrategyFix<T, M>(menu, user, desc) {
        mEnabled = enabled;
    }

    virtual int Input(int sel, PlayerPad* pad);
    virtual void DrawItem(int index, const MenuPoint& pos, MenuFrame* frame) const;

    /* 0x18 */ const s8* mEnabled;
};

template <class T, class M>
int TMenuStrategyGray<T, M>::Input(int sel, PlayerPad* pad) {
    if (PadConfirmHeld(pad) && !mEnabled[sel]) {
        fn_80029D18(0x12);
        return 0;
    }
    return TMenuStrategyFix<T, M>::Input(sel, pad);
}

template <class T, class M>
void TMenuStrategyGray<T, M>::DrawItem(int index, const MenuPoint& pos, MenuFrame* frame) const {
    if (index >= 0) {
        GXSetChanMatColor(4, mEnabled[index] ? lbl_804D5C8C : lbl_804D5CA4);
        fn_8002DF28(pos.x, pos.y, 0, this->mItems[index].mLabel);
    }
}

// A fixed list menu with greyed-out items (MenuGray.cpp).
class MenuGray : public Menu {
public:
    typedef TMenuStrategyGray<void, MenuGray> Strategy;
    typedef TMenuFixDesc<void, MenuGray> Desc;

    MenuGray(const MenuPoint& pos, void* user, MenuStack* stack, const Desc* desc,
             const s8* enabled);
    virtual ~MenuGray() {}
    virtual int GetResult() { return mStrategy.mResult; }

    /* 0x10 */ Strategy mStrategy;
};

// A fixed list menu that scrolls (MenuScroll.cpp).
class MenuScroll : public Menu {
public:
    typedef TMenuStrategyFix<void, MenuScroll> Strategy;
    typedef TMenuFixDesc<void, MenuScroll> Desc;

    MenuScroll(const MenuPoint& pos, void* user, MenuStack* stack, const Desc* desc);
    virtual ~MenuScroll() {}

    /* 0x10 */ Strategy mStrategy;
};

class MenuScrollVariable;

// The pad handling of MenuScrollVariable: each item may have a check that
// enables it and can change its label.
class MenuScrollVariableStrategy : public MenuStrategy {
public:
    typedef bool (*Check)(void* user, MenuScrollVariable* menu, s16 index, const char** label);
    typedef int (*Handler)(void* user, MenuScrollVariable* menu);
    typedef int (*CancelHandler)(void* user, MenuScrollVariable* menu);
    struct Item {
        const char* mLabel;
        Check mCheck;
        Handler mHandler;
    };
    struct Desc : MenuGrid {
        /* 0x0C */ const Item* mItems;
        /* 0x10 */ CancelHandler mCancel;
    };

    MenuScrollVariableStrategy(MenuScrollVariable* menu, void* user, const Desc* desc);

    bool IsEnabled(int index) const;

    virtual int Input(int sel, PlayerPad* pad);
    virtual void DrawItem(int index, const MenuPoint& pos, MenuFrame* frame) const;
    virtual int Close();

    /* 0x08 */ MenuScrollVariable* mMenu;
    /* 0x0C */ void* mUser;
    /* 0x10 */ const Item* mItems;
    /* 0x14 */ CancelHandler mCancel;
};

// A scrolling menu whose items can be disabled or relabelled
// (MenuScrollVariable.cpp).
class MenuScrollVariable : public Menu {
public:
    typedef MenuScrollVariableStrategy::Desc Desc;

    MenuScrollVariable(const MenuPoint& pos, void* user, MenuStack* stack, const Desc* desc);
    virtual ~MenuScrollVariable() {}
    virtual int GetResult() { return mStrategy.mResult; }

    /* 0x10 */ MenuScrollVariableStrategy mStrategy;
};

// A menu whose items each switch between values with left/right
// (menu_switch.cpp); everything is done through the description's callbacks.
class MenuSwitch : public Menu {
public:
    class Strategy : public MenuStrategy {
    public:
        Strategy(MenuSwitch* menu) : mMenu(menu) {}

        virtual int Input(int sel, PlayerPad* pad);
        virtual void DrawItem(int index, const MenuPoint& pos, MenuFrame* frame) const;

        /* 0x08 */ MenuSwitch* mMenu;
    };

    // dir: 1 right, 2 right with the stick, 3 left, 4 left with the stick.
    typedef void (*SwitchHandler)(MenuSwitch* menu, void* user, int sel, u32 dir);
    typedef void (*DrawHandler)(MenuSwitch* menu, void* user, int index, const MenuPoint& pos);
    typedef int (*ConfirmHandler)(MenuSwitch* menu, void* user, int sel);
    typedef int (*CancelHandler)(MenuSwitch* menu, void* user);
    struct Desc {
        /* 0x00 */ MenuGrid mGrid;
        /* 0x0C */ SwitchHandler mSwitch;
        /* 0x10 */ DrawHandler mDraw;
        /* 0x14 */ ConfirmHandler mConfirm;
        /* 0x18 */ CancelHandler mCancel;
    };

    MenuSwitch(const MenuPoint& pos, void* user, MenuStack* stack, const Desc* desc,
               void (*onClose)(MenuSwitch*), const u8* enabled);
    MenuSwitch(MenuStack* stack);
    virtual ~MenuSwitch();

    // Sets up the text drawing of an item (call from mDraw).
    void BeginText() const;
    u8 IsEnabled(int index);

    /* 0x10 */ void* mUser;
    /* 0x14 */ Strategy mStrategy;
    /* 0x20 */ Desc mDesc;
    /* 0x3C */ void (*mOnClose)(MenuSwitch* menu);
    /* 0x40 */ const u8* mEnabled;
};

// Called with the choice of a yes/no menu: 0 cancelled, 1 yes, 2 no, 3
// closed.
typedef int (*MenuYesNoCallback)(void* user, int choice);

// A yes/no menu (MenuYesNo.cpp), optionally preceded by a series of pages of
// text that "yes" steps through.
class MenuYesNo : public Menu {
public:
    class Strategy : public MenuStrategy {
    public:
        virtual int Input(int sel, PlayerPad* pad);
        virtual void DrawItem(int index, const MenuPoint& pos, MenuFrame* frame) const;
        virtual int Close();

        void Init(void* user, MenuYesNoCallback callback, u8 cancelable);
        void Init(void* user, MenuYesNoCallback callback, u8 cancelable, MenuYesNo* menu,
                  int count, const char** pages, u8 defaultYes);

        /* 0x08 */ void* mUser;
        /* 0x0C */ u8 mCancelable;
        /* 0x10 */ MenuYesNoCallback mCallback;
        /* 0x14 */ MenuYesNo* mMenu;
        /* 0x18 */ const char** mPages;
        /* 0x1C */ int mCount;
        /* 0x20 */ u8 mDefaultYes;
    };

    MenuYesNo(const MenuPoint& pos, void* user, MenuStack* stack, MenuYesNoCallback callback,
              u8 cancelable, u8 defaultYes);
    MenuYesNo(const MenuPoint& pos, void* user, MenuStack* stack, MenuYesNoCallback callback,
              int count, const char** pages, u8 cancelable, u8 defaultYes);
    virtual ~MenuYesNo();

    void SetText(const char* text);

    /* 0x10 */ Strategy mStrategy;
    /* 0x34 */ FrameText* mText;
};

// A menu of items laid out on a ring around a point (MenuRing.cpp). The REL
// code calls the constructor fn_800168CC.
class MenuRing : public Menu {
public:
    MenuRing(const MenuPoint& center, void* user, MenuStack* stack, MenuLayout* layout, int dir,
             u8 flag, const MenuPoint& offset, const char* caption);
    virtual ~MenuRing() {}

    void Lock();
    void SetCenter(const MenuPoint& center);
    MenuFrameRing* GetFrame() { return static_cast<MenuFrameRing*>(mFrame); }
};

class MenuRingYesNo;

// Called with the choice of a ring yes/no menu: 0 cancelled, 1 yes, 2 no,
// 3 closed.
typedef int (*MenuRingYesNoCallback)(void* user, int choice, MenuRingYesNo* menu);

// A yes/no menu on a ring (MenuRingYesNo.cpp): "yes" and "no" sit on opposite
// sides, swapped when swap is set.
class MenuRingYesNo : public MenuRing {
public:
    MenuRingYesNo(const MenuPoint& center, void* user, MenuStack* stack,
                  MenuRingYesNoCallback callback, u8 flag, u8 swap, const MenuPoint& offset,
                  const char* caption);
    virtual ~MenuRingYesNo() {}

    /* 0x10 */ MenuRingYesNoCallback mCallback;
};

#endif
