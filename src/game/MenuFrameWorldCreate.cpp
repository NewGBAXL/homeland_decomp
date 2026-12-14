// main.dol 0x80010248-0x800111BC: MenuFrameWorldCreate, the shortcut frame
// of the server's world creation menu. It has a title (the host's name)
// above a separator line, so its items, cursor and bar sit 35 pixels lower
// than MenuFrameDiscrete's; the bar of row 2 spans two lines. Its window
// drawing and cursor arrow are adapted copies of MenuFrame's and
// MenuFrameRowCol's. Method names are guesses.
#include "game/main/Menu.h"

extern "C" {
long labs(long x);
void GXSetScissor(u32 left, u32 top, u32 width, u32 height);
void GXSetScissorBoxOffset(s32 x, s32 y);
// Draws a window background (Frame.cpp).
void fn_8000AF08(int a, const Color& color, int style, const int* rect);
// Text (unk_8002D31C).
int fn_8002D72C(const char* text); // width
extern s16 lbl_804D7CDC;
extern s16 lbl_804D7CE6;
extern TextColor lbl_804D5C90;
// 2D drawing (unk_8002EFF4).
void fn_8002F108();
void fn_8002F36C();
void fn_8002F5A4(s16 x, s16 y, s16 z, u16 width, u16 height, const Color& color);
void fn_8002FAA4(int a, int b, TextColor color);
void fn_8002FC38();
void fn_8002FC3C(u8* texture, s16 x0, s16 y0, s16 x1, s16 y1, int flags);
void fn_8002FF78();
extern u8 lbl_800F45B8[]; // cursor arrow
extern u8 lbl_800F45C8[]; // bar, left end
extern u8 lbl_800F45D8[]; // bar, right end
extern u8 lbl_800F45E8[]; // bar, middle
extern u8 lbl_800F45F8[]; // tall bar: top, middle and bottom edges
extern u8 lbl_800F4608[];
extern u8 lbl_800F4618[];
extern u8 lbl_800F4628[]; // tall bar: left end
extern u8 lbl_800F4638[];
extern u8 lbl_800F4648[];
extern u8 lbl_800F4658[]; // tall bar: right end
extern u8 lbl_800F4668[];
extern u8 lbl_800F4678[];
extern u8 lbl_800F47C8[]; // the "more" arrow
extern char lbl_8017CCD0[]; // the host's name
}

// The video mode (its frame buffer size).
struct RenderMode {
    u32 mTvMode;
    u16 mFbWidth;
    u16 mEfbHeight;
    u8 _08[0x54 - 0x8];
};
extern RenderMode lbl_801ACACC;

// Item and window colors (MenuFrame.cpp).
extern TextColor lbl_804D5400;
extern const TextColor lbl_804D91A4;

class MenuFrameWorldCreate : public MenuFrameDiscrete {
public:
    void Init(const MenuPoint& pos, const MenuShortcutDesc* desc, Menu* menu, MenuStrategy* strategy);

    virtual ~MenuFrameWorldCreate();
    virtual void Draw();
    virtual int Input(PlayerPad* pad);
    virtual void DrawCursor();
    virtual void DrawBar(const MenuPos& pos);

    void DrawWindow();
    void DrawArrow(const MenuPoint& pos);
};

// The window color: lighter when focused.
static inline const TextColor& WindowColor(const MenuFrame* frame) {
    return *((frame->mFrameFlags & 1) ? &lbl_804D5400 : &lbl_804D91A4);
}

// Sets the 2D text size (unk_8002D31C's state).
static inline void SetTextSize(s16 size) {
    lbl_804D7CE6 = 2;
    lbl_804D7CDC = size << 4;
}

struct MenuPosT : MenuPos {
    MenuPosT(s16 ax, s16 ay) {
        x = ax;
        y = ay;
    }
};

// A window rectangle built in place.
struct WindowRect {
    WindowRect(int l, int t, int r, int b) {
        v[0] = l;
        v[1] = t;
        v[2] = r;
        v[3] = b;
    }
    int v[4];
};

static inline void DrawSprite(u8* tex, s16 x0, s16 y0, s16 x1, s16 y1) {
    fn_8002FC3C(tex, x0, y0, x1, y1, 0);
}

struct MenuPosI : MenuPos {
    MenuPosI(int ax, int ay) {
        x = ax;
        y = ay;
    }
};

static inline void SetColor(const TextColor& c) {
    GXSetChanMatColor(4, c);
}

struct MenuPointI : MenuPoint {
    MenuPointI(int ax, int ay) {
        x = ax;
        y = ay;
    }
};

static inline int Max0(int v) {
    return v > 0 ? v : 0;
}

void MenuFrameWorldCreate::Init(const MenuPoint& pos, const MenuShortcutDesc* desc, Menu* menu,
                                MenuStrategy* strategy) {
    MenuFrameRowCol::Init(pos, desc, menu, strategy);
    mCells = desc->mItems;
    mCanSlide = 0;
    mSlid = 0;
    mHome = pos;
    mAway = mHome;
    mPos = mAway;
}

int MenuFrameWorldCreate::Input(PlayerPad* pad) {
    return MenuFrameDiscrete::Input(pad);
}

// The bar's x is read through an inline, so it is loaded after mY.
static inline int LeftOf(const Frame* f) {
    return f->mX;
}

void MenuFrameWorldCreate::Draw() {
    DrawWindow();
    SetTextSize(mFontSize + 4);
    int width = fn_8002D72C(lbl_8017CCD0);
    SetColor(lbl_804D5C90);
    fn_8002DF28(mX + (mRight - mX) / 2 - width / 2, mY + 8, 0, lbl_8017CCD0);
    SetColor(lbl_804D5C8C);
    SetTextSize(mFontSize);
    static Color sLineColor(0x80, 0x80, 0x80, 0xFF);
    fn_8002F36C();
    fn_8002F5A4(mX + 16, mY + 35, 0, mRight - mX - 32, 3, sLineColor);
    if (mOpenTimer != 0) {
        return;
    }
    MenuPoint p;
    if (mCount == 0) {
        p.y = mY + 43 + (mItemHeight - mFontSize) / 2;
        p.x = mX + 8 + (HasCursorColumn() ? 16 : 0);
        mStrategy->DrawItem(-1, p, this);
        return;
    }
    int row;
    int col;
    GetRowCol(&row, &col, mCursor);
    if (mCols == 1) {
        DrawBar(MenuPosI(LeftOf(this) + 8 + (u16)(mFontSize / 2),
                         mY + 43 + mItemHeight * row + (mItemHeight - mFontSize) / 2));
        BeginText();
    }
    int h = labs(mBottom - mY);
    int w = labs(mRight - mX);
    GXSetScissor(mX, Max0(mY - 8), w, h + 19);
    GXSetScissorBoxOffset(0, 0);
    int i;
    int j;
    int item = GetFirstItem();
    int lines = mRows + (0.0f != mScrollY ? 1 : 0);
    int offset = mScrollY > 0.0f ? -mItemHeight : 0;
    int scroll = mScrollY + offset;
    p.y = mY + 43 + (mItemHeight - mFontSize) / 2 + scroll;
    for (i = 0; i < lines; i++) {
        j = 0;
        p.x = mX + 8 + (HasCursorColumn() ? 16 : 0);
        while (j < mCols) {
            if (item < mCount) {
                mStrategy->DrawItem(item, p, this);
            }
            j++;
            p.x += (HasCursorColumn() ? 16 : 0) + mItemWidth;
            item++;
        }
        p.y += mItemHeight;
    }
    GXSetScissor(0, 0, lbl_801ACACC.mFbWidth, lbl_801ACACC.mEfbHeight);
    if (HasCursorColumn()) {
        DrawCursor();
    }
}

void MenuFrameWorldCreate::DrawCursor() {
    int row;
    int col;
    GetRowCol(&row, &col, mCursor);
    DrawArrow(MenuPointI(mX + 8 + col * (mItemWidth + 16),
                         mY + 43 + mItemHeight * row + (mItemHeight - mFontSize) / 2));
}

void MenuFrameWorldCreate::DrawWindow() {
    fn_8002FF78();
    if (mAnimate) {
        if (mOpenTimer != 0 && --mOpenTimer != 0) {
            int hw = labs(mRight - mX) / 8;
            int hh = (labs(mBottom - mY) + 35) / 8;
            int rect[4];
            rect[0] = 320 - hw;
            rect[1] = 240 - hh;
            rect[2] = 320 + hw;
            rect[3] = 240 + hh;
            int t = 3 - mOpenTimer;
            rect[0] = rect[0] + t * (mX - rect[0]) / 3;
            rect[1] = rect[1] + t * (mY - rect[1]) / 3;
            rect[2] = rect[2] + t * (mRight - rect[2]) / 3;
            rect[3] = rect[3] + t * (mBottom + 35 - rect[3]) / 3;
            fn_8000AF08(0, Color(0xFF, 0xF0, 0xD8, 0xFF), mStyle, rect);
            return;
        }
        WindowRect rect(mX, mY, mRight, mBottom + 35);
        fn_8000AF08(0, Color(0xFF, 0xF0, 0xD8, 0xFF), mStyle, rect.v);
        if (mShowArrow) {
            s16 x = (rect.v[0] + rect.v[2]) / 2;
            s16 y = rect.v[3] + 4;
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

void MenuFrameWorldCreate::DrawArrow(const MenuPoint& pos) {
    int row;
    int col;
    GetRowCol(&row, &col, mCursor);
    MenuPoint p = pos;
    s16 t = mMoveTimer;
    if (t) {
        if (mMoveDY) {
            p.y = mMoveDY > 0 ? pos.y + t * 2 : pos.y - t * 2;
        }
        if (mMoveDX) {
            p.x = mMoveDX > 0 ? pos.x + t * 2 : pos.x - t * 2;
        }
    }
    s16 x = p.x;
    s16 y = p.y;
    fn_8002F108();
    fn_8002FAA4(1, 3, WindowColor(this));
    if (row != 2) {
        fn_8002FC3C(lbl_800F45B8, x, y, x + mFontSize, y + mFontSize, 0);
    } else {
        fn_8002FC3C(lbl_800F45B8, x, y + mFontSize / 2, x + mFontSize,
                    y + mFontSize + mFontSize / 2, 0);
    }
    fn_8002FC38();
}

void MenuFrameWorldCreate::DrawBar(const MenuPos& pos) {
    if (!mShowCursor) {
        return;
    }
    int row;
    int col;
    GetRowCol(&row, &col, mCursor);
    MenuPos p = pos;
    s16 t = mMoveTimer;
    if (t) {
        p.y = mMoveDY > 0 ? pos.y + t * 2 : pos.y - t * 2;
        p.x = mMoveDX > 0 ? pos.x + t * 2 : pos.x - t * 2;
    }
    TextColor dim;
    s16 y0 = p.y - 2;
    s16 h = mFontSize + 4;
    s16 right = mRight - 8 - mFontSize / 2 - mBarInset;
    TextColor c = WindowColor(this);
    f32 k = 0.7f;
    dim.r = c.r * k;
    dim.g = c.g * k;
    dim.b = c.b * k;
    dim.a = c.a * k;
    fn_8002F108();
    if (row == 2) {
        fn_8002FAA4(9, 3, dim);
        s16 x = p.x;
        h += mFontSize + 4;
        fn_8002FC3C(lbl_800F4628, x, y0, x + mFontSize / 2, y0 + 11, 0);
        fn_8002FC3C(lbl_800F4638, x, y0 + 11, x + mFontSize / 2, y0 + h - 11, 0);
        fn_8002FC3C(lbl_800F4648, x, y0 + h - 11, x + mFontSize / 2, y0 + h, 0);
        fn_8002FC3C(lbl_800F45F8, x + mFontSize / 2, y0, right, y0 + 4, 0);
        fn_8002FC3C(lbl_800F4608, x + mFontSize / 2, y0 + 4, right, y0 + h - 4, 0);
        fn_8002FC3C(lbl_800F4618, x + mFontSize / 2, y0 + h - 4, right, y0 + h, 0);
        fn_8002FC3C(lbl_800F4658, right, y0, right + mFontSize / 2, y0 + 11, 0);
        fn_8002FC3C(lbl_800F4668, right, y0 + 11, right + mFontSize / 2, y0 + h - 11, 0);
        fn_8002FC3C(lbl_800F4678, right, y0 + h - 11, right + mFontSize / 2, y0 + h, 0);
    } else {
        fn_8002FAA4(3, 3, dim);
        s16 x = p.x;
        fn_8002FC3C(lbl_800F45C8, x, y0, x + mFontSize / 2, y0 + h, 0);
        fn_8002FC3C(lbl_800F45E8, x + mFontSize / 2, y0, mRight - 8 - mFontSize / 2 - mBarInset,
                    y0 + h, 0);
        fn_8002FC3C(lbl_800F45D8, mRight - 8 - mFontSize / 2 - mBarInset, y0,
                    mRight - 8 - mBarInset, y0 + h, 0);
    }
    fn_8002FC38();
}

MenuFrameWorldCreate::~MenuFrameWorldCreate() {}
