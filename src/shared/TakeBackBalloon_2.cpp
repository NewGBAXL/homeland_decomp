// NetStartupTask, the network bring-up task's base (client and alone;
// the split is misnamed TakeBackBalloon_2): runs the module's start and
// poll steps, shows the wait frame meanwhile, and on an error shows it and
// waits before calling back. Placeholder names.
#include "types.h"
#include "game/NetStartupTask.h"
#include "game/SocketBase.h"
#include "game/common.h"
#ifdef MODULE_SERVER
#include "server/TakeBackBalloon_2.h"
#endif
#ifdef MODULE_ALONE
#include "alone/TakeBackBalloon_2.h"
#endif

extern "C" {
void fn_8002D1BC(int n);                // the progress (main.dol)
int fn_80021388(void* settings);       // 1: the connection retries (main.dol)
void fn_8000D6F4(int message, int buttons, void* arg, void (*onClose)(void*)); // a message box (main.dol)
int fn_3_3480(int code);                // an error's message
extern u8 lbl_8017C848[];               // the network settings (main.dol)
extern const int lbl_804D9650[1];          // the wait messages (main.dol)
extern const int lbl_804D9654[1];
extern const int lbl_804D9664;
}

// The wait frame's closed flag.
static const u8 sClosed = 0x40;

NetStartupTask::NetStartupTask() {
    Reset();
}

NetStartupTask::~NetStartupTask() {
    if (mState != 0) {
        Abort();
    }
    if (mWaitFrame) {
        ((u8*)mWaitFrame)[2] |= sClosed;
    }
    Reset();
}

void NetStartupTask::Reset() {
    mState = 0;
    mArg = 0;
    mCallback = 0;
    mResult = 0;
    mRunning = 0;
    mQuiet = 0;
#ifdef MODULE_ALONE
    mShowWait = 0; // (alone shows no wait mark)
#else
    mShowWait = 1;
#endif
    mWaitFrames = 0;
    mWaitFrame = 0;
    mDelay = 0;
}

void NetStartupTask::Start(void* arg, Callback callback, int quiet) {
    Reset();
    mArg = arg;
    mCallback = callback;
    mRunning = 1;
    mResult = Unk08();
    mQuiet = quiet;
    if (mResult == 0) {
        OpenWait();
        mState = 1;
    } else {
        mState = 3;
    }
}

void NetStartupTask::Abort() {
    Stop();
    Reset();
}

void NetStartupTask::Stop() {
    if (mRunning) {
        if (mState == 1) {
            Unk10();
        }
        Unk14();
        mRunning = 0;
    }
    CloseWait();
}

void NetStartupTask::Update() {
    switch (mState) {
    case 1:
        Poll();
        break;
    case 3:
        ShowError();
        break;
    case 5:
        RetryWait();
        break;
    case 6:
        Finish();
        break;
    }
}

void NetStartupTask::Poll() {
    if (mShowWait && mWaitFrames < 0xD2) {
        fn_8002D1BC(1);
        mWaitFrames++;
    }
    mResult = Unk18();
    if (mResult == 0) {
        if (Unk1C() == 1) {
            CloseWait();
            mResult = Unk20();
            if (mResult == 0) {
                mState = 6;
            } else {
                mState = 3;
            }
        }
    } else {
        CloseWait();
        Unk24();
        mState = 3;
    }
}

static void OnErrorClosed(void* arg);

// The wait frame was closed (cancel).
static void OnWaitClosed(void* arg) {
    NetStartupTask* t = (NetStartupTask*)arg;
    t->mWaitFrame = 0;
    t->mResult = -0x3E5;
    t->Fail();
}

void NetStartupTask::ShowError() {
    fn_8000D6F4(fn_3_3480(mResult), 3, this, OnErrorClosed);
    mState = 4;
}

static void OnErrorClosed(void* arg) {
    ((NetStartupTask*)arg)->Fail();
}

void NetStartupTask::Fail() {
    if (mResult == 0) {
        while (true) {
        }
    }
    CloseWait();
    if (fn_80021388(lbl_8017C848) == 1) {
        mWaitFrame = new FrameNetWait(lbl_804D9664);
        mDelay = 2;
    } else {
        mDelay = 0;
    }
    mState = 5;
}

void NetStartupTask::RetryWait() {
    if (--mDelay > 0) {
        return;
    }
    Stop();
    switch (mResult) {
    case 0:
        if (mResult == 0) {
            while (true) {
            }
        }
        break;
    default:
        mState = 6;
        break;
    }
}

void NetStartupTask::Finish() {
    if (mCallback) {
        mCallback(mArg, mResult);
    }
    if (mResult == 0) {
        if (mShowWait) {
            fn_8002D1BC(0xD2 - mWaitFrames);
            fn_8002D1BC(0x2A);
        }
        mState = 2;
    } else {
        Abort();
    }
}

void NetStartupTask::OpenWait() {
    if (mShowWait && !mWaitFrame) {
        mWaitFrame = new FrameNetWait(this, OnWaitClosed, mQuiet ? lbl_804D9654[0] : lbl_804D9650[0]);
    }
}

void NetStartupTask::CloseWait() {
    if (mWaitFrame) {
        ((u8*)mWaitFrame)[2] |= sClosed;
        mWaitFrame = 0;
    }
}
