#ifndef GAME_MAIN_FRAME_H
#define GAME_MAIN_FRAME_H

// The UI frames (windows) of main.dol, FrameManager.cpp through Menu.cpp.
// Class names come from their RTTI; method and member names are guesses.
// The REL code's view of Frame is in include/game/SocketBase.h.
//
// Hierarchy: Frame <- FrameText <- FrameAttachmentCaption, FrameTextArray,
// FrameSystemMessage, FrameNotice; Frame <- MenuFrame <- MenuFrameRowCol <-
// MenuFrameScroll, MenuFrameDiscrete, ...; MenuStrategy <-
// MenuStrategyShortcut.

#include "game/main/Pad.h"

class Menu; // game/main/Menu.h
class MenuFrame;
struct MenuPoint;

// A text color (passed by value).
struct TextColor {
    u8 r, g, b, a;
};

// Base of the frames. The destructor and vtable are in Frame.cpp, the
// frame heap's operator new and delete too.
class Frame {
public:
    static void* operator new(unsigned long size);
    static void operator delete(void* p);

    Frame() {}
    Frame(s16 x, s16 y, s16 id, u16 width, u16 height, int centered) {
        Init(x, y, id, width, height, centered);
    }

    // Sets up the window (Frame.cpp): at (x, y), or centered there.
    void Init(s16 x, s16 y, s16 id, u16 width, u16 height, int centered);
    void SetSize(u16 width, u16 height);
    // Moves the window, keeping its size (fn_8000AA9C).
    void Move(s16 x, s16 y);
    // Draws the window background.
    void BeginDraw();
    // Really FrameText::SetText(const char*) (FrameText.cpp); the REL code
    // names it this way.
    void SetCode(int code);
    // Draws text at (x, y) inside the window.
    void DrawText(int x, int y, const char* text, TextColor color, int size);

    /* 0x00 */ s16 m0;
    /* 0x02 */ u8 mFlags; // 0x20: hidden
    /* 0x03 */ u8 _03;
    /* 0x04 */ int mX;
    /* 0x08 */ int mY;
    /* 0x0C */ int mRight;
    /* 0x10 */ int mBottom;
    /* 0x14 */ // vtable (data members are declared first)

    virtual ~Frame();
    virtual void Update() = 0;
    virtual void Draw() = 0;
    // Whether the frame is shown (FrameManager.cpp).
    virtual bool IsVisible() const;
};

// A frame showing text; its methods are in FrameText.cpp. The destructor is
// implicit. Sizes are in pixels; cols/lines measure the window in characters.
class FrameText : public Frame {
public:
    // A fixed-size window at (x, y).
    FrameText(s16 x, s16 y, u16 width, u16 height, const char* text);
    // cols characters wide, as tall as text.
    FrameText(s16 x, s16 y, int cols, const char* text);
    // cols characters wide and lines lines tall, initially empty (main.dol
    // fn_8000B874; the REL's StateCCPWaitTalk builds one with (0x44, 0x64,
    // 0x15, 2)).
    FrameText(s16 x, s16 y, int cols, int lines);
    // Sized to fit text (the size follows later text changes).
    FrameText(s16 x, s16 y, const char* text);
    FrameText(s16 x, s16 y, const char* text, int centered);
    // Sized to fit text, centered on the screen.
    FrameText(const char* text);

    // Word-wraps text to width characters, at most three lines.
    void SetWrappedText(const char* text, u32 width);
    void SetAutoSize(bool autoSize);

    virtual void Update();
    virtual void Draw();

    /* 0x018 */ char mText[0x100];
    /* 0x118 */ bool mAutoSize;
    /* 0x11A */ u16 mWidth;
    /* 0x11C */ u16 mHeight;
};

// A caption attached to a menu (FrameAttachmentCaption.cpp): visible only while the
// menu's strategy is active.
class FrameAttachmentCaption : public FrameText {
public:
    FrameAttachmentCaption(s16 x, s16 y, const char* text, Menu* menu) : FrameText(x, y, text) { mMenu = menu; }
    virtual ~FrameAttachmentCaption();
    virtual bool IsVisible() const;

    /* 0x120 */ Menu* mMenu;
};

// A one-line notice shown for mTimer frames (FrameNotice.cpp).
class FrameNotice : public Frame {
public:
    FrameNotice();
    virtual ~FrameNotice();
    virtual void Update();
    virtual void Draw();

    void Reset();

    /* 0x18 */ char mText[0x80];
    /* 0x98 */ int mTimer;
};

// A window listing lines of text (FrameTextArray.cpp).
class FrameTextArray : public Frame {
public:
    FrameTextArray(s16 x, s16 y, const char** lines, int count);
    virtual ~FrameTextArray();
    virtual void Update();
    virtual void Draw();

    void SetLines(const char** lines, int count);
    int CalcWidth(int length);
    int CalcHeight();

    /* 0x18 */ const char** mLines;
    /* 0x1C */ int mCount;
};

// How a menu reacts to the pad (MenuStrategy.cpp): mResult is the chosen item,
// -1 when cancelled.
class MenuStrategy {
public:
    MenuStrategy() : mResult(-2) {}

    /* 0x0 */ int mResult;
    /* 0x4 */ // vtable (data members are declared first)

    // Confirm chooses sel, cancel gives -1; true when either happened.
    virtual int Input(int sel, PlayerPad* pad);
    // Draws item index at pos (empty by default; MenuFrame.cpp).
    virtual void DrawItem(int index, const MenuPoint& pos, MenuFrame* frame) const;
    virtual int Close();
};

#endif
