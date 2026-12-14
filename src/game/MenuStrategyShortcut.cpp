// main.dol 0x80013120-0x800135C0: MenuStrategyShortcut, the pad handling of
// a shortcut menu: an entry is chosen by confirm or by its own buttons.
#include "game/main/Menu.h"

extern "C" {
// 2D drawing of the button icons (unk_8002EF60).
void fn_8002F108();
void fn_8002FAA4(int a, int b, TextColor color);
void fn_8002FC38();
}

// Item and button colors (MenuFrame.cpp and unk_8002D31C).
extern TextColor lbl_804D91A4;
extern TextColor lbl_804D5400;

MenuStrategyShortcut::MenuStrategyShortcut(int count, MenuShortcutItem** table, Menu* menu,
                                           void* user, CancelHandler cancel) {
    mCount = count;
    mTable = table;
    mMenu = menu;
    mUser = user;
    mCancel = cancel;
    mShowButtons = true;
}

int MenuStrategyShortcut::Choose(int sel) {
    MenuShortcutItem* item = mTable[sel];
    if (!item) {
        fn_80029D18(0x12);
        return 0;
    }
    if (item->IsUsable(mUser)) {
        mResult = sel;
        mMenu->mFrame->SetCursor(sel);
        fn_80029D18(0x10);
        return mTable[sel]->Run(mUser);
    }
    fn_80029D18(0x12);
    return 0;
}

int MenuStrategyShortcut::Input(int sel, PlayerPad* pad) {
    if (PadConfirmHeld(pad)) {
        return Choose(sel);
    }
    if (PadCancelHeld(pad)) {
        fn_80029D18(3);
        mResult = -1;
        return mCancel ? mCancel(mUser) : 1;
    }
    for (int i = 0; i < mCount; i++) {
        if (mTable[i]) {
            if (PadButtonsHeld(pad, mTable[i]->GetButton())) {
                return Choose(i);
            }
        }
    }
    return 0;
}

void MenuStrategyShortcut::DrawItem(int index, const MenuPoint& pos, MenuFrame* frame) const {
    MenuShortcutItem* item = mTable[index];
    if (item) {
        bool usable = item->IsUsable(mUser);
        MenuSetItemColor((frame->mFrameFlags & 1) && usable);
        item->Draw(pos, frame);
        if (mShowButtons && mTable[index]->GetButton()) {
            fn_8002F108();
            fn_8002FAA4(1, 3, (frame->mFrameFlags & 1) ? lbl_804D5400 : lbl_804D91A4);
            item->DrawButton(pos);
            fn_8002FC38();
        }
    }
}
