// The network library's TCP session (mpsCommunicationModule): a state
// machine over the main.dol TCP stack (mState; Run polls mSubState and the
// transfers).
// NONMATCHING: draft.
#define MPSCOMM_STATES_OUT_OF_CLASS
#include "types.h"
#include "game/mtStream.h"
#include "game/NetMessage.h"

extern "C" {
void* memcpy(void* dst, const void* src, u32 n);
void* memset(void* dst, int c, u32 n);
void* memmove(void* dst, const void* src, u32 n);
u32 strlen(const char* s);
struct mtFILE {
    u8 unk0[0x50];
};
extern mtFILE __files[];
int fprintf(mtFILE* f, const char* format, ...);
void abort();
}
#define stderr (&__files[2])
static const u32 npos = (u32)-1;
static inline u32 max_size() { return (u32)-2; }

#pragma readonly_strings on

extern "C" {
s64 OSGetTime();
void OSYieldThread();
s16 tcp_create();
s16 tcp_connect(s16 socket, void* address, u16 port, int flags);
s16 tcp_send(s16 socket, void* callback, int count, void* buffers);
s16 tcp_receive(s16 socket, void* callback, s16 size, void* buffer);
s16 tcp_cancel(s16 socket, int which);
s16 tcp_close(s16 socket);
s16 tcp_delete(s16 socket);
s16 tcp_set_opt(s16 socket, int option, void* value);   // set an option
s16 tcp_stat(s16 socket, s16* state, int, int, int); // the state
s16 tcp_get_addr(s16 socket, void* local, u16* localPort, void* remote, u16* remotePort);
}
#define OS_TIMER_CLOCK (*(u32*)0x800000F8 / 4)

u8 mpsWriteKind(NetMessage* msg, u16 kind);
void* mpsGetReceiveDispatcher();
void* mpsGetSendDispatcher();

// Counts traffic in the history slot for this second.
inline void mpsCommunicationModule::Count(u32 sent, u32 received) {
    u32 second = OSGetTime() / OS_TIMER_CLOCK;
    int slot = second % mTrafficSize;
    if (slot != mTrafficIndex || second != mTrafficTimes[slot]) {
        u32 gap = second - mTrafficTimes[mTrafficIndex];
        if (gap != 1) {
            if (gap < mTrafficSize) {
                int last = mTrafficSize - 1;
                int next = mTrafficIndex != last ? mTrafficIndex + 1 : 0;
                if (slot < next) {
                    memset(&mTraffic[next], 0, (mTrafficSize - next) * 8);
                    next = 0;
                }
                memset(&mTraffic[next], 0, (slot - next) * 8);
            } else {
                memset(mTraffic, 0, mTrafficSize * 8);
            }
        }
        mTrafficTimes[slot] = second;
        mTraffic[slot].mSent = sent;
        mTraffic[slot].mReceived = received;
        mTrafficIndex = slot;
    } else {
        mTraffic[slot].mSent += sent;
        mTraffic[slot].mReceived += received;
    }
}

static void ReceiveDoneCallback(s16 result, int unused, void* ctx);

static void SendDoneCallback(s16 result, int unused, void* ctx);

u8 mpsRemoveReceiveCallback(s16 socket);
u8 mpsSetReceiveCallback(s16 socket, void* cb, void* ctx);
u8 mpsRemoveSendCallback(s16 socket);
u8 mpsSetSendCallback(s16 socket, void* cb, void* ctx);
u8 mpsResolve(const char* host, void* out);

mpsCommunicationModule::mpsCommunicationModule() : mSocket(-1) {
    mPort = 0;
    mStatus = 0;
    mError = 0;
    mLocalAddress = 0;
    mLocalPort = 0;
    mRemoteAddress = 0;
    mRemotePort = 0;
    mSendIdle = 1;
    mSendResult = 0;
    mSending = 0;
    mB4 = 1;
    mReceiveIdle = 1;
    mReceiveResult = 0;
    mSendCallback = 0;
    mReceiveCallback = 0;
    mCallback = 0;
    mCallbackContext = 0;
    mKeepAlive = 0;
    mLastPing = 0;
    mTrafficSize = 0;
    mTrafficTimes = 0;
    mTraffic = 0;
    mTrafficIndex = 0;
    mState = &mpsCommunicationModule::Idle;
    mSubState = &mpsCommunicationModule::Idle;
    mSendCallback = mpsGetSendDispatcher();
    mReceiveCallback = mpsGetReceiveDispatcher();
}

mpsCommunicationModule::~mpsCommunicationModule() {
    Close();
    if (mTrafficTimes) {
        mtHeapFree(mTrafficTimes);
        mTrafficTimes = 0;
    }
    if (mTraffic) {
        mtHeapFree(mTraffic);
        mTraffic = 0;
    }
}

void mpsCommunicationModule::Reserve(u32 sendSize, u32 recvSize, u16 port) {
    if (!sendSize || !recvSize) {
        return;
    }
    mpsSendBuffer::Reserve(sendSize, port);
    mpsReceiveBuffer::Reserve(recvSize, port);
    mtHeapReserve(300 * 4);
    mtHeapReserve(300 * 8);
}

u8 mpsCommunicationModule::Create(u32 sendSize, u32 recvSize, u16 port) {
    if (!sendSize || !recvSize) {
        return 0;
    }
    if (!mOut.Create(sendSize, port) || !mIn.Create(recvSize, port)) {
        return 0;
    }
    mTrafficSize = 300;
    mTrafficTimes = (u32*)mtHeapAlloc(mTrafficSize * 4);
    mTraffic = (mpsTraffic*)mtHeapAlloc(mTrafficSize * 8);
    if (!mTrafficTimes || !mTraffic) {
        return 0;
    }
    mPort = port;
    Close();
    return 1;
}

u8 mpsCommunicationModule::Connect(const char* host, u16 port, u8 noDelay, u8 keepAlive) {
    Close();
    struct {
        u32 unk0;
        u32 mAddress;
        u8 unk8[0xC]; // the rest of a 16-byte (IPv6) address
    } address;
    if (!mpsResolve(host, &address)) {
        return 0;
    }
    mError = tcp_create();
    if (mError < 0) {
        return 0;
    }
    mSocket = mError;
    if (noDelay) {
        int on = 1;
        mError = tcp_set_opt(mSocket, 0x2008, &on);
        if (mError != 0) {
            return 0;
        }
    }
    if (keepAlive) {
        int on = 1;
        mError = tcp_set_opt(mSocket, 0x2001, &on);
        if (mError != 0) {
            return 0;
        }
    }
    mRemoteAddress = address.mAddress;
    mRemotePort = port;
    mError = tcp_connect(mSocket, &address, port, 0);
    if (mError != 0) {
        return 0;
    }
    mLastPing = OSGetTime();
    mState = &mpsCommunicationModule::Connecting;
    mpsSetSendCallback(mSocket, (void*)SendDoneCallback, this);
    mpsSetReceiveCallback(mSocket, (void*)ReceiveDoneCallback, this);
    mStatus = 1;
    return 1;
}

// Takes over an accepted connection. (Both modules compile it, and the
// keepalive setter, for their state constants; the link strips the unused one.)
void mpsCommunicationModule::Attach(s16 socket) {
    if (socket != -1) {
        Close();
        mSocket = socket;
        mLastPing = OSGetTime();
        mState = &mpsCommunicationModule::Connecting;
        mpsSetSendCallback(mSocket, (void*)SendDoneCallback, this);
        mpsSetReceiveCallback(mSocket, (void*)ReceiveDoneCallback, this);
        mStatus = 1;
    }
}

void mpsCommunicationModule::Close() {
    if (mSocket != -1) {
        s16 state;
        if (tcp_stat(mSocket, &state, 0, 0, 0) == 0) {
            if (state != -1) {
                tcp_cancel(mSocket, 1);
                tcp_cancel(mSocket, 2);
                tcp_close(mSocket);
            } else {
                tcp_delete(mSocket);
            }
        }
        mpsRemoveSendCallback(mSocket);
        mpsRemoveReceiveCallback(mSocket);
        mSocket = -1;
    }
    mStatus = 0;
    mError = 0;
    mLocalAddress = 0;
    mLocalPort = 0;
    mRemoteAddress = 0;
    mRemotePort = 0;
    mSendIdle = 1;
    mSendResult = 0;
    mSending = 0;
    mReceiveIdle = 1;
    mReceiveResult = 0;
    mKeepAlive = 0;
    mLastPing = 0;
    mOut.Reset(0);
    mIn.Reset();
    for (u16 i = 0; i < mTrafficSize; i++) {
        mTrafficTimes[i] = 0;
        memset(&mTraffic[i], 0, 8);
    }
    mTrafficIndex = 0;
    mState = &mpsCommunicationModule::Idle;
    mSubState = &mpsCommunicationModule::Idle;
}

// Waits for the connection.
void mpsCommunicationModule::Connecting() {
    OSYieldThread();
    s16 state;
    mError = tcp_stat(mSocket, &state, 0, 0, 0);
    if (mError != 0) {
        Stop();
        return;
    }
    switch (state) {
    case 4: {
        struct {
            u32 unk0;
            u32 mAddress;
            u8 unk8[0xC];
        } local, remote;
        u16 localPort;
        u16 remotePort;
        tcp_get_addr(mSocket, &local, &localPort, &remote, &remotePort);
        mLocalAddress = local.mAddress;
        mLocalPort = localPort;
        mRemoteAddress = remote.mAddress;
        mRemotePort = remotePort;
        mState = &mpsCommunicationModule::Run;
        mStatus = 2;
        break;
    }
    case 2:
    case 3:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
        break;
    case 0:
    case 1:
    case 5:
    default:
        mError = -0xB;
        Stop();
        break;
    }
}

void mpsCommunicationModule::SetCallback(int kind, void* cb, void* ctx) {
    if (kind == 0) {
        mOut.SetCallback(cb, ctx);
        return;
    }
    mCallback = (void (*)(int, void*, int))cb;
    mCallbackContext = ctx;
}

void mpsCommunicationModule::Run() {
    (this->*mSubState)();
    if (PollReceive()) {
        PollSend();
    }
}

static void SendDoneCallback(s16 result, int unused, void* ctx) {
    mpsCommunicationModule* m = (mpsCommunicationModule*)ctx;
    if (m) {
        m->mSendResult = result;
        m->mSendIdle = 1;
    }
}

// Starts sending what is buffered.
// The bytes waiting to be sent, up to the wrap.
static inline u32 SendPending(const mpsSendBuffer& b) {
    if (b.mSent <= b.mEnd) {
        return b.mEnd - b.mSent;
    }
    return b.mSize - b.mSent;
}

void mpsCommunicationModule::PollSend() {
    if (!mSendIdle) {
        return;
    }
    u32 sent = mSending;
    if (sent) {
        if (mSendResult == 0) {
            Count(sent, 0);
            mOut.mSent += mSending;
            if (mOut.mSize <= mOut.mSent) {
                mOut.mSent -= mOut.mSize;
            }
        } else {
            Stop();
            return;
        }
    }
    u32 n = SendPending(mOut);
    if (n > 0x2000) {
        n = 0x2000;
    }
    if (n) {
        mSending = n;
        mSendIdle = 0;
        struct {
            s16 size;
            u8* data;
        } buffer;
        buffer.size = n;
        buffer.data = mOut.mData + mOut.mSent;
        mError = tcp_send(mSocket, mSendCallback, 1, &buffer);
        if (mError != -1) {
            Stop();
        }
    } else {
        mSending = 0;
    }
}

static void ReceiveDoneCallback(s16 result, int unused, void* ctx) {
    mpsCommunicationModule* m = (mpsCommunicationModule*)ctx;
    if (m) {
        m->mReceiveResult = result;
        m->mReceiveIdle = 1;
    }
}

// Takes in what arrived and starts the next receive.
// The room to receive into without wrapping.
static inline u32 ReceiveRoom(const mpsReceiveBuffer& b) {
    if (b.mHead <= b.mTail) {
        if (b.mHead) {
            return b.mSize - b.mTail;
        }
        return b.mSize - b.mTail - 1;
    }
    return b.mHead - b.mTail - 1;
}

u8 mpsCommunicationModule::PollReceive() {
    if (!mReceiveIdle) {
        return 1;
    }
    s16 result = mReceiveResult;
    if (result >= 0) {
        mError = 0;
        Count(0, mReceiveResult);
        if (mReceiveResult) {
            mIn.mTail += mReceiveResult;
            if (mIn.mSize <= mIn.mTail) {
                mIn.mTail -= mIn.mSize;
            }
            mReceiveResult = 0;
        }
    } else {
        mError = result;
        Stop();
        return 0;
    }
    u32 room = ReceiveRoom(mIn);
    if (room > 0x2000) {
        room = 0x2000;
    }
    if (room) {
        mReceiveIdle = 0;
        mError = tcp_receive(mSocket, mReceiveCallback, room, mIn.mData + mIn.mTail);
        if (mError == -1) {
            mError = 0;
            return 1;
        }
        Stop();
        return 0;
    }
    if (mCallback) {
        mCallback(0, mCallbackContext, 1);
    }
    return 1;
}

void mpsCommunicationModule::SetKeepAlive(u32 seconds) {
    mKeepAlive = seconds;
    if (seconds) {
        mSubState = &mpsCommunicationModule::Ping;
        return;
    }
    mSubState = &mpsCommunicationModule::Idle;
}

// Sends a keepalive every mKeepAlive seconds.
void mpsCommunicationModule::Ping() {
    s64 now = OSGetTime();
    if (now / OS_TIMER_CLOCK - mLastPing / OS_TIMER_CLOCK >= (s64)mKeepAlive) {
        mpsWriteKind(mOut.Begin(2), 2);
        mOut.Send();
        mLastPing = now;
    }
}

