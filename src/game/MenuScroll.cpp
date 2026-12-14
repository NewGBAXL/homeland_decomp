// main.dol 0x80014AE4-0x80014EE4: MenuScroll, a fixed list menu in a
// scrolling frame (TMenuStrategyFix<void, MenuScroll>).
#include "game/main/Menu.h"

MenuScroll::MenuScroll(const MenuPoint& pos, void* user, MenuStack* stack, const Desc* desc)
    : Menu(stack), mStrategy(this, user, desc) {
    mFrame = new MenuFrameScroll(pos, desc, this, &mStrategy);
    Show();
}
