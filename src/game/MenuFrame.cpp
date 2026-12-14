// main.dol 0x8000DAF0-0x8000E38C: MenuFrame, the window of a menu: its
// opening animation, item text setup, caption and auto-close timeout.
// NONMATCHING: DrawWindow (99.6%): in the arrow's coordinates the original
// computes x + 12 before x - 12 and keeps y + mArrowFrame in r4.
// mwcc_debug: ay (a named local, or a low CSE temp without one) is coloured
// after the four argument temps, so it gets r7. Batch 60 tried (also for
// MenuFrameWorldCreate.cpp's copy): 48 int/s16 x0/y0/x1/y1 declaration orders, ay
// through an inline or template getter, no ay at all, s16 ay, x0/x1 named
// before ay (copy-propagated away), and a 15-minute permuter run on an exact
// minimal harness (best 50, no zero).
#include "game/main/Menu.h"

extern "C" {
void* fn_80009DEC(unsigned long size); // the frame heap (FrameManager.cpp)
// Draws a window background (Frame.cpp).
void fn_8000AF08(int a, TextColor color, int style, const int* rect);
// 2D drawing (unk_8002D31C, unk_8002EF60).
void fn_8002E174(int a, int width, int height);
void fn_8002F108();
void fn_8002FAA4(int a, int b, TextColor color);
void fn_8002FC38();
void fn_8002FC3C(u8* texture, s16 x0, s16 y0, s16 x1, s16 y1, int flags);
void fn_8002FF78();
long labs(long x);
extern s16 lbl_804D7CDC;
extern s16 lbl_804D7CE6;
extern u8 lbl_800F47C8[]; // the arrow icon
}

static const TextColor sFocusedColor = {0xEB, 0xEB, 0xEB, 0xE6};
extern const TextColor lbl_804D919C = {0x00, 0x00, 0x00, 0xFF}; // lit item
extern const TextColor lbl_804D91A0 = {0x40, 0x40, 0x64, 0xFF}; // unlit item
extern const TextColor lbl_804D91A4 = {0xBF, 0xBF, 0xBF, 0x99}; // unfocused window
static const MenuPoint sMargin = {8, 8}; // unused (Draw adds 8)

TextColor lbl_804D5400 = sFocusedColor; // focused window

// The window color: lighter when focused.
static inline const TextColor& WindowColor(const MenuFrame* frame) {
    return *((frame->mFrameFlags & 1) ? &lbl_804D5400 : &lbl_804D91A4);
}

// Sets the 2D text size (unk_8002D31C's state).
static inline void SetTextSize(s16 size) {
    lbl_804D7CE6 = 2;
    lbl_804D7CDC = size << 4;
}

MenuFrame::~MenuFrame() {
    if (mCaption) {
        static const u8 closed = 0x40;
        mCaption->mFlags |= closed;
        mCaption = 0;
    }
}

void* MenuFrame::operator new(unsigned long size) {
    return fn_80009DEC(size);
}

void MenuFrame::Init(const MenuPoint& pos, const MenuPoint& size, Menu* menu,
                     MenuStrategy* strategy, u16 fontSize) {
    Frame::Init(pos.x, pos.y, 0, size.x, size.y, 0);
    mFontSize = fontSize;
    mFrameFlags = 1;
    mCursor = 0;
    mAnimate = 1;
    mShowArrow = 0;
    mOpenTimer = 0;
    mArrowTimer = 6;
    mArrowFrame = 0;
    mPadMode = 0;
    mStyle = 0;
    mMenu = menu;
    mStrategy = strategy;
    mCaption = 0;
    SetTimeout(0, 0);
    mShowCursor = 1;
}

void MenuFrame::DrawWindow() {
    fn_8002FF78();
    if (mAnimate) {
        if (mOpenTimer != 0 && --mOpenTimer != 0) {
            int hw = labs(mRight - mX) / 8;
            int hh = labs(mBottom - mY) / 8;
            int rect[4];
            rect[0] = 320 - hw;
            rect[1] = 240 - hh;
            rect[2] = 320 + hw;
            rect[3] = 240 + hh;
            int t = 3 - mOpenTimer;
            rect[0] = rect[0] + t * (mX - rect[0]) / 3;
            rect[1] = rect[1] + t * (mY - rect[1]) / 3;
            rect[2] = rect[2] + t * (mRight - rect[2]) / 3;
            rect[3] = rect[3] + t * (mBottom - rect[3]) / 3;
            fn_8000AF08(0, WindowColor(this), mStyle, rect);
            return;
        }
        int style = mStyle;
        fn_8000AF08(0, WindowColor(this), style, &mX);
        if (mShowArrow) {
            s16 x = (mX + mRight) / 2;
            s16 y = mBottom + 4;
            fn_8002FF78();
            fn_8002F108();
            static const TextColor arrow = {0xFF, 0xFF, 0xFF, 0xC8};
            fn_8002FAA4(1, 3, arrow);
            int ay = y + mArrowFrame;
            fn_8002FC3C(lbl_800F47C8, x - 12, ay - 12, x + 12, ay + 12, 0);
            fn_8002FC38();
        }
    }
    SetTextSize(mFontSize);
    BeginText();
}

void MenuFrame::BeginText() const {
    f32 size = mFontSize;
    f32 scale = 24.0f / size;
    fn_8002E174(1, 640.0f * scale, 480.0f * scale);
    MenuSetItemColor(mFrameFlags & 1);
}

void MenuFrame::DrawIcon(u8* texture, s16 x0, s16 y0, s16 x1, s16 y1, int flags) {
    fn_8002F108();
    fn_8002FAA4(1, 3, WindowColor(this));
    fn_8002FC3C(texture, x0, y0, x1, y1, flags);
    fn_8002FC38();
}

void MenuFrame::SetTimeout(s16 frames, s8 fixed) {
    mTimeout = frames;
    mTimeLeft = frames;
    mTimeoutFixed = fixed;
}

void MenuFrame::ResetTimeout() {
    if (!mTimeoutFixed) {
        mTimeLeft = mTimeout;
    }
}

int MenuFrame::CheckTimeout(PlayerPad* pad) {
    if (mTimeout <= 0) {
        return 0;
    }
    if (PadGetStatus(pad)->mPressed) {
        ResetTimeout();
        return 0;
    }
    if (--mTimeLeft > 0) {
        return 0;
    }
    mTimeout = 0;
    return Close();
}

int MenuFrame::Close() {
    return mStrategy->Close();
}

void MenuFrame::SetCaption(s16 x, s16 y, const char* text) {
    if (!mCaption) {
        mCaption = new FrameText(x, y, text);
    }
}

int MenuFrame::Input(PlayerPad* pad) {
    if (mShowArrow) {
        if (--mArrowTimer < 0) {
            mArrowTimer = 6;
            if (++mArrowFrame > 2) {
                mArrowFrame = 0;
            }
        }
    }
    return mStrategy->Input(0, pad);
}

void MenuFrame::Draw() {
    DrawWindow();
    if (mOpenTimer == 0) {
        MenuPoint pos;
        pos.x = mX + 8;
        pos.y = mY + 8;
        mStrategy->DrawItem(0, pos, this);
    }
}

void MenuStrategy::DrawItem(int index, const MenuPoint& pos, MenuFrame* frame) const {}

bool MenuFrame::IsVisible() const {
    bool visible;
    if (mMenu) {
        visible = false;
        if (!(mFlags & 0x20) && mMenu->IsShown()) {
            visible = true;
        }
    } else {
        visible = (mFlags & 0x20) ? false : true;
    }
    return visible;
}

void MenuFrame::SetCursor(int cursor) {
    mCursor = cursor;
}

void MenuFrame::Update() {}
