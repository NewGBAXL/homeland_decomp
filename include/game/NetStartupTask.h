#ifndef GAME_NETSTARTUPTASK_H
#define GAME_NETSTARTUPTASK_H

#include "types.h"

// Brings the network interface up (DHCP, PPP or static IP) and keeps it
// running: starts it, shows a wait frame while it polls, and on an error
// shows the error and calls back. The base class is TakeBackBalloon_2.cpp
// (misnamed split); each module derives from it. Data is declared before
// the virtuals, so the vptr lands at 0x1C. Placeholder names.
class NetStartupTask {
public:
    typedef void (*Callback)(void* arg, int result);

    /* 0x00 */ int mState;     // 0 idle, 1 polling, 2 up, 3 error, 4 error shown, 5 retry wait, 6 done
    /* 0x04 */ void* mArg;
    /* 0x08 */ Callback mCallback;
    /* 0x0C */ int mResult;    // 0: fine, else an error code
    /* 0x10 */ s8 mRunning;
    /* 0x11 */ s8 mShowWait;   // advance the progress while polling
    /* 0x12 */ s16 mWaitFrames;
    /* 0x14 */ class FrameNetWait* mWaitFrame;
    /* 0x18 */ s16 mDelay;
    /* 0x1A */ u8 mQuiet;      // the wait frame's other message
    /* 0x1C */ // vtable

    NetStartupTask();          // fn_3_88668
    ~NetStartupTask();         // fn_3_886A4
    void Reset();              // fn_3_88734
    void Start(void* arg, Callback callback, int quiet); // fn_3_88768
    void Abort();              // fn_3_887FC
    void Stop();               // fn_3_88830
    void Update();             // fn_3_888A4
    void Poll();               // fn_3_88914
    void ShowError();          // fn_3_88A40
    void Fail();               // fn_3_88AAC
    void RetryWait();          // fn_3_88B40
    void Finish();             // fn_3_88BA0
    void OpenWait();           // fn_3_88C24
    void CloseWait();          // fn_3_88CB4

    virtual int Unk08() = 0;  // starts it (0: fine)
    virtual void Unk0C() = 0;
    virtual void Unk10() = 0; // cancels a poll
    virtual void Unk14() = 0; // shuts it down
    virtual int Unk18() = 0;  // polls (0: fine)
    virtual int Unk1C() = 0;  // 1: up
    virtual int Unk20() = 0;  // after it came up (0: fine)
    virtual void Unk24() = 0; // a poll failed
};

// The network error watch the startup sequence keeps (unk_088DC8.cpp, which
// defines it in full; placeholder name).
class NetLinkTask {
public:
    NetLinkTask();
    void Start(void* ctx, void (*callback)(void* ctx, bool ok));
    void Stop();
    void Update();

    u8 unk0[0x10];
};

#endif
