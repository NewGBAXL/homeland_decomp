// A host's connection to the master server (server.rel). Protocol notes:
// docs/NETWORK.md. Unlike the client's CSocketMS, this drives the server-side
// mps library directly: messages come from the system's pool and are written
// through mtNetStream readers/writers.
//
// Message meanings (IDs from 0x2000). The handlers keep ID-based names. The
// meanings come from the game's error texts where those apply, otherwise
// from HomeLandServer, a community server (GPL-3.0; facts only):
//   0x2000 login             0x2001 publish the world   0x2002/0x2003 search
//   0x2004 player counts     0x2005 destroy the world   0x2006 a world's address
//   0x2007 withdraw a mascot 0x2008 pending withdrawals 0x2009 matching server
//   0x200F start countdown   0x2010 echo (server-sent)  0x2011 login ready
//   0x2013 a player left     0x2014 firewall check      0x2015 a player joined
//   0x201B update comment    0x701D notice               (0x2012, 0x2016: open)
#ifdef MODULE_SERVER
#define lbl_4_bss_544AC gClientsActive // link-all: the server name (tools/linkall/map_nowhere.py)
#endif
#include "types.h"
#include "game/SSocketMS.h"

#define HANG() while (true) {}

extern "C" {
extern mpsPlayerServerSystem* lbl_4_bss_544AC;
extern const int lbl_804D965C;   // socket error code
extern const int lbl_804D9580;   // request timeout, seconds
extern const u8 lbl_804D9584;
extern const u8 lbl_804D9585;
extern int lbl_804D7984;
extern void* lbl_804D6FB8;
extern char lbl_8017CCD0[];      // host player name
extern int lbl_804D6DB8;         // guidance count
extern s16 gSocketRetryWait;
s64 OSGetTime();
int fn_800214EC();               // version/region byte
u8 fn_80023CDC();
void fn_8002D210(int);
void fn_8000D6F4(const char* text, int buttons, void* ctx, void (*cb)(SSocketMS*));
void fn_8000C728(void* frame, const char* text, int a);
char* strcpy(char* dst, const char* src); // strcpy
void OSYieldThread();
const char* fn_4_3250(int code);
int fn_4_145F4();                 // registered player count
void* memset(void* p, int c, u32 n);
int sprintf(char* buf, const char* fmt, ...);
}

#define gServerSystem lbl_4_bss_544AC
#define OS_TIMER_CLOCK (*(u32*)0x800000F8 / 4)
#define OSTicksToMilliseconds(ticks) ((ticks) / (OS_TIMER_CLOCK / 1000))

static inline void SendMessage(mpsPlayerServerSystem* sys, mpsMessage* msg) {
    if (sys->Send(msg) && sys->mLink && sys->mLink->mNeedsFlush) {
        sys->Flush();
    }
}

struct MsLoginReply {
    int result;
    s32 account;
    u8 key[16];
    s8 unk18;
    int status;
    char text1[0x101];
    char text2[0x101];
};

struct MsMatchReply {
    int result;
    u32 ip;
    u16 port;
};

struct MsJoinReply {
    int result;
    u32 ip;
    u32 unk8;
};

struct Ms2012Reply {
    int result;
    int b;
    s32 c;
    int d;
    int e;
};

struct Ms2008Reply {
    int result;
    s8 count;
    s32 values[35];
};

struct Ms2013Reply {
    int result;
    s32 value;
};

SSocketMS::SSocketMS() : SocketBase(lbl_804D965C) {
    Reset();
}

void SSocketMS::Reset() {
    ResetState();
    mMsg = 0;
}

void SSocketMS::Close2() {
    Reset();
}

void SSocketMS::AcquireMessage() {
    mMsg = gServerSystem->mPool.Acquire(0);
    if (!mMsg) {
        HANG();
    }
}

void SSocketMS::Close() {
    if (mState != 0) {
        OnError(0);
    }
    if (mMsg) {
        gServerSystem->mPool.Release(mMsg);
    }
    Reset();
}

void SSocketMS::Update() {
    SocketBase::Update();
    if (!mDisconnectCb.mPending) {
        switch (mState) {
        case 1:
            StateConnect();
            break;
        case 2:
            StateHandshake();
            break;
        case 3:
            break;
        case 4:
            StateConnected();
            break;
        case 5:
            StateOnline();
            break;
        case 6:
            StateFailed();
            break;
        }
    }
    if (mDisconnectCb.mPending) {
        mDisconnectCb.mPending = 0;
        OnError(mDisconnectCb.mCode);
    }
}

void SSocketMS::ResetState() {
    mState = 0;
    mSubState = 0;
    mHost[0] = 0;
    mPort = 0;
    mUnk144 = 0;
    mUnk148 = 0;
    mPendingId = 0xFFFF;
    mSentTime = 0;
    ClearCallbacks();
    mConnecting = 0;
    mError = 0;
    mCancelled = 0;
    mDispatching = 0;
    mGotPing = 0;
}

void SSocketMS::StateConnect() {
    if (!gServerSystem->Connect(mHost, mPort, lbl_804D9584, lbl_804D9585)) {
        Fail(0x3EB);
    } else {
        mState = 2;
        mSubState = 1;
        ScheduleError();
    }
}

void SSocketMS::StateHandshake() {
    switch (mSubState) {
    case 0:
        Fail(0x3EB);
        break;
    case 1:
        break;
    case 2:
        HandshakeDone();
        break;
    }
}

void SSocketMS::StateConnected() {
    if (!mErrorFrame || mErrorFrame->mTimer >= gSocketRetryWait) {
        ClearError();
        mConnecting = 0;
        mState = 5;
        if (mConnectCb.fn) {
            mConnectCb.fn(mConnectCb.ctx, 0);
        }
        memset(&mConnectCb, 0, sizeof(mConnectCb));
    }
}

void SSocketMS::StateOnline() {
    if (mSubState != 2) {
        OnError(0x409);
    } else if (mCancelled) {
        OnError(0x3F0);
    } else if (mPendingId != 0xFFFF) {
        s64 wide; // a 64-bit copy gives `this` r31 (found by decomp-permuter)
        s32 sent = wide = (s32)mSentTime;
        s32 elapsed = OSTicksToMilliseconds((s32)OSGetTime() - sent);
        s32 limit = lbl_804D9580 * 1000;
        if (mPendingId == 0x2001 || mPendingId == 0x2014) {
            limit += limit;
        }
        if (elapsed > limit) {
            OnError(0x41A);
        }
    }
}

void SSocketMS::StateFailed() {
    if (lbl_804D7984 == 0 && fn_80023CDC()) {
        ShowFailure();
    }
}

void SSocketMS::HandshakeDone() {
    if (mState != 2) {
        HANG();
    }
    if (mErrorFrame) {
        mErrorFrame->unk129 = 0;
    }
    mState = 4;
}

void SSocketMS::Fail(int code) {
    ClearError();
    OnError(code);
}

void SSocketMS::ShowFailure() {
    if (mError == 0) {
        HANG();
    }
    mState = 7;
    if (mUnk148 == 0) {
        fn_8000D6F4(fn_4_3250(mError), 3, this, OnFailureClosed);
    } else {
        if (mError == 0x41C) {
            const char* text = fn_4_3250(mError);
            fn_8000C728(lbl_804D6FB8, text, 1);
        } else {
            const char* text = fn_4_3250(0x41B);
            fn_8000C728(lbl_804D6FB8, text, 1);
        }
        FinishFailure();
    }
}

void SSocketMS::FinishFailure() {
    switch (mConnecting) {
    case 1:
        if (mConnectCb.fn) {
            mConnectCb.fn(mConnectCb.ctx, mError);
        }
        memset(&mConnectCb, 0, sizeof(mConnectCb));
        mConnecting = 0;
        break;
    default:
        if (mDisconnectCb.fn) {
            mDisconnectCb.fn(mDisconnectCb.ctx, mError, 0);
        }
        memset(&mDisconnectCb, 0, sizeof(mDisconnectCb));
        break;
    }
    ResetState();
}

void SSocketMS::OnFailureClosed(SSocketMS* self) {
    self->FinishFailure();
}

void SSocketMS::OnMessage(mpsMessage* msg) {
    if (mState == 5) {
        int id = (u16)msg->mId;
        mtNetStreamInputBuffer* r = msg->Reader();
        mMsg->Reset();
        mDispatching = 1;
        if (mPendingId != 0xFFFF && mPendingId == (u16)id) {
            mPendingId = 0xFFFF;
            mSentTime = 0;
        }
        switch ((u16)id) {
        case 0x701D:
            OnNotice(r);
            break;
        case 0x2009:
            OnMatchingServerReply(r);
            break;
        case 0x2000:
            OnLoginReply(r);
            break;
        case 0x2010:
            OnPing(r);
            break;
        case 0x2001:
            On2001Reply(r);
            break;
        case 0x2005:
            On2005Reply(r);
            break;
        case 0x2011:
            On2011Reply(r);
            break;
        case 0x2012:
            On2012Reply(r);
            break;
        case 0x200F:
            On200FReply(r);
            break;
        case 0x2004:
            On2004Reply(r);
            break;
        case 0x2008:
            On2008Reply(r);
            break;
        case 0x2014:
            On2014Reply(r);
            break;
        case 0x2013:
            On2013Reply(r);
            break;
        case 0x2015:
            On2015Reply(r);
            break;
        case 0x2016:
            On2016Reply(r);
            break;
        case 0x2007:
            On2007Reply(r);
            break;
        case 0x2006:
            OnJoinReply(r);
            break;
        case 0x201B:
            On201BReply(r);
            break;
        case 0x7001:
            break;
        }
        msg->EndRead();
        mDispatching = 0;
    }
}

void SSocketMS::Cancel() {
    mCancelled = 1;
}

void SSocketMS::SetNoticeCallbacks(void* ctx, MsTextCallback onText, MsReplyCallback on2013) {
    if (!IsConnected()) {
        HANG();
    }
    mNoticeCb.ctx = ctx;
    mNoticeCb.onText = onText;
    mNoticeCb.on2013 = on2013;
}

void SSocketMS::ClearCallbacks() {
    memset(&mConnectCb, 0, sizeof(mConnectCb));
    ClearDisconnectCallback();
    memset(&mLoginCb, 0, sizeof(mLoginCb));
    memset(&mMatchCb, 0, sizeof(mMatchCb));
    memset(&mJoinCb, 0, sizeof(mJoinCb));
    memset(&m2007Cb, 0, sizeof(m2007Cb));
    memset(&m2001Cb, 0, sizeof(m2001Cb));
    memset(&m2005Cb, 0, sizeof(m2005Cb));
    memset(&m2012Cb, 0, sizeof(m2012Cb));
    memset(&m2004Cb, 0, sizeof(m2004Cb));
    memset(&m2008Cb, 0, sizeof(m2008Cb));
    memset(&m2014Cb, 0, sizeof(m2014Cb));
    memset(&mNoticeCb, 0, sizeof(mNoticeCb));
}

void SSocketMS::Connect(int ctx, int cb, const char* host, int port) {
    if (mState != 0) {
        HANG();
    }
    mConnecting = 1;
    mState = 1;
    strcpy(mHost, host);
    mPort = port;
    mConnectCb.ctx = (void*)ctx;
    mConnectCb.fn = (SocketResultCallback)cb;
    fn_8002D210(2);
}

void SSocketMS::OnError(int code) {
    switch (mState) {
    case 0:
    case 6:
    case 7:
        return;
    }
    if (mDisconnectCb.mPending) {
        return;
    }
    CloseWaitFrame();
    mPendingId = 0xFFFF;
    mSentTime = 0;
    if (mDispatching) {
        mDisconnectCb.mPending = 1;
        mDisconnectCb.mCode = code;
        return;
    }
    mpsPlayerServerSystem* sys = gServerSystem;
    sys->Disconnect();
    mSubState = 0;
    for (int i = 0; i < 100; i++) {
        OSYieldThread();
    }
    if (sys->mBusy != 0) {
        HANG();
    }
    if (code == 0) {
        ResetState();
        return;
    }
    mError = code;
    if (mDisconnectCb.fn) {
        mDisconnectCb.fn(mDisconnectCb.ctx, mError, 1);
    }
    mState = 6;
}

void SSocketMS::SetDisconnectCallback(void* ctx, void* cb) {
    if (!IsConnected()) {
        HANG();
    }
    mDisconnectCb.ctx = ctx;
    mDisconnectCb.fn = (SocketDisconnectCallback)cb;
}

void SSocketMS::ClearDisconnectCallback() {
    mDisconnectCb.ctx = 0;
    mDisconnectCb.fn = 0;
}

void SSocketMS::Login(void* ctx, MsReplyCallback cb, s32 account, void* key, u8 sendAuth) {
    if (mMsg) {
        mLoginCb.ctx = ctx;
        mLoginCb.fn = cb;
        if (sendAuth) {
            u32 zero = 0;
            MpsAuth auth;
            auth.len1 = 4;
            auth.data1 = &zero;
            auth.len2 = 4;
            auth.data2 = &zero;
            mpsSendAuth(&auth);
        }
        mMsg->Reset();
        mMsg->mId = 0x2000;
        mtNetStreamOutputBuffer* w = mMsg->Writer();
        w->WriteS32(account);
        mtWriteData(w, key, 0x10, 0, 2);
        w->WriteU8(1);
        w->WriteS8(fn_800214EC());
        mMsg->Finish();
        SendMessage(gServerSystem, mMsg);
        mPendingId = 0x2000;
        mSentTime = OSGetTime();
    }
}

void SSocketMS::GetMatchingServer(void* ctx, MsReplyCallback cb) {
    if (mMsg) {
        mMatchCb.ctx = ctx;
        mMatchCb.fn = cb;
        mpsPlayerServerSystem* sys = gServerSystem;
        u32 zero = 0;
        MpsAuth auth;
        auth.len1 = 4;
        auth.data1 = &zero;
        auth.len2 = 4;
        auth.data2 = &zero;
        mpsSendAuth(&auth);
        mMsg->Reset();
        mMsg->mId = 0x2009;
        SendMessage(sys, mMsg);
        mPendingId = 0x2009;
        mSentTime = OSGetTime();
    }
}

void SSocketMS::JoinWorld(void* ctx, MsReplyCallback cb, s32 world, u16 token) {
    if (!IsConnected()) {
        HANG();
    }
    mJoinCb.ctx = ctx;
    mJoinCb.fn = cb;
    mpsPlayerServerSystem* sys = gServerSystem;
    mMsg->Reset();
    mMsg->mId = 0x2006;
    mtNetStreamOutputBuffer* w = mMsg->Writer();
    w->WriteS32(world);
    w->WriteS16(token);
    mMsg->Finish();
    SendMessage(sys, mMsg);
    mPendingId = 0x2006;
    mSentTime = OSGetTime();
}

void SSocketMS::Request2007(void* ctx, MsResultCallback cb, s32 a, s32 b, u16 c) {
    if (mMsg) {
        m2007Cb.ctx = ctx;
        m2007Cb.fn = cb;
        mpsPlayerServerSystem* sys = gServerSystem;
        mMsg->Reset();
        mMsg->mId = 0x2007;
        mtNetStreamOutputBuffer* w = mMsg->Writer();
        w->WriteS32(a);
        w->WriteS32(b);
        w->WriteS16(c);
        mMsg->Finish();
        SendMessage(sys, mMsg);
        mPendingId = 0x2007;
        mSentTime = OSGetTime();
    }
}

void SSocketMS::Request2005(void* ctx, MsResultCallback cb, int a) {
    if (mMsg) {
        m2005Cb.ctx = ctx;
        m2005Cb.fn = cb;
        mpsPlayerServerSystem* sys = gServerSystem;
        mMsg->Reset();
        mMsg->mId = 0x2005;
        mMsg->Writer()->WriteS8(a);
        mMsg->Finish();
        SendMessage(sys, mMsg);
        mPendingId = 0x2005;
        mSentTime = OSGetTime();
    }
}

void SSocketMS::Request2011(s32 a, int b, s32 c, int d, int e) {
    if (mMsg) {
        mpsPlayerServerSystem* sys = gServerSystem;
        mMsg->Reset();
        mMsg->mId = 0x2011;
        mtNetStreamOutputBuffer* w = mMsg->Writer();
        w->WriteS32(a);
        w->WriteU8(b);
        w->WriteS32(c);
        w->WriteU8(d);
        w->WriteU8(e);
        mMsg->Finish();
        SendMessage(sys, mMsg);
        mPendingId = 0x2011;
        mSentTime = OSGetTime();
    }
}

void SSocketMS::Request2012(void* ctx, MsReplyCallback cb) {
    if (mMsg) {
        m2012Cb.ctx = ctx;
        m2012Cb.fn = cb;
        mpsPlayerServerSystem* sys = gServerSystem;
        mMsg->Reset();
        mMsg->mId = 0x2012;
        SendMessage(sys, mMsg);
        mPendingId = 0x2012;
        mSentTime = OSGetTime();
    }
}

void SSocketMS::RegisterWorld(void* ctx, MsResultCallback cb, MsWorldRecord* world, int resumed) {
    if (mMsg) {
        u32 ip;
        m2001Cb.ctx = ctx;
        m2001Cb.fn = cb;
        mpsPlayerServerSystem* sys;
        (sys = gServerSystem)->GetLocalAddress(&ip);
        mMsg->Reset();
        mMsg->mId = 0x2001;
        mtNetStreamOutputBuffer* w = mMsg->Writer();
        w->WriteS8(resumed);
        w->WriteU32(ip);
        w->WriteString(lbl_8017CCD0);
        w->WriteS16((s16)world->location);
        w->WriteS8(world->startDelay);
        w->WriteString(world->password);
        w->WriteString(world->comment);
        w->WriteS8(fn_4_145F4());
        w->WriteS32(lbl_804D6DB8);
        w->WriteS8(world->repeat != 0);
        w->WriteU8(fn_800214EC());
        mMsg->Finish();
        SendMessage(sys, mMsg);
        mPendingId = 0x2001;
        mSentTime = OSGetTime();
    }
}

void SSocketMS::Request200F(void* ctx, MsResultCallback cb, u32 a, int b, int c) {
    if (mMsg) {
        m2004Cb.ctx = ctx;
        m2004Cb.fn = cb;
        mpsPlayerServerSystem* sys = gServerSystem;
        mMsg->Reset();
        mMsg->mId = 0x200F;
        mtNetStreamOutputBuffer* w = mMsg->Writer();
        w->WriteS32(a / 30);
        w->WriteS8(b);
        w->WriteS8(c);
        mMsg->Finish();
        SendMessage(sys, mMsg);
        mPendingId = 0x200F;
        mSentTime = OSGetTime();
    }
}

void SSocketMS::Request2004(void* ctx, MsResultCallback cb, int a, int b) {
    if (mMsg) {
        m2004Cb.ctx = ctx;
        m2004Cb.fn = cb;
        mpsPlayerServerSystem* sys = gServerSystem;
        mMsg->Reset();
        mMsg->mId = 0x2004;
        mtNetStreamOutputBuffer* w = mMsg->Writer();
        w->WriteS8(a);
        w->WriteS8(b);
        mMsg->Finish();
        SendMessage(sys, mMsg);
        mPendingId = 0x2004;
        mSentTime = OSGetTime();
    }
}

void SSocketMS::Request2008(void* ctx, MsReplyCallback cb) {
    m2008Cb.ctx = ctx;
    m2008Cb.fn = cb;
    mpsPlayerServerSystem* sys = gServerSystem;
    mMsg->Reset();
    mMsg->mId = 0x2008;
    SendMessage(sys, mMsg);
    mPendingId = 0x2008;
    mSentTime = OSGetTime();
}

void SSocketMS::Request2015(int count, s32* values) {
    mpsPlayerServerSystem* sys = gServerSystem;
    mMsg->Reset();
    mMsg->mId = 0x2015;
    mtNetStreamOutputBuffer* w = mMsg->Writer();
    w->WriteS8(count);
    for (int i = 0; i < count; i++) {
        w->WriteS32(values[i]);
    }
    mMsg->Finish();
    SendMessage(sys, mMsg);
    for (int i = 0; i < count; i++) {
    }
}

void SSocketMS::Request2014(void* ctx, MsResultCallback cb) {
    m2014Cb.ctx = ctx;
    m2014Cb.fn = cb;
    mpsPlayerServerSystem* sys = gServerSystem;
    u32 zero = 0;
    u32 ip;
    MpsAuth auth;
    auth.len1 = 4;
    auth.data1 = &zero;
    auth.len2 = 4;
    auth.data2 = &zero;
    mpsSendAuth(&auth);
    sys->GetLocalAddress(&ip);
    mMsg->Reset();
    mMsg->mId = 0x2014;
    mMsg->Writer()->WriteU32(ip);
    mMsg->Finish();
    SendMessage(sys, mMsg);
    mPendingId = 0x2014;
    mSentTime = OSGetTime();
}

void SSocketMS::Request201B(void* ctx, const char* text) {
    if (mMsg) {
        mpsPlayerServerSystem* sys = gServerSystem;
        mMsg->Reset();
        mMsg->mId = 0x201B;
        mMsg->Writer()->WriteString(text);
        mMsg->Finish();
        SendMessage(sys, mMsg);
    }
}

void SSocketMS::OnLoginReply(mtNetStreamInputBuffer* r) {
    s8 result;
    s8 status;
    s32 len1 = 0;
    s32 len2 = 0;
    MsLoginReply reply;
    r->ReadS8(&result);
    reply.result = result;
    r->ReadS32(&reply.account);
    mtReadData(r, reply.key, 0x10, 0, 2);
    r->ReadS8(&reply.unk18);
    r->ReadS8(&status);
    reply.status = status;
    r->ReadS32(&len1);
    if (len1 + 1 > 0x101) {
        len1 = 0x100;
    }
    mtReadData(r, reply.text1, len1, 0, 2);
    reply.text1[len1] = 0;
    r->ReadS32(&len2);
    if (len2 + 1 > 0x101) {
        len2 = 0x100;
    }
    mtReadData(r, reply.text2, len2, 0, 2);
    reply.text2[len2] = 0;
    mUnk144 = reply.unk18;
    if (mLoginCb.fn) {
        mLoginCb.fn(mLoginCb.ctx, &reply);
    }
    memset(&mLoginCb, 0, sizeof(mLoginCb));
}

void SSocketMS::OnPing(mtNetStreamInputBuffer* r) {
    s8 unk;
    u16 value;
    s32 token;
    r->ReadS8(&unk);
    r->ReadS32(&token);
    r->ReadU16(&value);
    mpsPlayerServerSystem* sys = gServerSystem;
    mMsg->mId = 0x2010;
    mMsg->Reset();
    mtNetStreamOutputBuffer* w = mMsg->Writer();
    w->WriteS32(token);
    w->WriteU16(value);
    mMsg->Finish();
    SendMessage(sys, mMsg);
    mGotPing = 1;
}

void SSocketMS::OnMatchingServerReply(mtNetStreamInputBuffer* r) {
    s8 result;
    MsMatchReply reply;
    r->ReadS8(&result);
    reply.result = result;
    r->ReadU32(&reply.ip);
    r->ReadU16(&reply.port);
    if (mMatchCb.fn) {
        mMatchCb.fn(mMatchCb.ctx, &reply);
    }
    memset(&mMatchCb, 0, sizeof(mMatchCb));
}

void SSocketMS::OnJoinReply(mtNetStreamInputBuffer* r) {
    s8 result;
    MsJoinReply reply;
    char ipText[16];
    r->ReadS8(&result);
    reply.result = result;
    r->ReadU32(&reply.ip);
    r->ReadU32(&reply.unk8);
    sprintf(ipText, "%d.%d.%d.%d", reply.ip >> 24, (reply.ip >> 16) & 0xFF, (reply.ip >> 8) & 0xFF,
            reply.ip & 0xFF);
    if (mJoinCb.fn) {
        mJoinCb.fn(mJoinCb.ctx, &reply);
    }
    memset(&mJoinCb, 0, sizeof(mJoinCb));
}

void SSocketMS::On201BReply(mtNetStreamInputBuffer* r) {
    s8 result;
    r->ReadS8(&result);
}

void SSocketMS::On2007Reply(mtNetStreamInputBuffer* r) {
    s8 result;
    r->ReadS8(&result);
    int value = result;
    if (m2007Cb.fn) {
        m2007Cb.fn(m2007Cb.ctx, value);
    }
    memset(&m2007Cb, 0, sizeof(m2007Cb));
}

void SSocketMS::On2005Reply(mtNetStreamInputBuffer* r) {
    s8 result;
    r->ReadS8(&result);
    int value = result;
    if (m2005Cb.fn) {
        m2005Cb.fn(m2005Cb.ctx, value);
    }
    memset(&m2005Cb, 0, sizeof(m2005Cb));
}

void SSocketMS::On2011Reply(mtNetStreamInputBuffer* r) {
    s8 result;
    r->ReadS8(&result);
}

void SSocketMS::On2012Reply(mtNetStreamInputBuffer* r) {
    s8 result;
    u8 b;
    u8 d;
    u8 e;
    Ms2012Reply reply;
    r->ReadS8(&result);
    reply.result = result;
    r->ReadU8(&b);
    reply.b = b;
    r->ReadS32(&reply.c);
    r->ReadU8(&d);
    reply.d = d;
    r->ReadU8(&e);
    reply.e = e;
    if (m2012Cb.fn) {
        m2012Cb.fn(m2012Cb.ctx, &reply);
    }
    memset(&m2012Cb, 0, sizeof(m2012Cb));
}

void SSocketMS::On2001Reply(mtNetStreamInputBuffer* r) {
    s8 result;
    r->ReadS8(&result);
    int value = result;
    if (m2001Cb.fn) {
        m2001Cb.fn(m2001Cb.ctx, value);
    }
    memset(&m2001Cb, 0, sizeof(m2001Cb));
}

void SSocketMS::On200FReply(mtNetStreamInputBuffer* r) {
    s8 result;
    r->ReadS8(&result);
    int value = result;
    if (m2004Cb.fn) {
        m2004Cb.fn(m2004Cb.ctx, value);
    }
    memset(&m2004Cb, 0, sizeof(m2004Cb));
}

void SSocketMS::On2004Reply(mtNetStreamInputBuffer* r) {
    s8 result;
    r->ReadS8(&result);
    int value = result;
    if (m2004Cb.fn) {
        m2004Cb.fn(m2004Cb.ctx, value);
    }
    memset(&m2004Cb, 0, sizeof(m2004Cb));
}

void SSocketMS::On2008Reply(mtNetStreamInputBuffer* r) {
    s8 result;
    Ms2008Reply reply;
    r->ReadS8(&result);
    reply.result = result;
    r->ReadS8(&reply.count);
    if ((u32)reply.count > 35) {
        reply.count = 35;
    }
    for (int i = 0; i < reply.count; i++) {
        r->ReadS32(&reply.values[i]);
    }
    if (m2008Cb.fn) {
        m2008Cb.fn(m2008Cb.ctx, &reply);
    }
    memset(&m2008Cb, 0, sizeof(m2008Cb));
    for (int i = 0; i < reply.count; i++) {
    }
}

void SSocketMS::On2014Reply(mtNetStreamInputBuffer* r) {
    s8 result;
    r->ReadS8(&result);
    int value = result;
    if (m2014Cb.fn) {
        m2014Cb.fn(m2014Cb.ctx, value);
    }
    memset(&m2014Cb, 0, sizeof(m2014Cb));
}

void SSocketMS::On2013Reply(mtNetStreamInputBuffer* r) {
    s8 result;
    Ms2013Reply reply;
    r->ReadS8(&result);
    reply.result = result;
    r->ReadS32(&reply.value);
    if (mNoticeCb.on2013) {
        mNoticeCb.on2013(mNoticeCb.ctx, &reply);
    }
}

void SSocketMS::On2015Reply(mtNetStreamInputBuffer* r) {
    s8 result;
    r->ReadS8(&result);
}

void SSocketMS::OnNotice(mtNetStreamInputBuffer* r) {
    s16 kind;
    s32 len;
    char text[0x101];
    r->ReadS16(&kind);
    r->ReadS32(&len);
    if (len + 1 > 0x101) {
        len = 0x100;
    }
    mtReadData(r, text, len, 0, 2);
    text[len] = 0;
    if (mNoticeCb.onText) {
        mNoticeCb.onText(mNoticeCb.ctx, text);
    }
}

void SSocketMS::On2016Reply(mtNetStreamInputBuffer* r) {
    s8 result;
    r->ReadS8(&result);
    int value = result;
    if (m2016Cb.fn) {
        m2016Cb.fn(m2016Cb.ctx, value);
    }
    memset(&m2016Cb, 0, sizeof(m2016Cb));
}

s16 SSocketMS::GetUnk144Seconds() {
    return mUnk144 * 30;
}

u8 SSocketMS::Unk24() {
    return mGotPing != 0;
}

// The mps library's message pool, instantiated here.
void mpsMessagePool::Release(mpsMessage* msg) {
    if (msg) {
        msg->Unk0C();
        mStack.Push(msg);
    }
}

u8 mpsMessageStack::Push(mpsMessage* msg) {
    if (mTop >= mCapacity - 1) {
        return 0;
    }
    mData[++mTop] = msg;
    return 1;
}

mpsMessage* mpsMessagePool::Acquire(int flags) {
    mpsMessage* msg = 0;
    if (mStack.mTop != -1) {
        msg = mStack.Pop();
    }
    return msg;
}

mpsMessage* mpsMessageStack::Pop() {
    if (mTop == -1) {
        return 0;
    }
    return mData[mTop--];
}
