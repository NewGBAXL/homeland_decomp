// main.dol 0x8000FBE4-0x80010248: MenuFrameDiscrete, a row/column frame
// whose cursor skips the empty cells of its shortcut grid and which slides
// between two positions.
#include "game/main/Menu.h"

inline u8 PadHeld(PlayerPad* pad, int bit) {
    return fn_80022DE0(pad) ? (lbl_8030A138[pad->mPort].mButtons >> bit) & 1 : 0;
}

inline u8 PadRepeat(PlayerPad* pad, int bit) {
    return fn_80022DE0(pad) ? (lbl_8030A138[pad->mPort].mRepeat >> bit) & 1 : 0;
}

// Moves cur toward to by 7/10 of the distance, at most 40.
static inline int SlideStep(u16 cur, u16 to) {
    int step;
    int d = to - cur;
    step = d * 7 / 10;
    if (step == 0) {
        step = d;
    } else if (step > 40) {
        step = 40;
    } else if (step < -40) {
        step = -40;
    }
    return step;
}

void MenuFrameDiscrete::Init(const MenuPoint& pos, const MenuShortcutDesc* desc, Menu* menu,
                             MenuStrategy* strategy) {
    MenuFrameRowCol::Init(pos, desc, menu, strategy);
    mCells = desc->mItems;
    mCanSlide = 0;
    mSlid = 0;
    mHome = pos;
    mAway = mHome;
    mPos = mAway;
}

// Codegen notes: comparing with 0L (not 0) keeps mwcc from sharing the load
// of row/col with the next statement (the original reloads it), and the
// (int) cast on the cell index keeps it from reassociating the address.
int MenuFrameDiscrete::Input(PlayerPad* pad) {
    MenuPoint to = *(mSlid ? &mAway : &mHome);
    if (mPos.x != to.x || mPos.y != to.y) {
        mPos.x += SlideStep(mPos.x, to.x);
        mPos.y += SlideStep(mPos.y, to.y);
        Move(mPos.x, mPos.y);
    }
    int row;
    int col;
    u8 moved = false;
    GetRowCol(&row, &col, mCursor);
    int rows = RowsInCol(col);
    int cols = ColsInRow(row);
    if (mRows > 1) {
        if (PadRepeat(pad, 27)) {
            moved = true;
            do {
                if (row == 0L && !mWrap) {
                    moved = false;
                    break;
                }
                row = (row + rows - 1) % rows;
            } while (!((s8*)mCells)[(int)(row * mCols + col)]);
        } else if (PadRepeat(pad, 26)) {
            moved = true;
            do {
                if (row == rows - 1 && !mWrap) {
                    moved = false;
                    break;
                }
                row = (row + 1) % rows;
            } while (!((s8*)mCells)[(int)(row * mCols + col)]);
        }
    }
    if (mCols > 1) {
        if (PadRepeat(pad, 24)) {
            moved = true;
            do {
                if (col == 0L && !mWrap) {
                    moved = false;
                    break;
                }
                col = (col + cols - 1) % cols;
            } while (!((s8*)mCells)[(int)(row * mCols + col)]);
        } else if (PadRepeat(pad, 25)) {
            moved = true;
            do {
                if (col == cols - 1 && !mWrap) {
                    moved = false;
                    break;
                }
                col = (col + 1) % cols;
            } while (!((s8*)mCells)[(int)(row * mCols + col)]);
        }
    }
    if (moved) {
        mCursor = row * mCols + col;
        fn_80029D18(4);
    }
    if (mCanSlide && PadHeld(pad, 9)) {
        mSlid = !mSlid;
    }
    return mStrategy->Input(mCursor, pad);
}

void MenuFrameDiscrete::Draw() {
    MenuFrameRowCol::Draw();
}
