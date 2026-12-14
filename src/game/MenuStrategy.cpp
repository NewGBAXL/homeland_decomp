// main.dol 0x80012F64-0x80013120: MenuStrategy, the default pad handling of
// a menu.
#include "game/main/Frame.h"

int MenuStrategy::Input(int sel, PlayerPad* pad) {
    if (PadConfirmHeld(pad)) {
        fn_80029D18(0x10);
        mResult = sel;
        return true;
    }
    if (PadCancelHeld(pad)) {
        fn_80029D18(3);
        mResult = -1;
        return true;
    }
    return false;
}

int MenuStrategy::Close() {
    mResult = -3;
    return true;
}
