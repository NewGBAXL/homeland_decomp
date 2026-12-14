// main.dol 0x80015418-0x80015FB8: the players' menu stacks (MenuStack, a
// MenuList of the open menus, bottom first): the top menu has the focus.
// The REL code calls these by their address names. Names are guesses.
// NONMATCHING: fn_80015AAC (prologue scheduling only: the original loads the
// list head before saving lr).
#include "game/main/Menu.h"

extern "C" {
void fn_80022D50(PlayerPad* pad);
void fn_80022D90(PlayerPad* pad);

void fn_80015D28(MenuStack* stack);
void fn_80015D2C(MenuStack* stack, bool show);
}

// The mode word of a PlayerPad (its bytes 4-7).
static inline int& PadMode(PlayerPad& pad) {
    return *(int*)&pad.unk1[3];
}

static u8 sUnused[0x24];
static MenuStack* sStacks[5];
static MenuStack sStackData[5];
static u8 sPort0;
static u8 sPort1 = 1;

extern "C" void fn_80015418() {
    sStacks[0] = &sStackData[0];
    sStacks[1] = &sStackData[1];
    sStacks[2] = &sStackData[2];
    sStacks[3] = &sStackData[3];
    sStacks[4] = &sStackData[4];
    sStacks[0]->mFocused = 1;
    sStacks[0]->mPad.mPort = sPort0;
    PadMode(sStacks[0]->mPad) = 0;
    sStacks[1]->mFocused = 1;
    sStacks[1]->mPad.mPort = sPort1;
    PadMode(sStacks[1]->mPad) = 0;
    sStacks[2]->mFocused = 1;
    sStacks[2]->mPad.mPort = sPort0;
    PadMode(sStacks[2]->mPad) = 1;
    sStacks[3]->mFocused = 1;
    sStacks[3]->mPad.mPort = sPort0;
    PadMode(sStacks[3]->mPad) = 2;
    sStacks[4]->mFocused = 1;
    sStacks[4]->mPad.mPort = 0;
    PadMode(sStacks[4]->mPad) = 7;
}

extern "C" void fn_800154E4() {
    for (u32 i = 0; i < 5; i++) {
        fn_80015D28(sStacks[i]);
    }
}

extern "C" MenuStack* fn_80015538(int player) {
    if (!(player < 5)) {
        while (true) {
        }
    }
    return sStacks[player];
}

// Opens menu on top of the stack and gives it the focus.
extern "C" bool fn_80015558(MenuStack* stack, Menu* menu) {
    Menu* top = 0;
    MenuList::Iterator last = stack->Last();
    if (!last.IsEnd()) {
        top = *last;
    }
    if (!stack->PushBack(menu)) {
        while (true) {
        }
    }
    if (top) {
        top->SetFocus(false);
    } else {
        fn_80022D50(&stack->mPad);
    }
    menu->SetFocus(true);
    return true;
}

// Takes menu off the stack; if it was the top, the one below gets the focus.
extern "C" void fn_800156A4(MenuStack* stack, Menu* menu) {
    MenuList::Iterator last = stack->Last();
    if (!last.AtEnd() && menu == *last) {
        // This one calls MenuManager.cpp's copy of Advance; fn_80015AAC calls
        // the one below.
        MenuList::Iterator below = stack->MenuList::Advance(last, -1, false);
        if (below.mList && *below) {
            (*below)->SetFocus(true);
        } else {
            fn_80022D90(&stack->mPad);
        }
    }
    stack->Remove(menu);
}

// Closes the open menus.
extern "C" void fn_80015854(MenuStack* stack) {
    MenuList::Iterator last = stack->Last();
    if (!last.IsEnd()) {
        fn_800158C4(stack, *last);
    }
}

// Closes all the menus; top must be the top one.
extern "C" void fn_800158C4(MenuStack* stack, Menu* top) {
    if (!top) {
        while (true) {
        }
    }
    if (stack->Last().IsEnd()) {
        while (true) {
        }
    }
    if (top != *stack->Last()) {
        while (true) {
        }
    }
    for (MenuList::Iterator it = stack->Begin(); !it.IsEnd(); ++it) {
        (*it)->Close();
    }
    stack->mFocused = 1;
}

// Closes menu and the menus above it.
extern "C" void fn_800159E8(MenuStack* stack, Menu* menu) {
    if (!menu) {
        while (true) {
        }
    }
    bool found = false;
    for (MenuList::Iterator it = stack->Begin(); !it.IsEnd(); ++it) {
        Menu* m = *it;
        if (m == menu) {
            found = true;
        }
        if (found) {
            m->Close();
        }
    }
}

// The number of menus not closed.
extern "C" int fn_80015A68(MenuStack* stack) {
    int count = 0;
    for (MenuList::Iterator it = stack->Begin(); !it.IsEnd(); ++it) {
        if (!((*it)->mFlags & 2)) {
            count++;
        }
    }
    return count;
}

// The menu offset places from menu (0 if none).
extern "C" Menu* fn_80015AAC(MenuStack* stack, Menu* menu, s16 offset) {
    MenuList::Iterator it = stack->Find(menu);
    if (!it.mList) {
        while (true) {
        }
    }
    it = stack->Advance(it, offset, false);
    if (it.mList && !it.AtEnd()) {
        return *it;
    }
    return 0;
}

MenuList::Iterator MenuStack::Advance(Iterator it, s16 n, bool wrap) {
    if (n == 0) {
        return it;
    }
    if (n > 0) {
        ++it;
        while (--n != 0 && !it.AtEnd()) {
            ++it;
        }
        if (n == 0 || wrap) {
            return it;
        }
        return Iterator();
    }
    u32 back = -n;
    u32 index = IndexOf(it);
    if (back > index) {
        if (wrap) {
            return Begin();
        }
        return Iterator();
    }
    index -= back;
    return At(index);
}

extern "C" void fn_80015CE0(MenuStack* stack) {
    fn_80015D2C(stack, false);
}

extern "C" void fn_80015D04(MenuStack* stack) {
    fn_80015D2C(stack, true);
}

extern "C" void fn_80015D28(MenuStack* stack) {}

// Shows or hides all the menus.
extern "C" void fn_80015D2C(MenuStack* stack, bool show) {
    for (MenuList::Iterator it = stack->Begin(); !it.IsEnd(); ++it) {
        Menu* menu = *it;
        if (show) {
            menu->Show();
        } else {
            menu->Hide();
        }
    }
}
