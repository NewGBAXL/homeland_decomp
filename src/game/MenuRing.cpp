// main.dol 0x800168CC-0x80016B04: MenuRing, a menu whose items sit on a ring
// (its frame is a MenuFrameRing).
#include "game/main/Menu.h"

MenuRing::MenuRing(const MenuPoint& center, void* user, MenuStack* stack, MenuLayout* layout,
                   int dir, u8 flag, const MenuPoint& offset, const char* caption)
    : Menu(stack) {
    mFrame = new MenuFrameRing(center, user, layout, this, dir, flag, offset, caption);
    Show();
}

void MenuRing::Lock() {
    GetFrame()->mLocked = true;
}

void MenuRing::SetCenter(const MenuPoint& center) {
    GetFrame()->SetCenter(center);
}
