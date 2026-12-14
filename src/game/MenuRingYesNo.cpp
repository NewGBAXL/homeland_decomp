// main.dol 0x80016B04-0x80016DDC: MenuRingYesNo, a yes/no menu on a ring,
// with its two ring items. The menu's destructor is inline (emitted after
// Close), which puts MenuRing's RTTI before MenuRingYesNo's in .data.
// NONMATCHING: code and data match, but the translation patch overwrote one
// byte of MIRingYesNo_No's RTTI (0x804D567F, the low byte of its base-list
// pointer, 0xE0 -> 0x4E 'N') when it wrote "No" over the Japanese label.
#include "game/main/Menu.h"

// The "yes" item.
class MIRingYesNo_Yes : public MenuItemRing {
public:
    // The translation patch NUL-padded the English label to the Japanese
    // one's length.
    virtual const char* GetLabel(void* user) { return "Yes\0"; }
    virtual int IsEnabled(void* user) { return 1; }
    virtual int Run(void* user, Menu* menu) {
        MenuRingYesNo* m = static_cast<MenuRingYesNo*>(menu);
        return m->mCallback(user, 1, m);
    }
};

// The "no" item.
class MIRingYesNo_No : public MenuItemRing {
public:
    virtual const char* GetLabel(void* user) { return "No\0\0\0\0"; }
    virtual int IsEnabled(void* user) { return 1; }
    virtual int Run(void* user, Menu* menu) {
        MenuRingYesNo* m = static_cast<MenuRingYesNo*>(menu);
        return m->mCallback(user, 2, m);
    }
};

static MIRingYesNo_Yes sYes;
static MIRingYesNo_No sNo;

static int Close(void* user, MenuRingYesNo* menu, int code);

static MenuLayout sLayout = {
    {0, 0, &sNo, 0, 0, 0, &sYes, 0},
    (void*)Close,
    96.0f,
};

MenuRingYesNo::MenuRingYesNo(const MenuPoint& center, void* user, MenuStack* stack,
                             MenuRingYesNoCallback callback, u8 flag, u8 swap,
                             const MenuPoint& offset, const char* caption)
    : MenuRing(center, user, stack, &sLayout, swap ? 6 : 2, flag, offset, caption) {
    mCallback = callback;
}

static int Close(void* user, MenuRingYesNo* menu, int code) {
    switch (code) {
    case -1:
        return menu->mCallback(user, 0, menu);
    case -2:
        return menu->mCallback(user, 3, menu);
    default:
        while (true) {
        }
    }
}
