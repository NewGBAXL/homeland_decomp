// main.dol 0x800161CC-0x800168CC: MenuYesNo, a two-item yes/no menu with an
// optional series of text pages shown above it.
#include "game/main/Menu.h"

// The translation patch wrote the English labels over the original Japanese
// ones, NUL-padding them to the original lengths.
static const char* const sLabels[] = {"Yes\0\0\0\0", "No\0\0\0\0\0"};

MenuYesNo::MenuYesNo(const MenuPoint& pos, void* user, MenuStack* stack,
                     MenuYesNoCallback callback, u8 cancelable, u8 defaultYes)
    : Menu(stack) {
    MenuGrid grid = {2, 20, 0x88, 0x3E, 2, 1};
    MenuFrameRowCol* frame = new MenuFrameRowCol(pos, &grid, this, &mStrategy);
    frame->SetCursor(defaultYes ? 0 : 1);
    mFrame = frame;
    Show();
    mStrategy.Init(user, callback, cancelable);
    mText = 0;
}

MenuYesNo::MenuYesNo(const MenuPoint& pos, void* user, MenuStack* stack,
                     MenuYesNoCallback callback, int count, const char** pages, u8 cancelable,
                     u8 defaultYes)
    : Menu(stack) {
    MenuGrid grid = {2, 20, 0x9C, 0x3E, 2, 1};
    MenuFrameRowCol* frame = new MenuFrameRowCol(pos, &grid, this, &mStrategy);
    frame->SetCursor(defaultYes ? 0 : 1);
    mFrame = frame;
    Show();
    mStrategy.Init(user, callback, cancelable, this, count, pages, defaultYes);
    mText = 0;
    SetText(*pages);
}

MenuYesNo::~MenuYesNo() {
    if (mText) {
        static const u8 closed = 0x40;
        mText->mFlags |= closed;
    }
}

void MenuYesNo::SetText(const char* text) {
    MenuFrame* frame = mFrame;
    s16 x;
    if (mText) {
        mText->SetCode((int)text);
    } else {
        x = frame->mX;
        s16 y = frame->mY - frame->mFontSize - 24;
        mText = new FrameText(x, y, text);
    }
    mText->Move(x, frame->mY - (mText->mBottom - mText->mY) - 24);
}

void MenuYesNo::Strategy::Init(void* user, MenuYesNoCallback callback, u8 cancelable) {
    mUser = user;
    mCallback = callback;
    mCancelable = cancelable;
    mCount = 1;
}

void MenuYesNo::Strategy::Init(void* user, MenuYesNoCallback callback, u8 cancelable,
                               MenuYesNo* menu, int count, const char** pages, u8 defaultYes) {
    mUser = user;
    mCallback = callback;
    mCancelable = cancelable;
    mMenu = menu;
    mCount = count;
    mPages = pages;
    mDefaultYes = defaultYes;
}

int MenuYesNo::Strategy::Input(int sel, PlayerPad* pad) {
    int choice;
    if (PadConfirmHeld(pad)) {
        int c = 2;
        if (sel == 0) {
            c = 1;
        }
        mResult = sel;
        choice = c;
        fn_80029D18(0x10);
    } else if (PadCancelHeld(pad)) {
        if (mCancelable) {
            mResult = -1;
            choice = 0;
            fn_80029D18(3);
        } else {
            fn_80029D18(0x12);
            return false;
        }
    } else {
        return false;
    }
    if (choice == 1) {
        if (--mCount <= 0) {
            return mCallback(mUser, 1);
        }
        mPages++;
        mMenu->SetText(*mPages);
        mMenu->mFrame->SetCursor(mDefaultYes ? 0 : 1);
        return false;
    }
    return mCallback(mUser, choice);
}

void MenuYesNo::Strategy::DrawItem(int index, const MenuPoint& pos, MenuFrame* frame) const {
    fn_8002DF28(pos.x, pos.y, 0, sLabels[index]);
}

int MenuYesNo::Strategy::Close() {
    if (!mCancelable) {
        return false;
    }
    mResult = -1;
    return mCallback(mUser, 3);
}
