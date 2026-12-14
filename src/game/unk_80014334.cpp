// main.dol 0x80014334-0x80014AE4: MenuSwitch, a menu of items that switch
// between values with left/right.
#include "game/main/Menu.h"

extern "C" void fn_8002E174(int a, int width, int height); // Font.cpp

inline u8 PadPressed(PlayerPad* pad, int bit) {
    return fn_80022DE0(pad) ? (lbl_8030A138[pad->mPort].mPressed >> bit) & 1 : 0;
}

inline u8 PadRepeat(PlayerPad* pad, int bit) {
    return fn_80022DE0(pad) ? (lbl_8030A138[pad->mPort].mRepeat >> bit) & 1 : 0;
}

inline s8 PadStickX(PlayerPad* pad) {
    return fn_80022DE0(pad) ? (u8)lbl_8030A138[pad->mPort].mStickX : 0;
}

MenuSwitch::MenuSwitch(const MenuPoint& pos, void* user, MenuStack* stack, const Desc* desc,
                       void (*onClose)(MenuSwitch*), const u8* enabled)
    : Menu(stack), mStrategy(this) {
    mUser = user;
    mDesc = *desc;
    mOnClose = onClose;
    mEnabled = enabled;
    mFrame = new MenuFrameRowCol(pos, &mDesc.mGrid, this, &mStrategy);
    Show();
}

MenuSwitch::MenuSwitch(MenuStack* stack) : Menu(stack), mStrategy(this) {
    mOnClose = 0;
    mEnabled = 0;
}

MenuSwitch::~MenuSwitch() {
    if (mOnClose) {
        mOnClose(this);
    }
}

int MenuSwitch::Strategy::Input(int sel, PlayerPad* pad) {
    if (PadConfirmHeld(pad)) {
        fn_80029D18(0x10);
        mResult = sel;
        if (mMenu->mDesc.mConfirm) {
            return mMenu->mDesc.mConfirm(mMenu, mMenu->mUser, sel);
        }
        return 3;
    }
    if (PadCancelHeld(pad)) {
        fn_80029D18(3);
        mResult = -1;
        if (mMenu->mDesc.mCancel) {
            return mMenu->mDesc.mCancel(mMenu, mMenu->mUser);
        }
        return 1;
    }
    if (!mMenu->mDesc.mSwitch) {
        return 0;
    }
    u32 dir = 0;
    if (PadPressed(pad, 24)) {
        if (mMenu->IsEnabled(sel)) {
            if (PadStickX(pad) < -90.0f) {
                dir = 4;
            } else if (PadRepeat(pad, 24)) {
                dir = 3;
            }
        } else if (PadRepeat(pad, 24)) {
            dir = 3;
        }
    } else if (PadPressed(pad, 25)) {
        if (mMenu->IsEnabled(sel)) {
            if (PadStickX(pad) > 90.0f) {
                dir = 2;
            } else if (PadRepeat(pad, 25)) {
                dir = 1;
            }
        } else if (PadRepeat(pad, 25)) {
            dir = 1;
        }
    }
    if (dir) {
        mMenu->mDesc.mSwitch(mMenu, mMenu->mUser, sel, dir);
    }
    return 0;
}

void MenuSwitch::Strategy::DrawItem(int index, const MenuPoint& pos, MenuFrame* frame) const {
    if (index >= 0) {
        mMenu->mDesc.mDraw(mMenu, mMenu->mUser, index, pos);
    }
}

void MenuSwitch::BeginText() const {
    f32 size = mDesc.mGrid.mFontSize;
    f32 scale = 24.0f / size;
    fn_8002E174(1, 640.0f * scale, 480.0f * scale);
    MenuSetItemColor(mFlags & 1);
}

u8 MenuSwitch::IsEnabled(int index) {
    if (mEnabled == 0) {
        return true;
    }
    return mEnabled[index];
}
