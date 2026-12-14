// main.dol 0x800139F4-0x80013DF0: MenuFix, a fixed list of items, each with
// a handler (TMenuStrategyFix<void, MenuFix>).
#include "game/main/Menu.h"

MenuFix::MenuFix(const MenuPoint& pos, void* user, MenuStack* stack, const Desc* desc)
    : Menu(stack), mStrategy(this, user, desc) {
    mFrame = new MenuFrameRowCol(pos, desc, this, &mStrategy);
    Show();
}
