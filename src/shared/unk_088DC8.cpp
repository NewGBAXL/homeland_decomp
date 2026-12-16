// The network error watch (client unk_088DC8, server unk_0E0F4C; CNetStartupTask uses it): polls for a
// network error, tells its owner (1), then shows the error's message once
// the pad is free and tells the owner again (0) when it is closed.
// Placeholder names.
#include "types.h"
#ifdef MODULE_SERVER
#include "server/unk_088DC8.h"
#endif
#include "game/common.h"

extern "C" {
int fn_3_33E0();                   // the current network error (0: none)
int fn_3_3308(int code);           // an error's message
void fn_8001BFB8();
void fn_8000D984(int a, int b);
u8 fn_80023CDC();                  // the pad is free (main.dol)
void fn_8000D6F4(int message, int buttons, void* arg, void (*onClose)(void*)); // a message box
extern int lbl_804D70B4;
extern s8 lbl_804D70B0;
extern int lbl_804D7984;
}

typedef void (*NetErrorCallback)(void* ctx, int raised);

struct NetLinkTask {
    NetLinkTask();

    /* 0x0 */ int mState; // 0 off, 1 watching, 2 raised, 3 shown
    /* 0x4 */ void* mContext;
    /* 0x8 */ NetErrorCallback mCallback;
    /* 0xC */ int mError;
};

extern "C" {
void fn_3_88DF8(NetLinkTask* w);
void fn_3_88EC8(NetLinkTask* w);
void fn_3_88F68(NetLinkTask* w);
void fn_3_88FD0(void* arg);
}

NetLinkTask::NetLinkTask() {
    fn_3_88DF8(this);
}

extern "C" void fn_3_88DF8(NetLinkTask* w) {
    w->mState = 0;
    w->mContext = 0;
    w->mCallback = 0;
    w->mError = 0;
}

extern "C" void fn_3_88E10(NetLinkTask* w, void* ctx, NetErrorCallback callback) {
    fn_3_88DF8(w);
    w->mContext = ctx;
    w->mCallback = callback;
    w->mState = 1;
}

extern "C" void fn_3_88E5C(NetLinkTask* w) {
    int state;
    do {
        state = w->mState;
        switch (state) {
        case 1:
            fn_3_88EC8(w);
            break;
        case 2:
            fn_3_88F68(w);
            break;
        }
    } while (w->mState != state);
}

#ifdef MODULE_SERVER
// Whether the error is being shown (server).
extern "C" int fn_4_E104C(NetLinkTask* w) {
    switch (w->mState) {
    case 2:
    case 3:
        return 1;
    }
    return 0;
}
#endif

extern "C" void fn_3_88EC8(NetLinkTask* w) {
    w->mError = fn_3_33E0();
    if (w->mError) {
#ifndef MODULE_SERVER
        fn_8001BFB8();
#endif
        u8 close = 0;
        if (lbl_804D70B4 == 3 && lbl_804D70B0) {
            close = 1;
        }
        if (close) {
            fn_8000D984(3, 0);
        }
        if (w->mCallback) {
            w->mCallback(w->mContext, 1);
        }
        w->mState = 2;
    }
}

extern "C" void fn_3_88F68(NetLinkTask* w) {
    if (lbl_804D7984 == 0 && fn_80023CDC()) {
        fn_8000D6F4(fn_3_3308(w->mError), 3, w, fn_3_88FD0);
        w->mState = 3;
    }
}

extern "C" void fn_3_88FD0(void* arg) {
    NetLinkTask* w = (NetLinkTask*)arg;
    if (w->mCallback) {
        w->mCallback(w->mContext, 0);
    }
    fn_3_88DF8(w);
}
