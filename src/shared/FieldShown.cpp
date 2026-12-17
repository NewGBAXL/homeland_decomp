// Hides the field while the local player is in a menu view (client
// CellArray.cpp / alone CellArray.cpp, named by dtk after the
// TCellArray<Particle> RTTI the original emits here): the field is drawn
// unless the player's shown condition is 6, its input mode is 13 or it is
// in the fourth step or later of an action. On a change the field and the
// background colour are switched. Names are placeholders.
// NONMATCHING (96%): the input-mode test is made a flag (cntlzw) in the
// original, and the two colours' stack slots are swapped. (TCellArray<
// Particle>'s RTTI and vtable, once split here, are ParticleSystem's.)
#include "types.h"
#include "game/common.h"
#include "game/Camera.h"
#include "game/StateCCP.h"

#define HANG() while (true) {}

#ifdef MODULE_ALONE
#define fn_3_9CAEC fn_2_32DEC
#endif

struct GXColor {
    u8 r, g, b, a;
};

extern "C" {
void fn_800307AC(const GXColor* color); // the background colour
void fn_3_9CAEC(u8 on);
}
extern CCreature* gLocalPlayer;
void FieldSetVisible(CameraField* f, u8 on);

#define CAMERA ((u8*)&gCamera)

static inline u8 IsMenuMode(CControllablePlayer* p) {
    u8 menu = p->GetInputMode() == 13;
    return menu;
}

static u8 sShown = 1;
// Switch even if nothing changed: a global, as CModeGame sets it on entry.
#ifdef MODULE_ALONE
#define sFirst lbl_2_data_D7E1
#else
#define sFirst lbl_3_data_1F6C9
#endif
u8 sFirst = 1;

void UpdateFieldShown() {
    CControllablePlayer* p = (CControllablePlayer*)gLocalPlayer;
    CMyPlayer* pl = (CMyPlayer*)p;
    if (p == 0) {
        HANG();
    }
    u8 inMenu = 1;
    if (((u8*)p)[0x308] != 6 && !IsMenuMode(p)) {
        inMenu = 0;
    }
    u8 shown = 0;
    if (!inMenu) {
        u8 busy = 0;
        if (pl->unk72D && pl->unk730 >= 4) {
            busy = 1;
        }
        if (!busy) {
            shown = 1;
        }
    }
    if (sFirst || sShown != shown) {
        if (shown) {
            FieldSetVisible(gCamera.GetField(), 1);
            GXColor c = *(GXColor*)(CAMERA + CAM_OFS(0x200));
            fn_800307AC(&c);
            fn_3_9CAEC(1);
        } else {
            GXColor black = {0, 0, 0, 0xFF};
            fn_800307AC(&black);
            FieldSetVisible(gCamera.GetField(), 0);
            fn_3_9CAEC(0);
        }
    }
    sShown = shown;
    sFirst = 0;
}
