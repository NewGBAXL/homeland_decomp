// The host game mode's world-destroy state (server; RTTI
// "SModeStateWorldDestroy"): withdraws the world from the master server
// (unless offline), then deletes the saved world; reports done (4) or failed
// (5). Placeholder names.
#include "types.h"
#include "game/ModeState.h"
#include "game/SSocketMS.h"
#include "game/WorldWithdrawer.h"

extern "C" {
void fn_4_6A12C(); // the network layer's frame (placeholder)
void fn_8002D1BC(int a);
void fn_80006350(void (*done)(int result), MsWorldRecord* world); // deletes a saved world (placeholder)
extern u8 lbl_804D6DCC;           // direct-IP mode (no master server)
extern MsWorldRecord lbl_8017C690; // the world's record
}
extern SSocketMS lbl_4_bss_54548; // the master-server socket (SNetStartupTask.cpp)


class SModeStateWorldDestroy : public ModeState {
public:
    SModeStateWorldDestroy(Mode* owner);
    virtual void Enter();
    virtual void Exit();
    virtual void Update();
    virtual void Draw();
    virtual int GetStatus();

    static void OnWithdrawn(void* ctx, int result);
    static void OnDeleted(int result);

    static SModeStateWorldDestroy* sInstance;

    /* 0x0C */ int mStep; // 0 withdraw, 1 withdrawing, 2 delete, 3 deleting, 4 done, 5 failed
    /* 0x10 */ WorldWithdrawer mWithdrawer;
};

SModeStateWorldDestroy* SModeStateWorldDestroy::sInstance;

SModeStateWorldDestroy::SModeStateWorldDestroy(Mode* owner)
    : ModeState(9, owner), mWithdrawer(&lbl_4_bss_54548, &lbl_4_bss_54548) {
    sInstance = this;
    if ((int)lbl_804D6DCC == 0) {
        mStep = 0;
    } else {
        mStep = 2;
    }
}

void SModeStateWorldDestroy::Enter() {}

void SModeStateWorldDestroy::Exit() {}

void SModeStateWorldDestroy::Update() {
    fn_4_6A12C();
    switch (mStep) {
    case 0:
        mWithdrawer.Withdraw(this, OnWithdrawn, 0);
        mStep = 1;
        break;
    case 1:
        mWithdrawer.Update();
        break;
    case 2:
        ((u8*)&lbl_8017C690)[0x81] = 0; // (past MsWorldRecord's known fields)
        fn_80006350(OnDeleted, &lbl_8017C690);
        mStep = 3;
        break;
    case 3: // deleting (its callback finishes)
        break;
    }
}

void SModeStateWorldDestroy::Draw() {}

int SModeStateWorldDestroy::GetStatus() {
    switch (mStep) {
    case 4:
        return 1;
    case 5:
        return 2;
    }
    return 0;
}

void SModeStateWorldDestroy::OnWithdrawn(void* ctx, int result) {
    if (result == 0) {
        fn_8002D1BC(1);
        sInstance->mStep = 2;
        return;
    }
    sInstance->mStep = 5;
}

void SModeStateWorldDestroy::OnDeleted(int result) {
    if (result == 0) {
        sInstance->mStep = 4;
        return;
    }
    sInstance->mStep = 5;
}
