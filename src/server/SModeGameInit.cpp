// The host's game start mode (server; RTTI "SModeGameInit", mode 0x10):
// sets up the game tasks and the network, then runs the start flow of the
// boot mode: a new world (17), a continued one (18), a destroyed one (19)
// or the connection test (20), and goes on to SModeGame. Placeholder names.
#include "types.h"
#include "game/ModeState.h"
#include "game/TaskManager.h"
#include "game/SModeGame.h"

void SetNextMode(Mode* mode);

// The states it starts; only their constructors are needed here.
#define STATE_BODY(size)                                                       \
    virtual void Draw();                                                       \
    virtual int GetStatus();                                                   \
    u8 unk[size - 0xC];

class SModeStateInit : public ModeState {
public:
    SModeStateInit(Mode* owner);
    STATE_BODY(0xD0)
};

class SModeStateConnectTest : public ModeState {
public:
    SModeStateConnectTest(Mode* owner);
    STATE_BODY(0x1E8)
};

class SModeStateServerWorldCreate : public ModeState {
public:
    SModeStateServerWorldCreate(Mode* owner);
    STATE_BODY(0x138)
};

class SModeStateWorldContinue : public ModeState {
public:
    SModeStateWorldContinue(Mode* owner);
    STATE_BODY(0x138)
};

class SModeStateWorldDestroy : public ModeState {
public:
    SModeStateWorldDestroy(Mode* owner);
    STATE_BODY(0xB8)
};

extern "C" {
extern int lbl_804D6D48; // boot mode
extern u8 lbl_804D6DCC;  // direct-IP mode (no master server)
void fn_8000586C(int, int);
void fn_8002D144(int);
void fn_8002D19C(void);
void fn_4_6A12C(); // the network layer's frame (SNetStartupTask.cpp)
void fn_4_6A220(void* ctx, void (*callback)(void* ctx, bool ok)); // starts it
void fn_4_6A268(); // stops it
}

class SModeGameInit : public Mode {
public:
    SModeGameInit();
    virtual void Enter();
    virtual void Exit();
    virtual void Update();
    virtual void Draw();

    void UpdateNewWorld();
    void UpdateContinue();
    void UpdateDestroy();
    void UpdateConnectTest();
    static void OnNetStartup(void* ctx, bool ok);

    static SModeGameInit* sInstance;

    /* 0x410 */ int mStep; // 0 the start flow, 1 the network started, 2 it failed
};

SModeGameInit* SModeGameInit::sInstance;

inline int IsOffline() {
    return lbl_804D6DCC;
}

SModeGameInit::SModeGameInit() : Mode(0x10) {
    sInstance = this;
}

void SModeGameInit::Enter() {
    gTaskProcessManager.MarkAllEntries();
    gTaskProcessManager.SetupGameTasks();
    gTaskDrawManager.MarkAllEntries();
    gTaskDrawManager.SetupGameTasks();
    fn_4_6A220(this, OnNetStartup);
    switch (lbl_804D6D48) {
    case 17:
        if (!IsOffline()) {
            fn_8002D144(0xD);
        } else {
            fn_8002D144(0x10);
        }
        ChangeState(new (this) SModeStateInit(this));
        break;
    case 18:
        if (!IsOffline()) {
            fn_8002D144(0xE);
        } else {
            fn_8002D144(0x11);
        }
        ChangeState(new (this) SModeStateInit(this));
        break;
    case 19:
        if (!IsOffline()) {
            fn_8002D144(0xF);
        } else {
            fn_8002D144(0x12);
        }
        ChangeState(new (this) SModeStateInit(this));
        break;
    case 20:
        fn_8002D144(0xD);
        ChangeState(new (this) SModeStateConnectTest(this));
        break;
    }
    mStep = 0;
}

void SModeGameInit::Exit() {
    fn_8002D19C();
    fn_4_6A268();
}

void SModeGameInit::Update() {
    switch (mStep) {
    case 0:
        if (mState != NULL) {
            mState->Update();
        }
        switch (lbl_804D6D48) {
        case 17:
            UpdateNewWorld();
            break;
        case 18:
            UpdateContinue();
            break;
        case 19:
            UpdateDestroy();
            break;
        case 20:
            UpdateConnectTest();
            break;
        case 21:
            break;
        default:
            while (true) {
            }
        }
        if (mState->GetStatus() == 2) {
            fn_8000586C(0xB, 0);
        }
        break;
    case 1:
        fn_4_6A12C();
        break;
    case 2:
        switch (mState->mId) {
        case 0xB:
            fn_8000586C(2, 0);
            break;
        default:
            fn_8000586C(0xB, 0);
            break;
        }
        break;
    }
    TaskManager* process = &gTaskProcessManager;
    process->Execute();
}

void SModeGameInit::Draw() {
    mState->Draw();
    TaskManager* draw = &gTaskDrawManager;
    draw->Execute();
}

void SModeGameInit::UpdateNewWorld() {
    ModeState* state = mState;
    if (state->GetStatus() == 1) {
        switch (state->mId) {
        case 5:
            fn_8002D19C();
            ChangeState(new (this) SModeStateServerWorldCreate(this));
            break;
        case 6:
            break;
        case 7:
            SetNextMode(new SModeGame());
            break;
        }
    }
}

void SModeGameInit::UpdateContinue() {
    ModeState* state = mState;
    if (state->GetStatus() == 1) {
        switch (state->mId) {
        case 5:
            ChangeState(new (this) SModeStateWorldContinue(this));
            break;
        case 8:
            SetNextMode(new SModeGame());
            break;
        }
    }
}

void SModeGameInit::UpdateDestroy() {
    ModeState* state = mState;
    if (state->GetStatus() == 1) {
        switch (state->mId) {
        case 5:
            ChangeState(new (this) SModeStateWorldDestroy(this));
            break;
        case 9:
            fn_8000586C(0xB, 0);
            break;
        }
    }
}

void SModeGameInit::UpdateConnectTest() {
    ModeState* state = mState;
    if (state->GetStatus() == 1) {
        switch (state->mId) {
        case 0xB:
            fn_8000586C(2, 0);
            break;
        }
    }
}

void SModeGameInit::OnNetStartup(void* ctx, bool ok) {
    if (ok) {
        ((SModeGameInit*)ctx)->mStep = 1;
    } else {
        ((SModeGameInit*)ctx)->mStep = 2;
    }
}
