#ifndef GAME_RELMENU_H
#define GAME_RELMENU_H

// The REL code's view of main.dol's menu and frame classes, for REL menus
// built on them. It differs from main.dol's own headers
// (include/game/main/Menu.h, Frame.h) where the REL objects show it:
// Menu::GetResult is inline (its weak copy, GetResult__4MenuFv, fills that
// slot in about forty REL menu vtables) and MenuFrame has an inline
// constructor. The frame classes are in game/RelFrame.h. Do not include it
// together with game/main/Menu.h.

#include "game/RelFrame.h"

struct PlayerPad;

class MenuStack;
class Menu;
class MenuStrategy;
struct MenuPos;

extern "C" void* fn_80013694(unsigned long size); // Menu's operator new (main.dol)

// A point or size in screen pixels.
struct MenuPoint {
    MenuPoint() {}
    MenuPoint(u16 ax, u16 ay) {
        x = ax;
        y = ay;
    }
    MenuPoint(const MenuPoint& other) {
        *(u32*)this = *(const u32*)&other;
    }
    u16 x;
    u16 y;
};

class MenuFrame : public Frame {
public:
    static void* operator new(unsigned long size);

    MenuFrame() {
        mMenu = 0;
        mStrategy = 0;
        mCaption = 0;
    }
    MenuFrame(const MenuPoint& pos, const MenuPoint& size, Menu* menu, MenuStrategy* strategy, u16 fontSize) {
        Init(pos, size, menu, strategy, fontSize);
    }
    // The same, with or without the opening animation.
    MenuFrame(const MenuPoint& pos, const MenuPoint& size, Menu* menu, MenuStrategy* strategy, u16 fontSize,
              u8 animate) {
        Init(pos, size, menu, strategy, fontSize);
        mAnimate = animate;
    }
    // The same with a zero size (fitted to the items).
    MenuFrame(const MenuPoint& pos, Menu* menu, MenuStrategy* strategy, u16 fontSize, u8 animate) {
        Init(pos, MenuPoint(0, 0), menu, strategy, fontSize);
        mAnimate = animate;
    }
    // Sets up the window at pos, size big, items fontSize pixels high.
    void Init(const MenuPoint& pos, const MenuPoint& size, Menu* menu, MenuStrategy* strategy, u16 fontSize);
    virtual ~MenuFrame();
    virtual void Update(); // the REL's copy is in MenuFrameChargeSheet.cpp
    virtual void Draw();
    virtual bool IsVisible() const;
    virtual void SetCursor(int cursor) { mCursor = cursor; } // slot 0x18
    virtual int Close();                // slot 0x1C
    virtual int Input(PlayerPad* pad);  // slot 0x20

    // Sets the item text size and colour.
    void BeginText() const;
    // A caption at (x, y) beside the window.
    void SetCaption(s16 x, s16 y, const char* text);
    // Closes the frame's menu after frames frames.
    void SetTimeout(s16 frames, s8 fixed);

    /* 0x18 */ Menu* mMenu;
    /* 0x1C */ void* mStrategy;
    /* 0x20 */ void* mCaption;
    /* 0x24 */ int mStyle;
    /* 0x28 */ int mPadMode;
    /* 0x2C */ u8 mAnimate;
    /* 0x2D */ u8 mShowArrow;
    /* 0x2E */ s16 mArrowTimer;
    /* 0x30 */ s16 mArrowFrame;
    /* 0x32 */ u16 mFontSize;
    /* 0x34 */ s16 mCursor;
    /* 0x36 */ u8 mWrap;
    /* 0x37 */ u8 mShowCursor;
    /* 0x38 */ s16 mTimeout;
    /* 0x3A */ s16 mTimeLeft;
    /* 0x3C */ u16 mOpenTimer;
    /* 0x3E */ u16 mFrameFlags; // 1: focused
    /* 0x40 */ s8 mTimeoutFixed;
};


// A row/column layout description.
struct MenuGrid {
    // Sizes the window for count items of chars characters.
    void Set(u16 count, s16 rows, s16 cols, int chars, int fontSize);

    /* 0x0 */ u16 mCount;
    /* 0x2 */ u16 mFontSize;
    /* 0x4 */ u16 mWidth;
    /* 0x6 */ u16 mHeight;
    /* 0x8 */ s16 mRows;
    /* 0xA */ s16 mCols;
};

// A frame laying its items out in rows and columns.
class MenuFrameRowCol : public MenuFrame {
public:
    MenuFrameRowCol() {}
    virtual ~MenuFrameRowCol() {}
    virtual void Draw();
    virtual int Input(PlayerPad* pad);
    virtual void SetCount(int count); // slot 0x24
    virtual void GetRowCol(int* row, int* col, int index);
    virtual int HasCursorColumn(); // the REL's copy is in MenuFrameChargeSheet.cpp
    virtual int GetFirstItem();
    virtual void DrawCursor(); // slot 0x34
    virtual void DrawBar(const MenuPos& pos);

    /* 0x44 */ u8 _44[0x4A - 0x44];
    /* 0x4A */ s16 mPageRows; // rows shown
    /* 0x4C */ s16 mCols;
    /* 0x4E */ u8 _4E[0x50 - 0x4E];
    /* 0x50 */ s16 mInputDelay;
    /* 0x52 */ u8 _52[0x56 - 0x52];
    /* 0x56 */ u8 mSmoothScroll;
    /* 0x58 */ f32 mScrollOffset; // pixels, eased back to 0
};

// A row/column frame that scrolls through more items than it shows.
class MenuFrameScroll : public MenuFrameRowCol {
public:
    MenuFrameScroll() {}
    MenuFrameScroll(const MenuPoint& pos, const MenuGrid* grid, Menu* menu, MenuStrategy* strategy) {
        Init(pos, grid, menu, strategy);
    }
    virtual ~MenuFrameScroll() {}
    virtual void Draw();
    virtual void SetCursor(int cursor);
    virtual int Input(PlayerPad* pad);
    virtual void SetCount(int count);
    virtual void GetRowCol(int* row, int* col, int index);
    virtual int GetFirstItem();
    virtual void DrawCursor();
    void Init(const MenuPoint& pos, const MenuGrid* grid, Menu* menu, MenuStrategy* strategy);

    /* 0x5C */ s16 mItemCount;
    /* 0x5E */ s16 mTop; // first row shown
    /* 0x60 */ s8 mPaging; // page up/down with the triggers
    /* 0x64 */ f32 mScrollSpeed;
};

// The charge sheet's frame (MenuFrameChargeSheet_2.cpp): no cursor; the
// shoulder buttons and triggers scroll.
class MenuFrameChargeSheet : public MenuFrameScroll {
public:
    MenuFrameChargeSheet(const MenuPoint& pos, const MenuGrid* grid, Menu* menu, MenuStrategy* strategy) {
        Init(pos, grid, menu, strategy);
    }
    void Init(const MenuPoint& pos, const MenuGrid* grid, Menu* menu, MenuStrategy* strategy);
    virtual ~MenuFrameChargeSheet();
    virtual int Input(PlayerPad* pad);
    virtual void DrawCursor();
};

// How a menu reacts to the pad: mResult is the chosen item, -1 when
// cancelled.
class MenuStrategy {
public:
    MenuStrategy() : mResult(-2) {}

    /* 0x0 */ int mResult;
    /* 0x4 */ // vtable

    virtual int Input(int sel, PlayerPad* pad);
    // The REL's copy is emitted by MenuShopStrategy.cpp, which does not
    // override it.
    virtual void DrawItem(int index, const MenuPoint& pos, MenuFrame* frame) const {}
    virtual int Close();
};

class Menu {
public:
    static void* operator new(unsigned long size) { return fn_80013694(size); }
    static void operator delete(void* p);

    Menu(MenuStack* stack);
    void Show();
    bool IsShown();
    // Closes the menu.
    void Close();
    // Closes the menu after frames frames (see MenuFrame::SetTimeout).
    void SetTimeout(s16 frames, s8 fixed);

    /* 0x0 */ u32 mFlags;
    /* 0x4 */ MenuStack* mStack;
    /* 0x8 */ MenuFrame* mFrame;
    /* 0xC */ // vtable

    virtual ~Menu();
    virtual void Update();
    virtual int GetResult() { return 0; }
};

class MenuScrollVariable;

// The pad handling of MenuScrollVariable (main.dol MenuScrollVariable.cpp).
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
    struct Desc {
        /* 0x00 */ MenuGrid mGrid;
        /* 0x0C */ const Item* mItems;
        /* 0x10 */ CancelHandler mCancel;
    };

    virtual int Input(int sel, PlayerPad* pad);
    virtual void DrawItem(int index, const MenuPoint& pos, MenuFrame* frame) const;
    virtual int Close();

    /* 0x08 */ MenuScrollVariable* mMenu;
    /* 0x0C */ void* mUser;
    /* 0x10 */ const Item* mItems;
    /* 0x14 */ CancelHandler mCancel;
};

// A scrolling menu whose items can be disabled or relabelled.
class MenuScrollVariable : public Menu {
public:
    typedef MenuScrollVariableStrategy::Desc Desc;

    MenuScrollVariable(const MenuPoint& pos, void* user, MenuStack* stack, const Desc* desc);
    virtual ~MenuScrollVariable() {}
    virtual int GetResult() { return mStrategy.mResult; }

    /* 0x10 */ MenuScrollVariableStrategy mStrategy;
};

typedef int (*MenuYesNoCallback)(void* user, int result);

// A menu whose items each switch between values with left/right; see
// game/main/Menu.h for the handlers.
class MenuSwitch : public Menu {
public:
    class Strategy : public MenuStrategy {
    public:
        virtual int Input(int sel, PlayerPad* pad);
        virtual void DrawItem(int index, const MenuPoint& pos, MenuFrame* frame) const;

        /* 0x08 */ MenuSwitch* mMenu;
    };

    struct Desc {
        /* 0x00 */ MenuGrid mGrid;
        /* 0x0C */ void* mSwitch;
        /* 0x10 */ void* mDraw;
        /* 0x14 */ void* mConfirm;
        /* 0x18 */ void* mCancel;
    };

    MenuSwitch(MenuStack* stack);
    virtual ~MenuSwitch();

    /* 0x10 */ void* mUser;
    /* 0x14 */ Strategy mStrategy;
    /* 0x20 */ Desc mDesc;
    /* 0x3C */ void (*mOnClose)(MenuSwitch* menu);
    /* 0x40 */ const u8* mEnabled;
};

// A menu showing a message (MenuText_Strategy.cpp); confirm or cancel runs
// the owner's callback with 0 or -1.
class MenuText : public Menu {
public:
    typedef int (*Callback)(void* user, int result);

    class Strategy : public MenuStrategy {
    public:
        Strategy(MenuText* menu, void* user, Callback callback, s16 delay);
        virtual int Input(int sel, PlayerPad* pad);
        virtual void DrawItem(int index, const MenuPoint& pos, MenuFrame* frame) const;
        virtual int Close();

        /* 0x08 */ MenuText* mMenu;
        /* 0x0C */ void* mUser;
        /* 0x10 */ Callback mCallback;
        /* 0x14 */ s16 mDelay; // frames before input is taken
    };

    MenuText(const MenuPoint& pos, void* user, MenuStack* stack, Callback callback, s16 delay);
    virtual ~MenuText() {}
    // The window position that centres text on pos.
    static MenuPoint Place(MenuPoint pos, const char* text, int fontSize);
    static int TextHeight(const char* text, int fontSize);
    static int TextWidth(const char* text, int fontSize);

    /* 0x10 */ char mText[0xB8];
    /* 0xC8 */ Strategy mStrategy;
};

// A yes/no question (main.dol MenuYesNo.cpp).
class MenuYesNo : public Menu {
public:
    MenuYesNo(const MenuPoint& pos, void* user, MenuStack* stack, MenuYesNoCallback callback, u8 a, u8 b);
    MenuYesNo(const MenuPoint& pos, void* user, MenuStack* stack, MenuYesNoCallback callback, int a,
              const char** texts, u8 b, u8 c); // with its own lines (CMyPlayer_2)
    void SetText(const char* text);

    /* 0x10 */ u8 _10[0x38 - 0x10];
};

#endif
