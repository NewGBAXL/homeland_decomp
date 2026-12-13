// The technique menu (alone and client): the player's techniques, sorted,
// with the ones the player cannot use now greyed out. It follows changes
// to the technique list, keeping the cursor on the chosen technique.
#ifdef MODULE_ALONE
#define gMsgNoTechniques lbl_2_rodata_3A9BC // link-all: the alone name (tools/linkall/map_nowhere.py)
#endif
#ifdef MODULE_CLIENT
#define gMsgNoTechniques lbl_3_rodata_26E88 // link-all: the client name (tools/linkall/map_nowhere.py)
#endif
#include "game/RelMenu.h"
#include "game/StateCCP.h"
#include "game/common.h"

extern "C" {
Menu* fn_80015AAC(MenuStack* stack, Menu* menu, s16 offset); // the menu offset places above (main.dol)
void fn_800159E8(MenuStack* stack, Menu* menu);                // closes menus down to menu (main.dol)
int fn_8002DF28(s16 x, s16 y, int color, const char* format, ...);
void GXSetChanMatColor(int chan, TextColor color);
extern TextColor lbl_804D919C; // item colour
extern TextColor lbl_804D91A0; // greyed-out item colour
}
extern const char* const gMsgNoTechniques; // placeholder name
const char* AbioName(int id);

static inline void SetColor(const TextColor& color) {
    GXSetChanMatColor(4, color);
}

// Techniques 0x9D-0xAF are drawn in green when usable.
static inline bool IsSpecialTechnique(int id) {
    return id >= 0x9D && id <= 0xAF;
}

#include "game/MenuTechnique.h"

MenuTechnique::Strategy::Strategy(MenuTechnique* menu) : MenuStrategyVariable(this, OnSelect, OnCancel) {
    mUsable.Clear();
    mMenu = menu;
    mTechs = (TechniqueArray*)((u8*)mMenu->mPlayer + 0x480);
    mSelected = 0;
}

MenuTechnique::Strategy::~Strategy() {
    mTechs->RemoveObserver(this);
}

void MenuTechnique::Strategy::Init() {
    Refresh(mMenu->mPlayer);
    mTechs->AddObserver(this);
}

void MenuTechnique::Strategy::OnChanged(TechniqueArray* techs) {
    Refresh(mMenu->mPlayer);
    int found = mTechs->IndexOf(mSelected);
    if (found != -1) {
        mMenu->mFrame->SetCursor(found);
    } else {
        Menu* above = fn_80015AAC(mMenu->mStack, mMenu, 1);
        if (above) {
            fn_800159E8(mMenu->mStack, above);
        }
    }
}

void MenuTechnique::Strategy::Refresh(CControllablePlayer* player) {
    if (!player) {
        while (true) {
        }
    }
    mTechs->Sort();
    mUsable.Clear();
    int n = Count();
    for (int i = 0; i < n; i++) {
        mUsable.Set(i, ((CTechniqueUser*)player)->CanUseTechnique(TechAt(i)));
    }
    ((MenuFrameRowCol*)mMenu->mFrame)->SetCount(Count());
}

int MenuTechnique::Strategy::OnSelect(void* user, int sel) {
    Strategy* self = (Strategy*)user;
    MenuTechnique* menu = self->mMenu;
    if (menu->mOnSelect) {
        return menu->mOnSelect(menu->mPlayer, menu, self->TechAt(sel));
    }
    return 0;
}

int MenuTechnique::Strategy::OnCancel(void* user) {
    MenuTechnique* menu = ((Strategy*)user)->mMenu;
    if (menu->mOnCancel) {
        return menu->mOnCancel(menu->mPlayer);
    }
    return 1;
}

int MenuTechnique::Strategy::Count() const {
    return mTechs->mCount;
}

int MenuTechnique::Strategy::TechAt(int index) const {
    if (Count() == 0) {
        return 0;
    }
    TechniqueArray* techs = mTechs;
    if (index < 0 || index >= techs->mCount) {
        while (true) {
        }
    }
    return techs->mIds[index];
}

int MenuTechnique::Strategy::Input(int sel, PlayerPad* pad) {
    if (Count() > 0) {
        mSelected = TechAt(sel);
    } else {
        mSelected = 0;
    }
    return MenuStrategyVariable::Input(sel, pad);
}

void MenuTechnique::Strategy::DrawEntry(int index, const MenuPoint& pos, MenuFrame* frame) const {
    if (Count() == 0 && index == -1) {
        SetColor((frame->mFrameFlags & 1) ? lbl_804D919C : lbl_804D91A0);
        fn_8002DF28(pos.x, pos.y, 0, gMsgNoTechniques);
        return;
    }
    int id = TechAt(index);
    if (!id) {
        fn_8002DF28(pos.x, pos.y, 0, "UNKNOWN");
        return;
    }
    if (IsSpecialTechnique(id) && IsSelectable(index)) {
        TextColor color = *(const TextColor*)&Color(0, 0x80, 0, 0xFF);
        GXSetChanMatColor(4, color);
    }
    const char* name = AbioName(id);
    fn_8002DF28(pos.x, pos.y, 0, name);
}

bool MenuTechnique::Strategy::IsSelectable(int index) const {
    if (Count() == 0) {
        return 0;
    }
    return mUsable.Get(index);
}

MenuTechnique::MenuTechnique(CControllablePlayer* player, MenuStack* stack, SelectHandler onSelect,
                             CancelHandler onCancel)
    : Menu(stack) {
    mPlayer = player;
    mOnSelect = onSelect;
    mOnCancel = onCancel;
}

