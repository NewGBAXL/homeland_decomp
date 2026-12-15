// The network library's listen module (server): accepts sessions into a
// pool of mpsCommunicationModules.
// NONMATCHING: draft.
#define MPSCOMM_STATES_DECL_ONLY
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
u8 mpsResolve(const char* host, void* out);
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
static const u32 npos = (u32)-1;
static inline u32 max_size() { return (u32)-2; }

#pragma readonly_strings on

extern "C" {
s16 tcp_accept(s16 socket, void* callback, int);
s16 tcp_bind(s16 socket, void* address, u16 port);
s16 tcp_listen(s16 socket, int, int, int, int, int);
}
u8 mpsRemoveListenCallback(s16 socket);
u8 mpsSetListenCallback(s16 socket, void* cb, void* ctx);
void* mpsGetListenDispatcher();

// ---- mpsListenModule -------------------------------------------------------

static inline void StopListening(mpsListenModule* l) {
    if (l->mSocket != -1) {
        if (l->mIdle) {
            tcp_close(l->mSocket);
        } else {
            tcp_cancel(l->mSocket, 4);
            tcp_delete(l->mSocket);
        }
        mpsRemoveListenCallback(l->mSocket);
        l->mSocket = -1;
    }
    l->mListening = 0;
}

// (The stack of free sessions: its members are written out as specializations,
// last first, since deferred inlining emits them in reverse.)
template <>
mpsCommunicationModule* mtStack<mpsCommunicationModule*>::Pop() {
    if (mTop == -1) {
        return 0;
    }
    return mData[mTop--];
}

template <>
u8 mtStack<mpsCommunicationModule*>::Push(mpsCommunicationModule* value) {
    if (mTop >= mCapacity - 1) {
        return 0;
    }
    mData[++mTop] = value;
    return 1;
}

template <>
u8 mtStack<mpsCommunicationModule*>::Create(int capacity) {
    if (capacity <= 0) {
        return 0;
    }
    mCapacity = capacity;
    mData = (mpsCommunicationModule**)mtHeapAlloc(mCapacity * 4);
    if (!mData) {
        mCapacity = 0;
        return 0;
    }
    mTop = -1;
    return 1;
}

template <>
void mtStack<mpsCommunicationModule*>::Reserve(int capacity) {
    if (capacity > 0) {
        mtHeapReserve(capacity * 4);
    }
}

template <>
mtStack<mpsCommunicationModule*>::~mtStack() {
    if (mData) {
        mtHeapFree(mData);
        mData = 0;
    }
}

template <>
mtStack<mpsCommunicationModule*>::mtStack() {
    mCapacity = 0;
    mData = 0;
    mTop = -1;
}

mpsListenModule::mpsListenModule() : mCount(0) {
    mSocket = -1;
    mDispatcher = 0;
    mIdle = 1;
    mAccepted = -4;
    mPeerPort = 0;
    mListening = 0;
    mError = 0;
}

mpsListenModule::~mpsListenModule() {
    StopListening(this);
    while (mPool.mTop != -1) {
        mpsCommunicationModule* s = mPool.Pop();
        delete s;
    }
}

#pragma push
#pragma opt_common_subs off
void mpsListenModule::Reserve(u16 count, u32 sendSize, u32 recvSize, u16 maxMessage) {
    mtStack<mpsCommunicationModule*>::Reserve(count);
    for (int i = 0; i < count; i++) {
        mtHeapReserve(sizeof(mpsCommunicationModule));
        mpsCommunicationModule::Reserve(sendSize, recvSize, maxMessage);
    }
}
#pragma pop

#pragma push
#pragma opt_common_subs off
u8 mpsListenModule::Create(u16 count, u32 sendSize, u32 recvSize, u16 maxMessage) {
    mPool.Create(count); // (the original ignores the result)
    for (int i = 0; i < count; i++) {
        mpsCommunicationModule* s = new mpsCommunicationModule;
        if (!s) {
            return 0;
        }
        if (!s->Create(sendSize, recvSize, maxMessage)) {
            return 0;
        }
        mPool.Push(s);
    }
    mCount = count;
    mSocket = -1;
    mDispatcher = mpsGetListenDispatcher();
    mIdle = 1;
    mAccepted = -4;
    mPeerPort = 0;
    mListening = 0;
    mError = 0;
    return 1;
}
#pragma pop

u8 mpsListenModule::Listen(const char* host, u16 port, u8 noDelay, u8 keepAlive) {
    if (mSocket != -1) {
        return 0;
    }
    struct {
        u32 mLength;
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
    mError = tcp_bind(mSocket, &address, port);
    if (mError != 0) {
        StopListening(this);
        return 0;
    }
    mError = tcp_listen(mSocket, 0, 0, 3, 0, 0);
    if (mError != 0) {
        StopListening(this);
        return 0;
    }
    mpsSetListenCallback(mSocket, (void*)AcceptCallback, this);
    mIdle = 1;
    mAccepted = -4;
    mPeerPort = 0;
    mListening = 1;
    return 1;
}

void mpsListenModule::Stop() {
    StopListening(this);
}

void mpsListenModule::Release(mpsCommunicationModule* session) {
    session->Close();
    mPool.Push(session);
}

void mpsListenModule::AcceptCallback(s16 socket, int unused, mpsPeerAddress* peer, s16 port, void* ctx) {
    mpsListenModule* l = (mpsListenModule*)ctx;
    if (l) {
        l->mAccepted = socket;
        l->mPeer = *peer;
        l->mPeerPort = port;
        l->mIdle = 1;
    }
}

mpsCommunicationModule* mpsListenModule::Poll() {
    mpsCommunicationModule* session = 0;
    if (mAccepted >= 0) {
        if (mPool.mTop != -1) {
            session = mPool.Pop();
            session->Attach(mAccepted);
        } else {
            tcp_close(mAccepted);
        }
        mAccepted = -4;
    }
    mIdle = 0;
    mError = tcp_accept(mSocket, mDispatcher, 0);
    if (mError != -1) {
        StopListening(this);
        return 0; // (a session taken this round is dropped, as in the original)
    }
    return session;
}

