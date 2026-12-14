// main.dol 0x80015FB8-0x800161CC: MenuShortcut, a menu of shortcuts drawn in
// a MenuFrameDiscrete.
#include "game/main/Menu.h"

MenuShortcut::MenuShortcut(const MenuPoint& pos, void* user, MenuStack* stack,
                           const MenuShortcutDesc* desc)
    : Menu(stack), mStrategy(desc->mCount, desc->mTable, this, user, desc->mCancel) {
    mFrame = new MenuFrameDiscrete(pos, desc, this, &mStrategy);
    Show();
    m30 = 0;
}

MenuShortcut::~MenuShortcut() {}
