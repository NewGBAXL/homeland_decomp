// main.dol 0x80013DF0-0x80014334: MenuGray, a fixed list menu whose disabled
// items are drawn grey and refuse confirm (TMenuStrategyGray).
#include "game/main/Menu.h"

MenuGray::MenuGray(const MenuPoint& pos, void* user, MenuStack* stack, const Desc* desc,
                   const s8* enabled)
    : Menu(stack), mStrategy(this, user, desc, enabled) {
    mFrame = new MenuFrameRowCol(pos, desc, this, &mStrategy);
    Show();
}
