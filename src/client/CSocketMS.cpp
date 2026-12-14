// Client connection to the master server (njzbnpup.chunsoft.co.jp:12417).
// Protocol notes: docs/NETWORK.md.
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
#include "types.h"
#include "game/CSocket.h"
#include "game/NetMessage.h"

#define HANG() while (true) {}

extern "C" {
extern const int lbl_804D965C;  // socket error code
extern const int lbl_804D9580;  // request timeout, seconds
s64 OSGetTime();
int fn_800214EC();              // version/region byte (6 or 2)
int strcmp(const char* a, const char* b); // strcmp
void fn_8001B72C(char* dst, const char* src, int n);
void* memset(void* p, int c, u32 n);
int sprintf(char* buf, const char* fmt, ...);
}

#define OS_TIMER_CLOCK (*(u32*)0x800000F8 / 4)
#define OSTicksToMilliseconds(ticks) ((ticks) / (OS_TIMER_CLOCK / 1000))
#define OSDiffTick(t1, t0) ((s32)(t1) - (s32)(t0))

// Reply of 0x2000 (login).
struct MsLoginReply {
    int result;
    s32 account;
    u8 key[16];
    s8 unk18;
    int status;
    char text1[0x101];
    char text2[0x101];
};

// Reply of 0x2009: the matching server to reconnect to.
struct MsMatchReply {
    int result;
    u32 ip;
    u16 port;
};

struct Ms2012Reply {
    int result;
    int b;
    s32 c;
    int d;
    int e;
};

// Reply of 0x2006 (join): the world host's address.
struct MsJoinReply {
    int result;
    u32 ip;
    u32 unk8;
};

CSocketMS::CSocketMS() : CSocket(1, lbl_804D965C) {}

void CSocketMS::Init() {
    CSocket::Init();
    mPendingId = 0xFFFF;
    mSentTime = 0;
    ClearCallbacks();
}

void CSocketMS::Update() {
    CSocket::Update();
    if (mState == 5 && mPendingId != 0xFFFF) {
        s32 sent = (s32)mSentTime;
        if ((s32)OSTicksToMilliseconds((s32)OSGetTime() - sent) > lbl_804D9580 * 1000) {
            OnError(0x41A);
        }
    }
}

void CSocketMS::OnError(int code) {
    mPendingId = 0xFFFF;
    mSentTime = 0;
    CSocket::OnError(code);
}

void CSocketMS::OnMessage(NetMessage* msg) {
    u16 id;
    msg->ReadU16(&id);
    if (mPendingId != 0xFFFF && mPendingId == id) {
        mPendingId = 0xFFFF;
        mSentTime = 0;
    }
    switch (id) {
    case 0x40:
        OnPing(msg);
        break;
    case 0x2000:
        OnLoginReply(msg);
        break;
    case 0x2009:
        OnMatchingServerReply(msg);
        break;
    case 0x2007:
        On2007Reply(msg);
        break;
    case 0x2005:
        On2005Reply(msg);
        break;
    case 0x2011:
        On2011Reply(msg);
        break;
    case 0x2012:
        On2012Reply(msg);
        break;
    case 0x2002:
        OnWorldListReply(msg);
        break;
    case 0x2003:
        OnWorldEntry(msg);
        break;
    case 0x2006:
        OnJoinReply(msg);
        break;
    case 0x7001:
    case 0x701D:
        break;
    }
}

void CSocketMS::Unk38() {
    CSocket::Unk38();
    ClearCallbacks();
}

void CSocketMS::ClearCallbacks() {
    memset(&mLoginCb, 0, sizeof(mLoginCb));
    memset(&mMatchCb, 0, sizeof(mMatchCb));
    memset(&m2007Cb, 0, sizeof(m2007Cb));
    memset(&m2005Cb, 0, sizeof(m2005Cb));
    memset(&m2012Cb, 0, sizeof(m2012Cb));
    memset(&mListCb, 0, 0x1F68);
    memset(&mJoinCb, 0, sizeof(mJoinCb));
}

void CSocketMS::Login(void* ctx, MsReplyCallback cb, s32 account, void* key, u8 sendAuth) {
    if (!IsConnected()) {
        HANG();
    }
    mLoginCb.ctx = ctx;
    mLoginCb.fn = cb;
    if (sendAuth) {
        u32 zero = 0;
        MpsAuth auth;
        auth.len1 = 4;
        auth.data1 = &zero;
        auth.len2 = 4;
        auth.data2 = &zero;
        mpsSendAuth(mSession, &auth);
    }
    NetMessage* msg = mpsBeginSend(mSession);
    msg->WriteU16(0x2000);
    msg->WriteS32(account);
    msg->WriteData(key, 0x10);
    msg->WriteU8(0);
    msg->WriteS8(fn_800214EC());
    mpsEndSend(mSession);
    mPendingId = 0x2000;
    mSentTime = OSGetTime();
}

void CSocketMS::GetMatchingServer(void* ctx, MsReplyCallback cb) {
    if (!IsConnected()) {
        HANG();
    }
    mMatchCb.ctx = ctx;
    mMatchCb.fn = cb;
    u32 zero = 0;
    MpsAuth auth;
    auth.len1 = 4;
    auth.data1 = &zero;
    auth.len2 = 4;
    auth.data2 = &zero;
    mpsSendAuth(mSession, &auth);
    mpsBeginSend(mSession)->WriteU16(0x2009);
    mpsEndSend(mSession);
    mPendingId = 0x2009;
    mSentTime = OSGetTime();
}

void CSocketMS::JoinWorld(void* ctx, MsReplyCallback cb, s32 world, u16 token) {
    if (!IsConnected()) {
        HANG();
    }
    mJoinCb.ctx = ctx;
    mJoinCb.fn = cb;
    NetMessage* msg = mpsBeginSend(mSession);
    msg->WriteU16(0x2006);
    msg->WriteS32(world);
    msg->WriteU16(token);
    mpsEndSend(mSession);
    mPendingId = 0x2006;
    mSentTime = OSGetTime();
}

void CSocketMS::Request2007(void* ctx, MsResultCallback cb, s32 a, s32 b, u16 c) {
    if (!IsConnected()) {
        HANG();
    }
    m2007Cb.ctx = ctx;
    m2007Cb.fn = cb;
    NetMessage* msg = mpsBeginSend(mSession);
    msg->WriteU16(0x2007);
    msg->WriteS32(a);
    msg->WriteS32(b);
    msg->WriteU16(c);
    mpsEndSend(mSession);
    mPendingId = 0x2007;
    mSentTime = OSGetTime();
}

void CSocketMS::Request2005(void* ctx, MsResultCallback cb, int a) {
    if (!IsConnected()) {
        HANG();
    }
    m2005Cb.ctx = ctx;
    m2005Cb.fn = cb;
    NetMessage* msg = mpsBeginSend(mSession);
    msg->WriteU16(0x2005);
    msg->WriteS8(a);
    mpsEndSend(mSession);
    mPendingId = 0x2005;
    mSentTime = OSGetTime();
}

void CSocketMS::Request2011(s32 a, int b, s32 c, int d, int e) {
    if (!IsConnected()) {
        HANG();
    }
    NetMessage* msg = mpsBeginSend(mSession);
    msg->WriteU16(0x2011);
    msg->WriteS32(a);
    msg->WriteU8(b);
    msg->WriteS32(c);
    msg->WriteU8(d);
    msg->WriteU8(e);
    mpsEndSend(mSession);
    mPendingId = 0x2011;
    mSentTime = OSGetTime();
}

void CSocketMS::Request2012(void* ctx, MsReplyCallback cb) {
    if (!IsConnected()) {
        HANG();
    }
    m2012Cb.ctx = ctx;
    m2012Cb.fn = cb;
    mpsBeginSend(mSession)->WriteU16(0x2012);
    mpsEndSend(mSession);
    mPendingId = 0x2012;
    mSentTime = OSGetTime();
}

u8 CSocketMS::Unk24() {
    return 0;
}

void CSocketMS::SearchWorlds(void* ctx, MsReplyCallback cb, MsWorldSearch* search) {
    if (!IsConnected()) {
        HANG();
    }
    mListCb.ctx = ctx;
    mListCb.fn = cb;
    mList.sentTime = OSGetTime();
    NetMessage* msg = mpsBeginSend(mSession);
    msg->WriteU16(0x2002);
    msg->WriteS16(search->location);
    msg->WriteS8(search->range);
    msg->WriteString(search->name);
    msg->WriteS8(search->players);
    msg->WriteS8(search->elapsed);
    msg->WriteS8(search->password);
    msg->WriteS8(search->priority);
    msg->WriteS8(fn_800214EC());
    mpsEndSend(mSession);
    mPendingId = 0x2002;
    mSentTime = OSGetTime();
}

void CSocketMS::OnPing(NetMessage* msg) {
    MpsPing ping;
    mpsReadPing(msg, &ping);
    mpsSendPing(mSession, ping);
}

void CSocketMS::OnLoginReply(NetMessage* msg) {
    s8 result;
    s8 status;
    s32 len1 = 0;
    s32 len2 = 0;
    MsLoginReply reply;
    msg->ReadS8(&result);
    reply.result = result;
    msg->ReadS32(&reply.account);
    msg->ReadData(reply.key, 0x10);
    msg->ReadS8(&reply.unk18);
    msg->ReadS8(&status);
    reply.status = status;
    msg->ReadS32(&len1);
    if (len1 > 0x101) {
        HANG();
    }
    msg->ReadString(reply.text1);
    msg->ReadS32(&len2);
    if (len2 > 0x101) {
        HANG();
    }
    msg->ReadString(reply.text2);
    mLoginCb.fn(mLoginCb.ctx, &reply);
    memset(&mLoginCb, 0, sizeof(mLoginCb));
}

void CSocketMS::OnMatchingServerReply(NetMessage* msg) {
    s8 result;
    MsMatchReply reply;
    msg->ReadS8(&result);
    reply.result = result;
    msg->ReadU32(&reply.ip);
    msg->ReadU16(&reply.port);
    mMatchCb.fn(mMatchCb.ctx, &reply);
    memset(&mMatchCb, 0, sizeof(mMatchCb));
}

void CSocketMS::On2007Reply(NetMessage* msg) {
    s8 result;
    msg->ReadS8(&result);
    m2007Cb.fn(m2007Cb.ctx, result);
    memset(&m2007Cb, 0, sizeof(m2007Cb));
}

void CSocketMS::On2005Reply(NetMessage* msg) {
    s8 result;
    msg->ReadS8(&result);
    int value = result;
    if (m2005Cb.fn) {
        m2005Cb.fn(m2005Cb.ctx, value);
    }
    memset(&m2005Cb, 0, sizeof(m2005Cb));
}

void CSocketMS::On2011Reply(NetMessage* msg) {
    s8 result;
    msg->ReadS8(&result);
}

void CSocketMS::On2012Reply(NetMessage* msg) {
    s8 result;
    u8 b;
    u8 d;
    u8 e;
    Ms2012Reply reply;
    msg->ReadS8(&result);
    reply.result = result;
    msg->ReadU8(&b);
    reply.b = b;
    msg->ReadS32(&reply.c);
    msg->ReadU8(&d);
    reply.d = d;
    msg->ReadU8(&e);
    reply.e = e;
    if (m2012Cb.fn) {
        m2012Cb.fn(m2012Cb.ctx, &reply);
    }
    memset(&m2012Cb, 0, sizeof(m2012Cb));
}

void CSocketMS::OnWorldListReply(NetMessage* msg) {
    s8 result;
    msg->ReadS8(&result);
    mList.result = result;
    msg->ReadS8(&mList.count);
    msg->ReadS32(&mList.unk8);
    mList.received = 0;
    if (mList.count == 0) {
        mListCb.fn(mListCb.ctx, &mList);
        memset(&mListCb, 0, 0x1F68);
    } else {
        s32 sent = (s32)mList.sentTime;
        mList.latency = OSTicksToMilliseconds((s32)OSGetTime() - sent);
    }
}

void CSocketMS::OnWorldEntry(NetMessage* msg) {
    s8 repeat;
    s32 len;
    char ipText[16];
    char name[0x100];
    if (mList.received >= mList.count) {
        HANG();
    }
    len = 0;
    MsWorldEntry* entry = &mList.worlds[mList.received];
    msg->ReadS32(&entry->id);
    msg->ReadU32(&entry->ip);
    msg->ReadS32(&len);
    if ((u32)len <= sizeof(entry->hostName) - 1) {
        msg->ReadString(entry->hostName);
    } else {
        msg->ReadString(name);
        fn_8001B72C(entry->hostName, name, sizeof(entry->hostName) - 1);
        HANG();
    }
    msg->ReadU16(&entry->token);
    msg->ReadS16(&entry->location);
    msg->ReadS32(&entry->minutes);
    msg->ReadS32(&len);
    if (len > 0x11) {
        HANG();
    }
    msg->ReadString(entry->password);
    if (strcmp(entry->password, "0") == 0) {
        entry->password[0] = 0;
    }
    msg->ReadS32(&len);
    if (len > 0x101) {
        HANG();
    }
    msg->ReadString(entry->comment);
    msg->ReadS8(&entry->connected);
    msg->ReadS8(&entry->registered);
    msg->ReadS32(&entry->guidance);
    msg->ReadS8(&repeat);
    entry->repeat = repeat == 1;
    msg->ReadU16(&entry->latency);
    sprintf(ipText, "%d.%d.%d.%d", entry->ip >> 24, (entry->ip >> 16) & 0xFF, (entry->ip >> 8) & 0xFF,
            entry->ip & 0xFF);
    mList.received++;
    if (mList.received == mList.count) {
        mListCb.fn(mListCb.ctx, &mList);
        memset(&mListCb, 0, 0x1F68);
    }
}

void CSocketMS::OnJoinReply(NetMessage* msg) {
    s8 result;
    MsJoinReply reply;
    char ipText[16];
    msg->ReadS8(&result);
    reply.result = result;
    msg->ReadU32(&reply.ip);
    msg->ReadU32(&reply.unk8);
    sprintf(ipText, "%d.%d.%d.%d", reply.ip >> 24, (reply.ip >> 16) & 0xFF, (reply.ip >> 8) & 0xFF,
            reply.ip & 0xFF);
    if (mJoinCb.fn) {
        mJoinCb.fn(mJoinCb.ctx, &reply);
    }
    memset(&mJoinCb, 0, sizeof(mJoinCb));
}
