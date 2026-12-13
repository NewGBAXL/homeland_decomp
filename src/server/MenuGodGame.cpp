// The god's game menu (server): a ring of the game items (the settings, the
// world comment, the log, and starting, ending or saving the game by the
// mode), the items themselves and the yes/no questions they ask. The
// settings menu is MIRingGameComment.cpp. Names are placeholders.
// objdiff scores .data low, though the unit links byte-identical: ours
// keeps weak MenuRing/MenuItemRing vtables that the link drops.
#include "types.h"
static const u8 sFrameHidden[1] = {0x40};
#include "game/common.h"
#include "game/SCreature.h"
#include "game/GodState.h"
#include "game/main/Frame.h"
#include "game/main/Menu.h"
#include "game/main/Pad.h"
#include "game/main/Sheet.h"
#include "game/GodGameMenu.h"

#define HANG() while (true) {}

extern "C" {
int sprintf(char* buf, const char* format, ...);
void fn_80012418(void* frame);
void* __ct__16FrameWorldStatusFv(void* mem); // FrameWorldStatus::FrameWorldStatus(), the game menu's panel (a 0x18-byte frame)
u8 fn_4_33750(SCreature* c);        // kicks a player (placeholder)
void fn_4_64E48(int a);
void fn_4_99890(GodState* s, const char* text); // shows a message (MenuRing)
}
extern const char* const lbl_4_rodata_263B4[]; // "Kick %s?"
extern const char* const lbl_4_rodata_263B0[]; // the kick failed
extern int lbl_4_bss_53FAC;
extern "C" {
char* strcpy(char* dst, const char* src);
int fn_8001BCF4(int a, int port, void (*change)(void), void (*done)(int result), int b, char* text, int d,
                int e);                     // the software keyboard (main.dol)
const char* fn_8001C28C(void);              // its text
void fn_8001BF98(int port);                 // closes it
void Open__11MenuGodKickFssPvPFPvPv_v(int x, int y, void* user, void (*chosen)(void*, SCreature*)); // MenuGodKick::Open, the player list (MenuScroll.cpp)
extern s16 lbl_804D58A8; // the keyboard's place
extern s16 lbl_804D58AA;
extern u8 lbl_804D7639;
extern const char* const lbl_804D96AC[]; // main.dol's texts
extern const char* const lbl_804D96B0[];
extern const char* const lbl_804D96B4[];
extern const char* const lbl_804D96B8[];
extern const char* const lbl_804D96C4[];
extern const char* const lbl_804D96C8[];
extern const char* const lbl_804D96CC[];
}
extern WorldComment lbl_8017C690;    // the world record
// The master-server socket (SSocketMS.h, which pulls in RelFrame.h; only
// these here).
class SSocketMS {
public:
    u8 unk0[0x14];
    virtual ~SSocketMS();
    virtual void Update();
    virtual bool Unk10();
    virtual bool IsConnected();
    void Request201B(void* ctx, const char* text);
};
extern SSocketMS lbl_4_bss_54548;
extern const PlayerPad lbl_4_rodata_29E70; // the god's pad (MenuRing.cpp)
extern const char* const lbl_4_rodata_26314[]; // labels and questions (unk_094DC4)
extern const char* const lbl_4_rodata_262FC[];
extern const char* const lbl_4_rodata_262F8[];
extern const char* const lbl_4_rodata_262F0[];
extern const char* const lbl_4_rodata_262F4[];
extern const char* const lbl_4_rodata_262EC[];
extern const char* const lbl_4_rodata_26330[];

// The god's log (GodChargeSheet.cpp).
class GodChargeSheet : public ChargeSheet {
public:
    virtual const char* GetLine(int i);
    virtual char* GetEntry(int i);
    virtual int GetCapacity();
    virtual void SetTag(int i, int tag);
    virtual u16 GetTag(int i);
};
extern GodChargeSheet gGodChargeSheet;
void OpenChargeSheetLeft(int count, MenuStack* stack, ChargeSheet* sheet);
void OpenGameSettings(MenuStack* stack); // MIRingGameComment.cpp

FrameText* gCommentInput;
FrameText* gCommentTitle;
WorldComment gCommentRecord;

static inline GodState* Screen() { return (GodState*)gActingList.mState; }
// The menu's stack, read through a call: the yes/no questions then load it
// before building their points.
static inline MenuStack* StackOf(Menu* menu) { return menu->mStack; }
static inline void OnCommentChange();
static inline void OnCommentDone(int result);

// The game items. Their methods are inline: the original emits them (and
// the two keyboard callbacks) after this file's __sinit, in the reverse
// order of the items' construction there.
class MIRingGameComment : public MenuItemRing {
public:
    MIRingGameComment() {
        gCommentTitle = 0;
        gCommentInput = 0;
    }
    virtual const char* GetLabel(void* user) {
        return lbl_4_rodata_26314[0];
    }
    virtual int IsEnabled(void* user) {
        SSocketMS* s = &lbl_4_bss_54548;
        if (s != 0 && s->IsConnected() && s->Unk10()) {
            return 1;
        }
        return 0;
    }
    virtual int Run(void* user, Menu* menu) {
        gCommentRecord = lbl_8017C690;
        char* text = gCommentRecord.mComment;
        u8 port = lbl_4_rodata_29E70.mPort;
        fn_8001BCF4(0x32, port, OnCommentChange, OnCommentDone, 0, text, -1, 3);
        lbl_804D58A8 = 0x44;
        lbl_804D58AA = 0xC8;
        lbl_804D7639 = 1;
        gCommentTitle = new FrameText(0x44, 0x64, lbl_4_rodata_262F8[0]);
        gCommentInput = new FrameText(0x44, 0x8C, 0x19, 2);
        gCommentInput->SetWrappedText(text, 0x33);
        return 1;
    }
};
class MIRingGameKick : public MenuItemRing {
public:
    MIRingGameKick() : mOn(0) {}
    virtual void Update(void* user, Menu* menu) {
        if ((u8)IsEnabled(user)) {
            PlayerPad pad = *(PlayerPad*)((u8*)gActingList.m1BC + 0x7C);
            if ((u8)(fn_80022DE0(&pad) ? (lbl_8030A138[pad.mPort].mButtons >> 6) & 1 : 0)) {
                fn_80029D18(4);
                mOn = !mOn;
            }
        }
    }

    /* 0x8 */ s8 mOn;
};
class MIRingGameConfig : public MIRingGameKick {
public:
    MIRingGameConfig() {}
    virtual const char* GetLabel(void* user) {
        if (mOn) {
            return lbl_804D96C8[0];
        }
        return lbl_804D96C4[0];
    }
    virtual int Run(void* user, Menu* menu) {
        if (mOn) {
            Open__11MenuGodKickFssPvPFPvPv_v(0x3C, 0x8C, user, AskKick);
            return 0;
        }
        OpenGameSettings(menu->mStack);
        return 0;
    }
};
class MIRingGameLog : public MenuItemRing {
public:
    MIRingGameLog() {}
    virtual const char* GetLabel(void* user) {
        return lbl_4_rodata_262FC[0];
    }
    virtual int Run(void* user, Menu* menu) {
        GodChargeSheet* sheet = &gGodChargeSheet;
        if (sheet->mHead == 0) {
            fn_4_99890(Screen(), lbl_4_rodata_26330[0]);
            return 3;
        }
        OpenChargeSheetLeft(sheet->mHead, (MenuStack*)gActingList.m1BC, sheet);
        return 0;
    }
};
class MIRingGameWorldClearLobbyExit : public MenuItemRing {
public:
    MIRingGameWorldClearLobbyExit() {}
    virtual const char* GetLabel(void* user) {
        return lbl_804D96B4[0];
    }
    virtual int Run(void* user, Menu* menu) {
        MenuRingYesNo* m = new MenuRingYesNo(Pt(0x140, 0xF0), user, StackOf(menu), OnRestart, 1, 0, Pt(0, 0),
                                             *(const char* const*)lbl_4_rodata_262F0);
        fn_80012418(m->mFrame);
        return 0;
    }
};
class MIRingGameStart : public MenuItemRing {
public:
    MIRingGameStart() {}
    virtual const char* GetLabel(void* user) {
        return lbl_804D96B8[0];
    }
    virtual int Run(void* user, Menu* menu) {
        MenuRingYesNo* m = new MenuRingYesNo(Pt(0x140, 0xF0), user, StackOf(menu), OnStart, 1, 0, Pt(0, 0),
                                             *(const char* const*)lbl_4_rodata_262F4);
        fn_80012418(m->mFrame);
        return 0;
    }
};
class MIRingGameExit : public MenuItemRing {
public:
    MIRingGameExit() {}
    virtual const char* GetLabel(void* user) {
        return lbl_804D96B0[0];
    }
    virtual int Run(void* user, Menu* menu) {
        MenuRingYesNo* m = new MenuRingYesNo(Pt(0x140, 0xF0), user, StackOf(menu), OnExit, 1, 0, Pt(0, 0),
                                             *(const char* const*)lbl_4_rodata_262EC);
        fn_80012418(m->mFrame);
        return 0;
    }
};
class MIRingGameSave : public MenuItemRing {
public:
    MIRingGameSave() {}
    virtual const char* GetLabel(void* user) {
        return lbl_804D96AC[0];
    }
    virtual int IsEnabled(void* user) {
        return 1;
    }
    virtual int Run(void* user, Menu* menu) {
        MenuRingYesNo* m = new MenuRingYesNo(Pt(0x140, 0xF0), user, StackOf(menu), OnSave, 1, 1, Pt(0, 0),
                                             *(const char* const*)lbl_804D96CC);
        fn_80012418(m->mFrame);
        return 0;
    }
};


static MenuLayout sLayout = {{0}, 0, 136.0f};

MIRingGameSave gGameSave;
MIRingGameExit gGameExit;
MIRingGameStart gGameStart;
MIRingGameWorldClearLobbyExit gGameLobbyExit;
MIRingGameLog gGameLog;
MIRingGameConfig gGameConfig;
MIRingGameComment gGameComment;
MenuGodGame* gGodGameMenu;
static char sKickQuestion[0x100];

MenuGodGame* OpenGodGameMenu(int mode) {
    if (gGodGameMenu != 0) {
        return gGodGameMenu;
    }
    if (mode == 0) {
        HANG();
    }
    for (int i = 0; i < 8; i++) {
        sLayout.mItems[i] = 0;
    }
    sLayout.mItems[4] = &gGameLog;
    switch (mode) {
    case 2:
        sLayout.mItems[2] = &gGameStart;
        break;
    case 1:
        sLayout.mItems[2] = &gGameExit;
        sLayout.mItems[6] = &gGameSave;
        break;
    case 3:
        sLayout.mItems[2] = &gGameLobbyExit;
        break;
    }
    sLayout.mItems[0] = &gGameConfig;
    sLayout.mItems[1] = &gGameComment;
    gGameConfig.mOn = 0;
    fn_80029D18(0x14);
    MenuGodGame* m = new MenuGodGame(Pt(0x140, 0xF0), (MenuStack*)gActingList.m1BC, &sLayout, 4, 1, Pt(0, 0), "");
    gGodGameMenu = m;
    m->mKick = 0;
    return m;
}

MenuGodGame::MenuGodGame(const MenuPoint& center, MenuStack* stack, MenuLayout* layout, int dir, u8 flag,
                         const MenuPoint& offset, const char* caption)
    : MenuRing(center, 0, stack, layout, dir, flag, offset, caption) {
    if (gGodGameMenu != 0) {
        HANG();
    }
    void* mem = Frame::operator new(0x18);
    if (mem != 0) {
        mem = __ct__16FrameWorldStatusFv(mem);
    }
    mPanel = (Frame*)mem;
}

MenuGodGame::~MenuGodGame() {
    gGodGameMenu = 0;
    mKick = 0;
    mPanel->mFlags |= sFrameHidden[0];
}

void MenuGodGame::Update() {
    Menu::Update();
}

int OnSave(void* user, int choice, MenuRingYesNo* menu) {
    switch (choice) {
    case 1:
        gActingList.SaveNow();
        gGodGameMenu->Close();
        return 1;
    case 2:
        return 1;
    default:
        return 1;
    }
}

int OnExit(void* user, int choice, MenuRingYesNo* menu) {
    switch (choice) {
    case 1:
        gActingList.StartShutdown();
        gGodGameMenu->Close();
        return 1;
    case 2:
        return 1;
    default:
        return 1;
    }
}

int OnRestart(void* user, int choice, MenuRingYesNo* menu) {
    switch (choice) {
    case 1:
        gActingList.StartRestart();
        gGodGameMenu->Close();
        return 1;
    case 2:
        return 1;
    default:
        return 1;
    }
}

int OnStart(void* user, int choice, MenuRingYesNo* menu) {
    switch (choice) {
    case 1:
        if (lbl_4_bss_53FAC == 3) {
            fn_4_64E48(0);
        }
        gGodGameMenu->Close();
        return 1;
    case 2:
        return 1;
    default:
        return 1;
    }
}

int OnKick(void* user, int choice, MenuRingYesNo* menu);

void AskKick(void* user, SCreature* c) {
    sprintf(sKickQuestion, lbl_4_rodata_263B4[0], c->GetName());
    gGodGameMenu->mKick = c;
    MenuRingYesNo* m =
        new MenuRingYesNo(Pt(0x140, 0xF0), user, StackOf(gGodGameMenu), OnKick, 1, 0, Pt(0, 0), sKickQuestion);
    fn_80012418(m->mFrame);
}

int OnKick(void* user, int choice, MenuRingYesNo* menu) {
    switch (choice) {
    case 1: {
        SCreature* c = gGodGameMenu->mKick;
        if (c != 0) {
            if (c->mZone != 0 && !c->mFlags48 && ((SAccountPlayer*)c)->m4EC != 0) {
                if (c->mType == 0x8011) {
                    if (!fn_4_33750(c)) {
                        fn_4_99890((GodState*)gActingList.mState, lbl_4_rodata_263B0[0]);
                    }
                } else {
                    fn_4_99890((GodState*)gActingList.mState, lbl_4_rodata_263B0[0]);
                }
            } else {
                fn_4_99890((GodState*)gActingList.mState, lbl_4_rodata_263B0[0]);
            }
        } else {
            fn_4_99890((GodState*)gActingList.mState, lbl_4_rodata_263B0[0]);
        }
        gGodGameMenu->Close();
        return 1;
    }
    case 2:
        return 1;
    default:
        return 1;
    }
}

#pragma push
#pragma opt_dead_assignments off
static inline void OnCommentDone(int result) {
    // Declared here: the original addresses it by symbol, not from the
    // .bss base like the other comment globals.
    extern char gGodComment[];
    if (result == 2) {
        strcpy(gGodComment, fn_8001C28C());
        char* text = gCommentRecord.mComment;
        strcpy(text, gGodComment);
        lbl_8017C690 = gCommentRecord;
        lbl_4_bss_54548.Request201B(0, gGodComment);
    }
    if (gCommentInput != 0) {
        gCommentInput->mFlags |= sFrameHidden[0];
    }
    if (gCommentTitle != 0) {
        gCommentTitle->mFlags |= sFrameHidden[0];
    }
    fn_8001BF98(lbl_4_rodata_29E70.mPort);
}
#pragma pop

static inline void OnCommentChange() {
    gCommentInput->SetWrappedText(fn_8001C28C(), 0x33);
}

char gGodComment[0x104]; // the comment being typed
