// main.dol 0x80009558-0x80009DEC: MenuManager (the name its cell pool is
// given), the heap the menus are allocated from (TCellArray<Menu>, named by
// its RTTI) and the list of live menus, which it updates every frame and
// deletes once closed. Names are guesses.
#include "game/main/Menu.h"
#include "game/main/CellArray.h"

template <class T>
class TCellArray : public CellArray {
public:
    ~TCellArray() {}
};

static u8 sUnused[0x24];
static u8 sMenuMemory[0x2A8 * 10 + 12];
static TCellArray<Menu> sMenuCells;
static MenuList sMenus;
static s8 sInitialized;

extern "C" void fn_80009894();

extern "C" void fn_80009558() {
    sMenuCells.Init(sMenuMemory, 0x2A8, 10, (int)"MenuManager");
    sMenus.Clear();
    sInitialized = 1;
}

// Updates the open menus, then deletes the closed ones.
extern "C" void fn_800095C4() {
    if (sInitialized) {
        for (MenuList::Iterator it = sMenus.Begin(); !it.IsEnd(); ++it) {
            Menu* menu = *it;
            if (!(menu->mFlags & 2)) {
                menu->Update();
            }
        }
        fn_80009894();
    }
}

// Closes and deletes every menu.
extern "C" void fn_80009644() {
    MenuList::Iterator it = sMenus.Begin();
    while (!it.IsEnd()) {
        MenuList::Iterator next = sMenus.Advance(it, 1, true);
        Menu* menu = *it;
        if (!(menu->mFlags & 2)) {
            menu->Close();
        }
        delete menu;
        it = next;
    }
    sMenus.Clear();
}

// Moves it n nodes on (back if negative). Past either end it gives the end
// (or, with wrap, stays at the end going forward / gives the first node
// going back).
MenuList::Iterator MenuList::Advance(Iterator it, s16 n, bool wrap) {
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

// Deletes the closed menus.
extern "C" void fn_80009894() {
    MenuList::Iterator it = sMenus.Begin();
    while (!it.IsEnd()) {
        MenuList::Iterator next = sMenus.Advance(it, 1, true);
        Menu* menu = *it;
        if (menu->mFlags & 2) {
            delete menu;
            it = next;
        } else {
            ++it;
        }
    }
}

extern "C" void* fn_8000996C(unsigned long size) {
    return sMenuCells.Alloc(size);
}

extern "C" void fn_80009998(void* p) {
    CellArray* cells = &sMenuCells; // Free is a virtual call, not devirtualized
    cells->Free(sMenuCells.IndexOf(p));
}

extern "C" bool fn_800099E0(Menu* menu) {
    return sMenus.PushBack(menu);
}

extern "C" bool fn_80009A98(Menu* menu) {
    return sMenus.Remove(menu);
}

extern "C" bool fn_80009B68(void* p) {
    return sMenuCells.Contains(p);
}
