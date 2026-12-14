// The host game mode's world-creation state (server; RTTI
// "SModeStateServerWorldCreate"): offline, sets the world up locally and
// saves it; otherwise shows the world-creation menu (unless the record is
// already set), publishes the world to the master server, starts the god
// system or saves the new world, and reports done (8) or failed (9).
// Placeholder names.
#include "types.h"
#include "game/ModeState.h"
#include "game/SSocketMS.h"

// MenuWorldCreate::MenuWorldCreate (MenuWorldCreateStrategy.cpp), by its symbol.
#define fn_4_A1AEC __ct__15MenuWorldCreateFPvP9MenuStackPFPvPC13MsWorldRecord_vPFPv_vPC13MsWorldRecord
extern "C" {
void fn_4_6A12C(); // the network layer's frame (placeholder)
void fn_80030A38(int a, int b);
void fn_8000C980(void* a);
void* fn_80013694(u32 size); // allocates (placeholder)
int fn_80015538(int a);
void fn_8000586C(int a, int b);
void fn_800081BC(MsWorldRecord* world); // sets the world up offline (placeholder)
void fn_4_A1AEC(void* menu, void* ctx, int a, void (*done)(void*, const MsWorldRecord*), void (*cancel)(void*),
                MsWorldRecord* world); // the world-creation menu (MenuWorldCreateStrategy; placeholder)
void fn_4_64DF0(); // starts the god system (placeholder)
void fn_4_64D60(); // its frame
extern u8 lbl_804D6DCC;           // direct-IP mode (no master server)
extern s8 lbl_804D6D58;           // the world record is set
extern void* lbl_804D6FB8;
extern MsWorldRecord lbl_8017C690; // the world's record
}
void StartSave(void (*done)(int result));
extern SSocketMS lbl_4_bss_54548; // the master-server socket (SNetStartupTask.cpp)
extern u8 lbl_4_bss_54520;        // the world was continued/published
extern int lbl_4_bss_53FAC;       // the god system's state (2: running)

class SModeStateServerWorldCreate : public ModeState {
public:
    SModeStateServerWorldCreate(Mode* owner);
    virtual void Enter();
    virtual void Exit();
    virtual void Update();
    virtual void Draw();
    virtual int GetStatus();

    void ShowMenu();
    static void OnCreated(void* ctx, const MsWorldRecord* world);
    static void OnCancelled(void* ctx);
    void Publish();
    static void OnPublished(void* ctx, int result);
    void StartGod();
    void WaitGod();
    void Save();
    static void OnSaved(int result);
    void SetUpOffline();

    static SModeStateServerWorldCreate* sInstance;

    /* 0x0C */ int mStep; // 0 menu, 1 publish, 2/3 god, 4/5 save, 6 offline, 7 waiting, 8 done, 9 failed
    /* 0x10 */ WorldPublisher mPublisher;
};

SModeStateServerWorldCreate* SModeStateServerWorldCreate::sInstance;

SModeStateServerWorldCreate::SModeStateServerWorldCreate(Mode* owner)
    : ModeState(7, owner), mPublisher(&lbl_4_bss_54548, &lbl_4_bss_54548) {
    sInstance = this;
}

void SModeStateServerWorldCreate::Enter() {
    if ((int)lbl_804D6DCC == 1) {
        mStep = 6;
        return;
    }
    if (lbl_804D6D58) {
        mStep = 1;
        return;
    }
    mStep = 0;
    fn_80030A38(0, 0x1E);
}

void SModeStateServerWorldCreate::Exit() {
    fn_8000C980(lbl_804D6FB8);
}

void SModeStateServerWorldCreate::Update() {
    fn_4_6A12C();
    mPublisher.Update();
    switch (mStep) {
    case 0:
        ShowMenu();
        break;
    case 1:
        Publish();
        break;
    case 2:
        StartGod();
    case 3:
        WaitGod();
        break;
    case 4:
        Save();
        break;
    case 6:
        SetUpOffline();
        break;
    case 7: // waiting for a callback
        break;
    }
}

void SModeStateServerWorldCreate::Draw() {}

int SModeStateServerWorldCreate::GetStatus() {
    switch (mStep) {
    case 8:
        return 1;
    case 9:
        return 2;
    }
    return 0;
}

void SModeStateServerWorldCreate::ShowMenu() {
    void* menu = fn_80013694(0x30);
    if (menu) {
        fn_4_A1AEC(menu, this, fn_80015538(0), OnCreated, OnCancelled, &lbl_8017C690);
    }
    mStep = 7;
}

void SModeStateServerWorldCreate::OnCreated(void* ctx, const MsWorldRecord* world) {
    lbl_8017C690 = *world;
    sInstance->mStep = 1;
}

void SModeStateServerWorldCreate::OnCancelled(void* ctx) {
    fn_8000586C(0xB, 0);
}

void SModeStateServerWorldCreate::Publish() {
    mPublisher.Publish(this, OnPublished, &lbl_8017C690, 0);
    mStep = 7;
}

void SModeStateServerWorldCreate::OnPublished(void* ctx, int result) {
    if (result == 0) {
        lbl_4_bss_54520 = 1;
        if (lbl_8017C690.startDelay == 0) {
            sInstance->mStep = 4;
            return;
        }
        sInstance->mStep = 2;
        return;
    }
    sInstance->mStep = 9;
}

void SModeStateServerWorldCreate::StartGod() {
    fn_4_64DF0();
    mStep = 3;
}

void SModeStateServerWorldCreate::WaitGod() {
    fn_4_64D60();
    if (lbl_4_bss_53FAC == 2) {
        mStep = 8;
    }
}

void SModeStateServerWorldCreate::Save() {
    StartSave(OnSaved);
    mStep = 5;
}

void SModeStateServerWorldCreate::OnSaved(int result) {
    if (result == 0) {
        sInstance->mStep = 8;
        return;
    }
    sInstance->mStep = 9;
}

void SModeStateServerWorldCreate::SetUpOffline() {
    lbl_4_bss_54520 = 1;
    fn_800081BC(&lbl_8017C690);
    StartSave(OnSaved);
    mStep = 7;
}
