#ifndef GAME_MPSSERVERSYSTEM_H
#define GAME_MPSSERVERSYSTEM_H

// The server's network system (server.rel, the network library): see
// src/server/mpsPlayerServerSystem.cpp. Class names are from their RTTI;
// members are placeholders (mpsServerSystem in other units' names is
// mpsPlayerServerSystem).

#include "types.h"
#define MTSTACK_DTOR_INLINE inline
// (declared before mtStack: MWCC emits class template members at the end of
// the TU in reverse order of the templates' first declarations)
template <class T> class mtQueue;
#include "game/mtStream.h"
#include "game/NetMessage.h"
#include "types.h"
#include "game/mtStream.h"
#include "game/NetMessage.h"

extern "C" {
void* memcpy(void* dst, const void* src, u32 n);
void* memset(void* dst, int c, u32 n);
s64 OSGetTime();
int rand();
void srand(u32 seed);
void fn_80017E38(void* p); // operator delete (main.dol)
// The library heap (the end of this file).
void fn_4_EE214();
u32 fn_4_EE23C(void* mem, u32 size);
u32 fn_4_EE270();
}
#define mtHeapRelease fn_4_EE214
#define mtHeapInit fn_4_EE23C
#define mtHeapGetSize fn_4_EE270

// ---- declarations from the library's other units -----------------------------

// (mtStreamOutputBuffer.cpp's mtIntervalTimer.inc)
class mtIntervalTimer : public mtObject_static {
public:
    mtIntervalTimer();
    virtual ~mtIntervalTimer();
    void Clear(u16 i);
    void Restart(u16 i);
    u8 Expired(u16 i);
    u8 Set(u16 i, u32 ms, u8 repeat);
    u8 Create(u16 count);
    static void Reserve(u16 count);

    /* 0x04 */ u16 mCount;
    /* 0x08 */ s64 mNow;
    /* 0x10 */ s64* mIntervals;
    /* 0x14 */ s64* mDeadlines;
    /* 0x18 */ u8* mRepeat;
};

// (mtStreamOutputBuffer.cpp's mpsNetwork.inc)
struct mpsNetDefaults {
    /* 0x00 */ u8 mOnline;
    /* 0x01 */ u8 mLocal;
    /* 0x02 */ u16 m2;
    /* 0x04 */ u16 mSocketMax;
    /* 0x08 */ u32 m8;
    /* 0x0C */ u32 mC;
    /* 0x10 */ u32 m10;
    /* 0x14 */ u16 m14;
    /* 0x18 */ int mTableMode;
    /* 0x1C */ u16 mTable2Size;
};
struct mpsNetSettings {
    /* 0x00 */ u32 mMode;
    /* 0x04 */ u32 m4;
    /* 0x08 */ u32 m8;
    /* 0x0C */ u16 mC;
    /* 0x10 */ u32 m10;
    /* 0x14 */ u8 m14;
    /* 0x15 */ u8 m15;
    /* 0x18 */ u32 m18;
    /* 0x1C */ u16 m1C;
    /* 0x20 */ u32 m20;
    /* 0x24 */ u32 m24;
    /* 0x28 */ u8 m28;
    /* 0x29 */ u8 m29;
    /* 0x2A */ u8 m2A;
    /* 0x2C */ u32 m2C;
    /* 0x30 */ u32 m30;
    /* 0x34 */ u32 m34;
    /* 0x38 */ u32 m38;
    /* 0x3C */ u32 m3C;
    /* 0x40 */ u32 m40;
    /* 0x44 */ u32 m44;
};
// What the game passes to start the network (mpsNetSettings without the mode).
struct mpsNetStartParams {
    /* 0x00 */ u32 m0;
    /* 0x04 */ u32 m4;
    /* 0x08 */ u16 m8;
    /* 0x0C */ u32 mC;
    /* 0x10 */ u8 m10;
    /* 0x11 */ u8 m11;
    /* 0x14 */ u32 m14;
    /* 0x18 */ u32 m18;
    /* 0x1C */ u32 m1C;
    /* 0x20 */ u8 m20;
    /* 0x21 */ u8 m21;
    /* 0x22 */ u8 m22;
    /* 0x24 */ u16 m24;
    /* 0x28 */ u32 m28;
    /* 0x2C */ u32 m2C;
    /* 0x30 */ u32 m30;
    /* 0x34 */ u32 m34;
    /* 0x38 */ u32 m38;
    /* 0x3C */ u32 m3C;
    /* 0x40 */ u32 m40;
};
int mpsNetPoll();
u8 mpsNetTerm();
u8 mpsNetInit();
void mpsNetGetDefaults(mpsNetDefaults* out);
u8 mpsNetConfigure(mpsNetDefaults* d);
u8 mpsNetStop();
int mpsIsLinkUp();
int mpsNetStart(mpsNetSettings* s);
int mpsNetStartBlocking(mpsNetSettings* s);
void mpsGetAddressString(char* out);
void mpsGetAddress(u32* out);
u8 mpsWriteKind(NetMessage* msg, u16 kind);
u8 mpsWriteData(NetMessage* msg, const void* data, u16 size);

// ---- the game's side ---------------------------------------------------------

// The game's message sink (server GameObject.cpp derives from it).
class mpsGameObject {
public:
    virtual ~mpsGameObject() {}
    virtual void OnReceive(mpsMessage* msg) = 0;
    virtual void Unk10() {}
    virtual void Unk14() = 0;
    virtual void OnSystemMessage(mpsMessage* msg) = 0;
    virtual u8 OnClientReady(u16 id) { return 1; }
    virtual void OnClientLeave(u16 id) {}
    virtual int OnClientData(u16 id, u8* data, u16 size, u32 kind, void* msg);
    virtual void OnLinkUp() {}
    virtual void OnLinkDown() {}
    virtual void OnLinkLost() {}
    virtual int OnLinkData(u8* data, u16 size, u32 kind, void* msg);
};

// ---- the message factories and containers --------------------------------------

// A message of the players' connections: the sender's (or recipient's) id
// comes first.
class mpsGameMessage : public mpsMessage {
public:
    mpsGameMessage();
    virtual ~mpsGameMessage();
    virtual u8 Clear();
    virtual u32 HeaderSize();
    virtual void WriteHeader(mtStreamOutputBuffer* out);

    /* 0x54 */ u16 mFrom;
};

class mpsMessageFactory {
public:
    // (a user ctor: with an implicit one MWCC emits the factories' ctors late)
    mpsMessageFactory() {}
    virtual ~mpsMessageFactory() {}
    virtual mpsMessage* Create(int flags) = 0;
    virtual void Release(mpsMessage* msg) = 0;
};

// A ring of ids (one slot stays empty).
template <class T>
class mtQueue : public mtObject_static {
public:
    mtQueue();
    virtual ~mtQueue();
    static void Reserve(u32 capacity);
    u8 Create(u32 capacity);
    u8 Push(T value);
    T Pop();

    /* 0x04 */ u32 mCapacity;
    /* 0x08 */ T* mData;
    /* 0x0C */ u32 mHead;
    /* 0x10 */ u32 mTail;
};

template <class T>
mtQueue<T>::mtQueue() {
    mCapacity = 0;
    mData = 0;
    mHead = 0;
    mTail = 0;
}

template <class T>
mtQueue<T>::~mtQueue() {
    if (mData) {
        mtHeapFree(mData);
        mData = 0;
    }
}

template <class T>
void mtQueue<T>::Reserve(u32 capacity) {
    if (!capacity || capacity == (u32)-1) {
        return;
    }
    mtHeapReserve((capacity + 1) * sizeof(T));
}

template <class T>
u8 mtQueue<T>::Create(u32 capacity) {
    if (capacity == (u32)-1) {
        return 0;
    }
    mCapacity = capacity + 1;
    mData = (T*)mtHeapAlloc(mCapacity * sizeof(T));
    if (!mData) {
        mCapacity = 0;
        return 0;
    }
    mHead = 0;
    mTail = 0;
    return 1;
}

template <class T>
u8 mtQueue<T>::Push(T value) {
    mTail++;
    if (mTail == mCapacity) {
        mTail = 0;
    }
    if (mTail == mHead) {
        if (mTail) {
            mTail--;
        } else {
            mTail = mCapacity - 1;
        }
        return 0;
    }
    mData[mTail] = value;
    return 1;
}

template <class T>
T mtQueue<T>::Pop() {
    if (mHead == mTail) {
        return 0;
    }
    mHead++;
    if (mHead == mCapacity) {
        mHead = 0;
    }
    return mData[mHead];
}

// A pool of messages of one type, made up front.
template <class T>
class mpsUniMessageFactory : public mpsMessageFactory, public mtObject_static {
public:
    mpsUniMessageFactory();
    virtual ~mpsUniMessageFactory();
    virtual mpsMessage* Create(int flags);
    virtual void Release(mpsMessage* msg);
    static void Reserve(u16 count, u32 capacity);
    u8 Make(u16 count, u32 capacity);

    /* 0x08 */ mtStack<mpsMessage*> mPool;
};

template <class T>
mpsUniMessageFactory<T>::mpsUniMessageFactory() {}

template <class T>
void mpsUniMessageFactory<T>::Reserve(u16 count, u32 capacity) {
    for (int i = 0; i < count; i++) {
        T::Reserve(capacity);
        mtHeapReserve(sizeof(T));
    }
    mtStack<mpsMessage*>::Reserve(count);
}

template <class T>
u8 mpsUniMessageFactory<T>::Make(u16 count, u32 capacity) {
    if (!mPool.Create(count)) {
        return 0;
    }
    for (int i = 0; i < count; i++) {
        T* msg = new T;
        if (!msg) {
            return 0;
        }
        if (!msg->Create(capacity)) {
            return 0;
        }
        mPool.Push(msg);
    }
    return 1;
}

template <class T>
mpsUniMessageFactory<T>::~mpsUniMessageFactory() {
    while (mPool.mTop != -1) {
        delete mPool.Pop();
    }
}

template <class T>
mpsMessage* mpsUniMessageFactory<T>::Create(int flags) {
    mpsMessage* msg = 0;
    if (mPool.mTop != -1) {
        msg = mPool.Pop();
    }
    return msg;
}

template <class T>
void mpsUniMessageFactory<T>::Release(mpsMessage* msg) {
    if (msg) {
        msg->Clear();
        if (mPool.mTop < mPool.mCapacity - 1) {
            mPool.mData[++mPool.mTop] = msg;
        }
    }
}

// ---- the server's settings ---------------------------------------------------

struct mpsServerConfig {
    /* 0x00 */ u32 mNetMode; // 0: offline, 1: online with mLocal set, 3: online without (see fn_4_E9C6C)
    /* 0x04 */ u32 mNet4;
    /* 0x08 */ u16 mNet8;
    /* 0x0C */ mpsGameObject* mGame;
    /* 0x10 */ u16 mTickRate; // (per second; 0: no tick)
    /* 0x12 */ u16 mMaxClients;
    /* 0x14 */ u32 mSendSize;
    /* 0x18 */ u32 mRecvSize;
    /* 0x1C */ u16 mMaxMessage;
    /* 0x1E */ u16 mMessageCount;
    /* 0x20 */ u32 mTimeout; // (seconds)
    /* 0x24 */ u8 mCipher;
    /* 0x28 */ u8* mKey;
    /* 0x2C */ u16 mKeyLength;
    /* 0x2E */ u16 mSendKeyLength;
    /* 0x30 */ u32 mRekey; // (seconds)
    /* 0x34 */ u16 mRecvKeyLength;
    /* 0x38 */ u16* mPlainIds;
    /* 0x3C */ u16 mPlainCount;
    /* 0x40 */ u32 mLinkSendSize;
    /* 0x44 */ u32 mLinkRecvSize;
    /* 0x48 */ u16 mLinkMaxMessage;
    /* 0x4A */ u16 mLinkMessageCount;
    /* 0x4C */ u32 mKeepAlive; // (seconds)
    /* 0x50 */ u8 mLinkCipher;
    /* 0x54 */ u8* mLinkKey;
    /* 0x58 */ u16 mLinkKeyLength;
    /* 0x5A */ u16 mLinkSendKeyLength;
    /* 0x5C */ u16 mLinkRecvKeyLength;
    /* 0x60 */ u16* mLinkPlainIds;
    /* 0x64 */ u16 mLinkPlainCount;

    // (a user copy: an implicit one would defer the functions that copy the
    // config to the end of the TU, out of the original order)
    mpsServerConfig& operator=(const mpsServerConfig& o) {
        mNetMode = o.mNetMode;
        mNet4 = o.mNet4;
        mNet8 = o.mNet8;
        mGame = o.mGame;
        mTickRate = o.mTickRate;
        mMaxClients = o.mMaxClients;
        mSendSize = o.mSendSize;
        mRecvSize = o.mRecvSize;
        mMaxMessage = o.mMaxMessage;
        mMessageCount = o.mMessageCount;
        mTimeout = o.mTimeout;
        mCipher = o.mCipher;
        mKey = o.mKey;
        mKeyLength = o.mKeyLength;
        mSendKeyLength = o.mSendKeyLength;
        mRekey = o.mRekey;
        mRecvKeyLength = o.mRecvKeyLength;
        mPlainIds = o.mPlainIds;
        mPlainCount = o.mPlainCount;
        mLinkSendSize = o.mLinkSendSize;
        mLinkRecvSize = o.mLinkRecvSize;
        mLinkMaxMessage = o.mLinkMaxMessage;
        mLinkMessageCount = o.mLinkMessageCount;
        mKeepAlive = o.mKeepAlive;
        mLinkCipher = o.mLinkCipher;
        mLinkKey = o.mLinkKey;
        mLinkKeyLength = o.mLinkKeyLength;
        mLinkSendKeyLength = o.mLinkSendKeyLength;
        mLinkRecvKeyLength = o.mLinkRecvKeyLength;
        mLinkPlainIds = o.mLinkPlainIds;
        mLinkPlainCount = o.mLinkPlainCount;
        return *this;
    }
};

// ---- the per-player ciphers ----------------------------------------------------

class mpsPSCipherManager : public mpsMultiCipherManager_Table {
public:
    mpsPSCipherManager();
    virtual ~mpsPSCipherManager();

    void Rekey();
    u8 Setup(u16 maxId, u8* key, u16 keyLength, u16 sendLength, u16 recvLength, u16 blockLength, u16* plainIds, u16 plainCount);
    static void Reserve(u16 maxId, u16 keyLength, u16 sendLength, u16 recvLength, u16 blockLength, u16* plainIds, u16 plainCount);

    bool IsEncrypted(u16 id) {
        if (!mPlain || id < mPlainMin || mPlainMax < id) {
            return 1;
        }
        return mPlain[id - mPlainMin] == 0;
    }
    u8 Encrypt(u32 id, const u8* in, u32 size, u8* out, u32* outSize) {
        mpsCipherManager* m = Get(id);
        if (m) {
            m->mSendSeq = m4;
            u8 ok = m->Encrypt(in, size, out, outSize);
            m4 = m->mSendSeq;
            m8 = m->mRekeyPending;
            return ok;
        }
        return 0;
    }
    u8 Decrypt(u32 id, const u8* in, u32 size, u8* out, u32* outSize) {
        mpsCipherManager* m = Get(id);
        if (!m) {
            return 0;
        }
        return m->Decrypt(in, size, out, outSize);
    }
    u8 CheckEcho(u32 id, const u8* in, u32 size) {
        mpsCipherManager* m = Get(id);
        if (!m) {
            return 0;
        }
        return m->CheckEcho(in, size);
    }
    u8 SetRecvKey(u32 id, const u8* key, u16 size) {
        mpsCipherManager* m = Get(id);
        if (!m) {
            return 0;
        }
        return m->SetRecvKey(key, size);
    }
    u8 Accept(u32 id, const u8* in, u32 size, u8* out, u32* outSize) {
        mpsCipherManager* m = Get(id);
        if (m) {
            m->mSendSeq = m4;
            return m->Accept(in, size, out, outSize);
        }
        return 0;
    }

    /* 0x14 */ mpsCipherManager** mManagers;
    /* 0x18 */ mtCipherModule* mKey;
    /* 0x1C */ mtCipherModule* mSendKey;
    /* 0x20 */ mtCipherModule** mRecvKeys;
    /* 0x24 */ u8* mKeyData;
    /* 0x28 */ u16 mKeyLength;
    /* 0x2C */ u8* mPlain;
    /* 0x30 */ u16 mPlainMin;
    /* 0x32 */ u16 mPlainMax;
    /* 0x34 */ u16* mIds;
};

// ---- the system ----------------------------------------------------------------

// A connection's next message (mpsCommunicationModule::Receive as this
// library's units inline it).
static inline NetMessage* Take(mpsReceiveBuffer* in) {
    in->mClosed = 0;
    return in->mHead == in->mTail ? 0 : in->Receive();
}
static inline NetMessage* Recv(mpsCommunicationModule* c) {
    NetMessage* msg = Take(&c->mIn);
    if (c->mIn.mClosed) {
        c->Close();
    }
    return msg;
}

class mpsPlayerServerSystem;
extern "C" void fn_4_EB34C(mpsPlayerServerSystem* sys, u16 id);

class mpsPlayerServerSystem : public mtObject_static {
public:
    typedef void (mpsPlayerServerSystem::*State)();
    typedef void (mpsPlayerServerSystem::*ClientState)(u16 id);

    mpsPlayerServerSystem();
    virtual ~mpsPlayerServerSystem();

    static mpsPlayerServerSystem* Get();

    void GetLocalAddressString(char* out);
    void GetLocalAddress(u32* out);
    void Update();
    void StateClientNone(u16 id);
    void Term();
    u8 Init();
    void StateNone();

    u32 Queued(u16 id, int which);
    u32 Capacity(u16 id, int which);
    void UpdateRekey();
    static void ClientCallback(NetMessage* msg, u32 id, int kind);
    void RunClient(u16 id);
    void ListReady(u16* ids, u16* count);
    void Broadcast(u16* ids, u16 count, mpsMessage* msg);
    void Acked(u16 id);
    void Ack(u16 id, u16 from);
    void Announce(u16 id);
    u8 GetAddress(u16 id, u32* address, u16* port);
    void DisconnectAll();
    void Disconnect(u16 id) { fn_4_EB34C(this, id); }
    void StopListening();
    void Listen(u16 port, u8 noDelay, u8 keepAlive);
    u8 Flush();
    static void LinkCallback(NetMessage* msg, void* ctx, int kind);
    void RunLink();
    u8 Send(mpsMessage* msg);
    void Disconnect();
    u8 Connect(const char* host, u16 port, u8 noDelay, u8 keepAlive);
    int IsLinkUp();
    void NetStop();
    void NetStop2();
    int NetPoll();
    int NetStart(const mpsNetStartParams* p);
    int NetStartBlocking(const mpsNetStartParams* p);
    void StateClientRun(u16 id);
    void StateClientPlain(u16 id);
    void StateClientEcho(u16 id);
    void StateClientHello(u16 id);
    void StateClientAccept(u16 id);
    void StateClientConnected(u16 id);
    void StateLinkRun();
    void StateLinkPlain();
    void StateLinkAnswer();
    void StateLinkHello();
    void StateLinkConnecting();

    // (inline: SendNow is also kept out of line as Send)
    u8 SendNow(mpsMessage* msg) {
        NetMessage* out = mLink.BeginSend();
        mLinkWriter.Attach(out->mBegin, out->mSize);
        msg->WriteTo(&mLinkWriter);
        if (mLinkCipher && LinkEncrypted((u16)msg->mId)) {
            u8* buf = mLinkBuffer;
            *(u16*)buf = 0x30;
            u32 len = mLinkBufferSize - 2;
            if (!mLinkCipher->Encrypt(mLinkWriter.mBuffer, mLinkWriter.mPos, buf + 2, &len)) {
                mLinkWriter.Detach();
                mLink.Send();
                return 0;
            }
            mLinkWriter.mPos = 0;
            mLinkWriter.mtStreamOutputBuffer::Write(mLinkBuffer, len + 2, 0, 2);
        }
        out->mCur = out->mBegin + mLinkWriter.mPos;
        mLinkWriter.Detach();
        return mLink.Send();
    }
    bool LinkEncrypted(u16 id) {
        if (!mLinkPlain || id < mLinkPlainMin || mLinkPlainMax < id) {
            return 1;
        }
        return mLinkPlain[id - mLinkPlainMin] == 0;
    }
    void Release(u16 row, u16 id) {
        u8* p = mPending[row];
        u16 i = 0;
        p[id] = 0;
        for (; i < mMaxClients; i++, p++) {
            if (*p) {
                return;
            }
        }
        mFree.Push(row);
    }

    /* 0x004 */ u8 mNetUp;
    /* 0x008 */ mpsGameObject* mGame;
    /* 0x00C */ u8 mTimers;
    /* 0x010 */ mtIntervalTimer mTimer;
    /* 0x030 */ u16 mTickTimer;
    /* 0x032 */ u16 mKeepAliveTimer;
    /* 0x034 */ u16 mMaxClients;
    /* 0x036 */ u16 mPort;
    /* 0x038 */ mtQueue<u16> mFree;
    /* 0x04C */ u8** mPending; // [client][client]: acks owed
    /* 0x050 */ mpsListenModule mListener;
    /* 0x094 */ mpsCommunicationModule** mClients;
    /* 0x098 */ ClientState* mClientStates;
    /* 0x09C */ mpsMessageFactory* mMessages; // (an mpsUniMessageFactory<mpsGameMessage>)
    /* 0x0A0 */ u8 mA0;
    /* 0x0A4 */ u32 mTimeout; // (ms)
    /* 0x0A8 */ mtNetStreamInputBuffer mReader;
    /* 0x0B8 */ mpsGameMessage* mMessage;
    /* 0x0BC */ u8* mBuffer;
    /* 0x0C0 */ u16 mBufferSize;
    /* 0x0C4 */ mtNetStreamOutputBuffer mWriter;
    /* 0x0D4 */ u32 mD4;
    /* 0x0D8 */ mpsPSCipherManager* mCiphers;
    /* 0x0DC */ u8* mCipherBuffer;
    /* 0x0E0 */ u16 mCipherBufferSize;
    /* 0x0E4 */ u8** mHellos;
    /* 0x0E8 */ u16* mHelloSizes;
    /* 0x0EC */ u16 mRekeyTimer;
    /* 0x0EE */ u8 mRekeyIdle;
    /* 0x0F0 */ u32 mRekeying;
    /* 0x0F4 */ u8* mRekeyWait;
    /* 0x0F8 */ void* mF8;
    /* 0x0FC */ u16 mFC;
    /* 0x100 */ u32 mKeepAlive; // (ms)
    /* 0x108 */ mpsCommunicationModule mLink;
    /* 0x1F0 */ State mState;
    /* 0x1FC */ mpsUniMessageFactory<mpsMessage> mLinkMessages;
    /* 0x214 */ mtNetStreamInputBuffer mLinkReader;
    /* 0x224 */ mpsMessage mLinkMessage;
    /* 0x278 */ mtNetStreamOutputBuffer mLinkWriter;
    /* 0x288 */ u32 m288;
    /* 0x28C */ mtCipherModule* mLinkKey;
    /* 0x290 */ mtCipherModule* mLinkSendKey;
    /* 0x294 */ mtCipherModule* mLinkRecvKey;
    /* 0x298 */ u8* mLinkKeyData;
    /* 0x29C */ u16 mLinkKeyLength;
    /* 0x2A0 */ mpsCipherManager* mLinkCipher;
    /* 0x2A4 */ u8* mLinkPlain;
    /* 0x2A8 */ u16 mLinkPlainMin;
    /* 0x2AA */ u16 mLinkPlainMax;
    /* 0x2AC */ u8* mLinkBuffer;
    /* 0x2B0 */ u16 mLinkBufferSize;
};

static inline u32 Align8(u32 n) {
    if (n & 7) {
        n = ((n >> 3) + 1) << 3;
    }
    return n;
}

// (mtStreamOutputBuffer.cpp's mpsAuth.inc reads it by this name)
#define gServerSystem lbl_4_bss_BD7F4
extern mpsServerConfig gServerConfig;
extern u8 gServerConfigSet;
extern u8 gServerConfigured;
extern mpsPlayerServerSystem* gServerSystem;

extern "C" {
u8 fn_4_EB40C(mpsPlayerServerSystem* sys, mpsMessage* msg);
void fn_4_EB34C(mpsPlayerServerSystem* sys, u16 id);
}

#endif
