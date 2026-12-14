// main.dol 0x80014EE4-0x80015418: MenuScrollVariable, a scrolling menu whose
// items can be enabled and relabelled by per-item checks.
#include "game/main/Menu.h"

MenuScrollVariableStrategy::MenuScrollVariableStrategy(MenuScrollVariable* menu, void* user,
                                                       const Desc* desc) {
    mMenu = menu;
    mUser = user;
    mItems = desc->mItems;
    mCancel = desc->mCancel;
}

bool MenuScrollVariableStrategy::IsEnabled(int index) const {
    bool enabled = false;
    const Item* items = mItems;
    const char* label;
    if (!items[index].mCheck || items[index].mCheck(mUser, mMenu, index, &label)) {
        enabled = true;
    }
    return enabled;
}

void MenuScrollVariableStrategy::DrawItem(int index, const MenuPoint& pos, MenuFrame* frame) const {
    const char* label = mItems[index].mLabel;
    bool enabled = mItems[index].mCheck ? mItems[index].mCheck(mUser, mMenu, index, &label) : true;
    MenuSetItemColor((frame->mFrameFlags & 1) && enabled);
    fn_8002DF28(pos.x, pos.y, 0, label);
}

int MenuScrollVariableStrategy::Input(int sel, PlayerPad* pad) {
    if (PadConfirmHeld(pad)) {
        if (IsEnabled(sel)) {
            fn_80029D18(0x10);
            if (mItems[sel].mHandler) {
                mResult = sel;
                return mItems[sel].mHandler(mUser, mMenu);
            }
            return 1;
        }
        fn_80029D18(0x12);
        return 0;
    }
    if (PadCancelHeld(pad)) {
        mResult = -1;
        fn_80029D18(3);
        return mCancel ? mCancel(mUser, mMenu) : 1;
    }
    return 0;
}

int MenuScrollVariableStrategy::Close() {
    mResult = -3;
    return mCancel ? mCancel(mUser, mMenu) : 3;
}

MenuScrollVariable::MenuScrollVariable(const MenuPoint& pos, void* user, MenuStack* stack,
                                       const Desc* desc)
    : Menu(stack), mStrategy(this, user, desc) {
    mFrame = new MenuFrameScroll(pos, desc, this, &mStrategy);
    Show();
}
