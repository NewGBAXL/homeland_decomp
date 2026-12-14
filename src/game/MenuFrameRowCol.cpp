// main.dol 0x8000E38C-0x8000F21C: MenuFrameRowCol, a menu window whose items
// sit in a grid of rows and columns, with a pad-driven cursor.
// Building the positions through constructors with int parameters
// (MenuPointI, MenuPosI) fixed DrawCursor; reading the bar's x through an
// inline (LeftOf) fixed Draw's register order.
#include "game/main/Menu.h"

extern "C" {
long labs(long x);
// 2D drawing (unk_8002EF60).
void fn_8002F108();
void fn_8002FAA4(int a, int b, TextColor color);
void fn_8002FC38();
void fn_8002FC3C(u8* texture, s16 x0, s16 y0, s16 x1, s16 y1, int flags);
void GXSetScissor(u32 left, u32 top, u32 width, u32 height);
void GXSetScissorBoxOffset(s32 x, s32 y);
// The cursor textures.
extern u8 lbl_800F45B8[]; // arrow
extern u8 lbl_800F45C8[]; // bar, left end
extern u8 lbl_800F45D8[]; // bar, right end
extern u8 lbl_800F45E8[]; // bar, middle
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

// The window color: lighter when focused.
static inline const TextColor& WindowColor(const MenuFrame* frame) {
    return *((frame->mFrameFlags & 1) ? &lbl_804D5400 : &lbl_804D91A4);
}

struct MenuPosT : MenuPos {
    MenuPosT(s16 ax, s16 ay) {
        x = ax;
        y = ay;
    }
};

// A point built in place from int coordinates.
struct MenuPointI : MenuPoint {
    MenuPointI(int ax, int ay) {
        x = ax;
        y = ay;
    }
};

// A position built in place from int coordinates.
struct MenuPosI : MenuPos {
    MenuPosI(int ax, int ay) {
        x = ax;
        y = ay;
    }
};

static inline int Max0(int v) {
    return v > 0 ? v : 0;
}

inline u8 PadRepeat(PlayerPad* pad, int bit) {
    return fn_80022DE0(pad) ? (lbl_8030A138[pad->mPort].mRepeat >> bit) & 1 : 0;
}

// A size built in place for an argument.
struct MenuSize : MenuPoint {
    MenuSize(u16 w, u16 h) {
        x = w;
        y = h;
    }
};

void MenuGrid::Set(u16 count, s16 rows, s16 cols, int chars, int fontSize) {
    mCount = count;
    mRows = rows;
    mCols = cols;
    u16 size = fontSize;
    mFontSize = fontSize;
    mWidth = size * ((chars + 1) * cols + 2) + 16;
    mHeight = rows * (size + 3) + 16;
}

void MenuFrameRowCol::Init(const MenuPoint& pos, const MenuGrid* grid, Menu* menu,
                           MenuStrategy* strategy) {
    MenuFrame::Init(pos, MenuSize(grid->mWidth, grid->mHeight), menu, strategy, grid->mFontSize);
    mCount = grid->mCount;
    mRows = grid->mRows;
    mCols = grid->mCols;
    mCursor = 0;
    mWrap = 1;
    mItemWidth = (grid->mWidth - 16) / mCols - 16;
    mItemHeight = (grid->mHeight - 16) / mRows;
    mBarInset = 0;
    mMoveTimer = 0;
    m56 = 0;
    mScrollY = 0.0f;
}

void MenuFrameRowCol::SetCount(int count) {
    mCount = count;
    if (mCount == 0) {
        mCursor = 0;
    } else if (mCursor >= count) {
        mCursor = count - 1;
    }
}

int MenuFrameRowCol::ColsInRow(int row) {
    int cols = mCols;
    int count = mCount;
    int rows = count / cols;
    if (row < rows) {
        return cols;
    }
    if (row * cols > count) {
        return 0;
    }
    return count % cols;
}

int MenuFrameRowCol::RowsInCol(int col) {
    int count = mCount;
    int rows = count / mCols;
    if (col < count % mCols) {
        rows++;
    }
    return rows;
}

void MenuFrameRowCol::GetRowCol(int* row, int* col, int index) {
    int cols = mCols;
    int r = index / cols;
    *row = r;
    *col = index - r * cols;
}

void MenuFrameRowCol::DrawArrow(const MenuPoint& pos) {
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
    fn_8002FC3C(lbl_800F45B8, x, y, x + mFontSize, y + mFontSize, 0);
    fn_8002FC38();
}

int MenuFrameRowCol::Input(PlayerPad* pad) {
    if (mMoveTimer != 0) {
        mMoveTimer--;
    }
    int row;
    int col;
    u8 moved = false;
    GetRowCol(&row, &col, mCursor);
    int oldCol = col;
    int oldRow = row;
    int rows = RowsInCol(col);
    int cols = ColsInRow(row);
    if (mWrap) {
        if (mRows > 1) {
            if (PadRepeat(pad, 27)) {
                moved = true;
                row = (row + rows - 1) % rows;
            } else if (PadRepeat(pad, 26)) {
                moved = true;
                row = (row + 1) % rows;
            }
        }
        if (mCols > 1) {
            if (PadRepeat(pad, 24)) {
                moved = true;
                col = (col + cols - 1) % cols;
            } else if (PadRepeat(pad, 25)) {
                moved = true;
                col = (col + 1) % cols;
            }
        }
    } else {
        if (mRows > 1) {
            if (PadRepeat(pad, 27)) {
                if (row > 0) {
                    row--;
                    moved = true;
                }
            } else if (PadRepeat(pad, 26)) {
                if (row < rows - 1) {
                    row++;
                    moved = true;
                }
            }
        }
        if (mCols > 1) {
            if (PadRepeat(pad, 24)) {
                if (col > 0) {
                    col--;
                    moved = true;
                }
            } else if (PadRepeat(pad, 25)) {
                if (col < cols - 1) {
                    col++;
                    moved = true;
                }
            }
        }
    }
    if (moved) {
        mCursor = row * mCols + col;
        fn_80029D18(4);
        mMoveDY = oldRow - row;
        mMoveDX = oldCol - col;
        mMoveTimer = 2;
    }
    return mStrategy->Input(mCursor, pad);
}

void MenuFrameRowCol::DrawCursor() {
    int row;
    int col;
    GetRowCol(&row, &col, mCursor);
    DrawArrow(MenuPointI(mX + 8 + col * (mItemWidth + 16), mY + 8 + mItemHeight * row + (mItemHeight - mFontSize) / 2));
}

static inline int LeftOf(const Frame* f) {
    return f->mX;
}

void MenuFrameRowCol::Draw() {
    DrawWindow();
    if (mOpenTimer != 0) {
        return;
    }
    MenuPoint p;
    if (mCount == 0) {
        p.y = mY + 8 + (mItemHeight - mFontSize) / 2;
        p.x = mX + 8 + (HasCursorColumn() ? 16 : 0);
        mStrategy->DrawItem(-1, p, this);
        return;
    }
    int row;
    int col;
    GetRowCol(&row, &col, mCursor);
    if (mCols == 1) {
        DrawBar(MenuPosI(LeftOf(this) + 8 + (u16)(mFontSize / 2), mY + 8 + mItemHeight * row + (mItemHeight - mFontSize) / 2));
        BeginText();
    }
    int h = labs(mBottom - mY);
    int w = labs(mRight - mX);
    GXSetScissor(mX, Max0(mY - 8), w, h - 16);
    GXSetScissorBoxOffset(0, 0);
    int i;
    int j;
    int item = GetFirstItem();
    int lines = mRows + (0.0f != mScrollY ? 1 : 0);
    int offset = mScrollY > 0.0f ? -mItemHeight : 0;
    int scroll = mScrollY + offset;
    p.y = mY + 8 + (mItemHeight - mFontSize) / 2 + scroll;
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

void MenuFrameRowCol::DrawBar(const MenuPos& pos) {
    if (!mShowCursor) {
        return;
    }
    MenuPos p = pos;
    s16 t = mMoveTimer;
    if (t) {
        p.y = mMoveDY > 0 ? pos.y + t * 2 : pos.y - t * 2;
        p.x = mMoveDX > 0 ? pos.x + t * 2 : pos.x - t * 2;
    }
    TextColor dim;
    TextColor c = WindowColor(this);
    s16 y0 = p.y - 2;
    s16 h = mFontSize + 4;
    f32 k = 0.7f;
    dim.r = c.r * k;
    dim.g = c.g * k;
    dim.b = c.b * k;
    dim.a = c.a * k;
    fn_8002F108();
    fn_8002FAA4(3, 3, dim);
    s16 x = p.x;
    fn_8002FC3C(lbl_800F45C8, x, y0, x + mFontSize / 2, y0 + h, 0);
    fn_8002FC3C(lbl_800F45E8, x + mFontSize / 2, y0, mRight - 8 - mFontSize / 2 - mBarInset, y0 + h, 0);
    fn_8002FC3C(lbl_800F45D8, mRight - 8 - mFontSize / 2 - mBarInset, y0, mRight - 8 - mBarInset, y0 + h, 0);
    fn_8002FC38();
}
