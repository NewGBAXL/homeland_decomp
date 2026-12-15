#ifndef GAME_MTSTREAM_H
#define GAME_MTSTREAM_H

// The network library's core classes (mtStreamOutputBuffer.cpp; the class
// names are from their RTTI, member names are placeholders). Client and
// server share them; the library is built without the game prefix.

#include "types.h"

inline void* operator new(u32, void* p) { return p; }

// A fixed block handed out in order; the sizes the library will need are
// counted first (Reserve) so the block can be sized before Init.
class mtStaticMemoryManager {
public:
    mtStaticMemoryManager();
    virtual ~mtStaticMemoryManager();

    void Free(void* p);
    void* Alloc(u32 size);
    void Release();
    u8* Init(void* mem, u32 size);
    u32 GetSize();
    u8 Unreserve(u32 size);
    void Reserve(u32 size);

    /* 0x04 */ u8 mInitialized;
    /* 0x08 */ u8* mBase;
    /* 0x0C */ u32 mSize;
    /* 0x10 */ u32 mFree;
    /* 0x14 */ u8* mCur;
};

class mtDynamicMemoryManager {
public:
    mtDynamicMemoryManager();
    virtual ~mtDynamicMemoryManager();

    /* 0x04 */ u8 m4;
};

// The library heap (client mpsClientCipherManager.cpp; the server's unit
// before this one).
#ifdef MODULE_SERVER
#define mtHeapFree fn_4_EE1BC
#define mtHeapAlloc fn_4_EE1E8
#define mtHeapReserve fn_4_EE2C4
#define mtHeapUnreserve fn_4_EE298
#else
#define mtHeapFree fn_3_A1BD8
#define mtHeapAlloc fn_3_A1C04
#define mtHeapReserve fn_3_A1CE0
#define mtHeapUnreserve fn_3_A1CB4
#endif
extern "C" {
void mtHeapFree(void* p);
void* mtHeapAlloc(u32 size);
void mtHeapReserve(u32 size);
void mtHeapUnreserve(u32 size);
}

// The base of the library's objects: they live in the library heap.
class mtObject_static {
public:
    static void* operator new(u32 size) { return mtHeapAlloc(size); }
    static void operator delete(void* p) { mtHeapFree(p); }
    virtual ~mtObject_static() {}
};

// The library's strings: the old MSL basic_string<char> (a shared,
// reference-counted rep), written out by hand for its out-of-line instances.
extern "C" void* fn_80017D84(u32 size); // operator new (main.dol)

class mtString {
public:
    struct Rep {
        Rep(u32 n);
        ~Rep() { operator delete(mData); }
        void Sharable() { mRefs = mRefs != 0 ? mRefs : 1; }

        /* 0x0 */ u32 mLength;
        /* 0x4 */ u32 mCapacity;
        /* 0x8 */ u32 mRefs;  // (0: not shared)
        /* 0xC */ char* mData;
    };
    struct Alloc {
        Alloc() {}
    };
    struct Tag {
        Tag() {}
    };

    mtString(const char* s, u32 n, const Alloc& a = Alloc());
    ~mtString();
    mtString& replace(u32 pos, u32 n1, u32 n2, char c);
    mtString& assign(const mtString& str, u32 pos, u32 n);
    mtString& erase(u32 pos, u32 n);
    void init(const char* begin, const char* end, const Alloc& a, Tag t);
    void resize(u32 n, bool keep);
    void Release() {
        Rep* r = mRep;
        if (r->mRefs == 0) {
            r->Sharable();
        }
        mRep = --r->mRefs == 0 ? r : 0;
        if (mRep) {
            mRep->~Rep();
            operator delete(mRep);
        }
    }

    /* 0x0 */ Rep* mRep;
};

// Reads values from a buffer; a read past the end sets the error to the
// value's type code instead.
class mtStreamInputBuffer : public mtObject_static {
public:
    mtStreamInputBuffer();
    virtual ~mtStreamInputBuffer();
    virtual mtStreamInputBuffer& Read(unsigned char& out);
    virtual mtStreamInputBuffer& Read(unsigned short& out);
    virtual mtStreamInputBuffer& Read(unsigned int& out);
    virtual mtStreamInputBuffer& Read(signed char& out);
    virtual mtStreamInputBuffer& Read(short& out);
    virtual mtStreamInputBuffer& Read(int& out);
    virtual mtStreamInputBuffer& Read(float& out);
    virtual mtStreamInputBuffer& Read(double& out);
    virtual mtStreamInputBuffer& Read(mtString& out);

    void SetError(int error);
    u32 Seek(int offset, int whence);
    u8* Detach();
    void Attach(u8* buffer, u32 size);

    static int sError;

    /* 0x04 */ u8* mBuffer;
    /* 0x08 */ u32 mSize;
    /* 0x0C */ u32 mPos;
};

// The same for a message (word-wise, unaligned-safe).
class mtNetStreamInputBuffer : public mtStreamInputBuffer {
public:
#if defined(MODULE_SERVER) || defined(MTNET_INLINE_DTORS)
    // Inline in the server (its weak copy is in mpsGameObject.cpp) and
    // in the units that define MTNET_INLINE_DTORS.
    virtual ~mtNetStreamInputBuffer() {}
#else
    virtual ~mtNetStreamInputBuffer();
#endif
    virtual mtStreamInputBuffer& Read(unsigned char& out);
    virtual mtStreamInputBuffer& Read(unsigned short& out);
    virtual mtStreamInputBuffer& Read(unsigned int& out);
    virtual mtStreamInputBuffer& Read(signed char& out);
    virtual mtStreamInputBuffer& Read(short& out);
    virtual mtStreamInputBuffer& Read(int& out);
    virtual mtStreamInputBuffer& Read(float& out);
    virtual mtStreamInputBuffer& Read(double& out);
    virtual mtStreamInputBuffer& Read(mtString& out);
};

// Writes values into a buffer.
class mtNetStreamInputBuffer;
int mtReadData(mtNetStreamInputBuffer* in, void* data, int size, int offset, int whence);

class mtStreamOutputBuffer : public mtObject_static {
public:
    mtStreamOutputBuffer();
    virtual ~mtStreamOutputBuffer();
    virtual mtStreamOutputBuffer& Write(unsigned char v);
    virtual mtStreamOutputBuffer& Write(unsigned short v);
    virtual mtStreamOutputBuffer& Write(unsigned int v);
    virtual mtStreamOutputBuffer& Write(float v);
    virtual mtStreamOutputBuffer& Write(double v);
    virtual mtStreamOutputBuffer& Write(signed char v);
    virtual mtStreamOutputBuffer& Write(short v);
    virtual mtStreamOutputBuffer& Write(int v);
    virtual mtStreamOutputBuffer& Write(const char* s);
    virtual mtStreamOutputBuffer& Write(const mtString& s);

    void SetError(int error);
    // Copies data in at an offset from the start, end or cursor (whence
    // 0-2); returns the size copied or -1.
    int Write(const void* data, int size, int offset, int whence);
    u32 Seek(int offset, int whence);
    u8* Detach();
    void Attach(u8* buffer, u32 size);

    static int sError;

    /* 0x04 */ u8* mBuffer;
    /* 0x08 */ u32 mSize;
    /* 0x0C */ u32 mPos;
};

class mtNetStreamOutputBuffer : public mtStreamOutputBuffer {
public:
#if defined(MODULE_SERVER) || defined(MTNET_INLINE_DTORS)
    // Inline in the server (its weak copy is in mpsGameObject.cpp) and
    // in the units that define MTNET_INLINE_DTORS.
    virtual ~mtNetStreamOutputBuffer() {}
#else
    virtual ~mtNetStreamOutputBuffer();
#endif
    virtual mtStreamOutputBuffer& Write(unsigned char v);
    virtual mtStreamOutputBuffer& Write(unsigned short v);
    virtual mtStreamOutputBuffer& Write(unsigned int v);
    virtual mtStreamOutputBuffer& Write(float v);
    virtual mtStreamOutputBuffer& Write(double v);
    virtual mtStreamOutputBuffer& Write(signed char v);
    virtual mtStreamOutputBuffer& Write(short v);
    virtual mtStreamOutputBuffer& Write(int v);
    virtual mtStreamOutputBuffer& Write(const char* s);
    virtual mtStreamOutputBuffer& Write(const mtString& s);
};

// A cipher holding its key (kept XORed with 0x17).
class mtCipherModule : public mtObject_static {
public:
    mtCipherModule();
    virtual ~mtCipherModule();
    virtual u8 Create(u16 capacity);
    virtual u8 SetKey(const u8* key, u16 length);
    virtual u8 GetKey(u8* out, u16* length);
    virtual u8 Encrypt(const u8* in, u32 size, u8* out, u32* outSize) = 0;
    virtual u8 Decrypt(const u8* in, u32 size, u8* out, u32* outSize) = 0;

    static void Reserve(u16 capacity);

    /* 0x4 */ u8* mKey;
    /* 0x8 */ u16 mCapacity;
    /* 0xA */ u16 mLength;
};

// Blowfish (ECB, each word byte-swapped: the little-endian layout).
class mtBlowfishCipherModule : public mtCipherModule {
public:
    mtBlowfishCipherModule();
    virtual ~mtBlowfishCipherModule();
    virtual u8 Create(u16 capacity);
    virtual u8 SetKey(const u8* key, u16 length);
    virtual u8 Encrypt(const u8* in, u32 size, u8* out, u32* outSize);
    virtual u8 Decrypt(const u8* in, u32 size, u8* out, u32* outSize);

    static void Reserve(u16 capacity);

    /* 0x0C */ u32* mP;   // [18]
    /* 0x10 */ u32** mS;  // [4][256]
};

// A session's ciphers: the handshake key exchange and, after it, each
// message as {u16 checksum, u32 sequence, u16 length, data} encrypted.
class mpsCipherManager : public mtObject_static {
public:
    mpsCipherManager();
    virtual ~mpsCipherManager();
    // Client: our hello (our send key, under the handshake key).
    virtual u8 MakeHello(u8* out, u32* outSize);
    // Server: takes a hello, answers with it and its own key.
    virtual u8 Accept(const u8* in, u32 size, u8* out, u32* outSize);
    // Client: checks the answer, takes the server's key, echoes it.
    virtual u8 Respond(const u8* in, u32 size, u8* out, u32* outSize);
    // Server: checks the echo.
    virtual u8 CheckEcho(const u8* in, u32 size);
    virtual u8 Encrypt(const u8* in, u32 size, u8* out, u32* outSize);
    virtual u8 Decrypt(const u8* in, u32 size, u8* out, u32* outSize);

    u8 Setup(mtCipherModule* key, mtCipherModule* sendKey, mtCipherModule* recvKey, u16 sendLength, u16 recvLength, u32 blockLength);
    static void Reserve(u16 sendLength, u16 recvLength, u32 blockLength);

    u8 SetSendKey(const u8* data, u16 size) {
        if (mSendKey->SetKey(data, size)) {
            mSendSeq = 1;
            return 1;
        }
        return 0;
    }
    u8 SetRecvKey(const u8* data, u16 size) {
        if (mRecvKey->SetKey(data, size)) {
            mRecvSeq = 0;
            return 1;
        }
        return 0;
    }

    /* 0x04 */ mtCipherModule* mKey;     // the handshake key
    /* 0x08 */ mtCipherModule* mSendKey;
    /* 0x0C */ mtCipherModule* mRecvKey;
    /* 0x10 */ u8* mBuffer;
    /* 0x14 */ u32 mBufferSize;
    /* 0x18 */ u8* mKeyBuffer;
    /* 0x1C */ u8* mKeyBuffer2;
    /* 0x20 */ u16 mKeyBufferSize;
    /* 0x24 */ u32 mSendSeq;
    /* 0x28 */ u8 mRekeyPending; // (the send sequence wrapped)
    /* 0x2C */ u32 mRecvSeq;
};

#include "game/NetMessage.h"

// A session's incoming ring buffer of {u16 length, data} messages, handed
// out one at a time (one that wraps is copied out to mScratch).
class mpsReceiveBuffer : public mtObject_static {
public:
    mpsReceiveBuffer();
    virtual ~mpsReceiveBuffer();
    u8 Release();
    NetMessage* Receive();
    void Reset();
    u8 Create(u32 size, u16 maxMessage);
    static void Reserve(u32 size, u16 maxMessage);

    /* 0x04 */ u32 mSize;
    /* 0x08 */ u8* mData;
    /* 0x0C */ u16 mMaxMessage;
    /* 0x10 */ u8* mScratch;
    /* 0x14 */ u8 mWrapped;
    /* 0x15 */ u8 mLengthBytes[2]; // (a length split by the wrap)
    /* 0x18 */ u32 mHead;
    /* 0x1C */ u32 mTail;
    /* 0x20 */ u32 mMessageStart;
    /* 0x24 */ u16 mMessageLength;
    /* 0x26 */ u8 mHaveLength;
    /* 0x27 */ u8 mHolding;
    /* 0x28 */ u8 mClosed; // (a bad length: the session closes)
    /* 0x2C */ NetMessage mMessage;
};

// A session's outgoing ring buffer: a message is written in place (or in
// mScratch when it would wrap) and committed with its length.
class mpsSendBuffer : public mtObject_static {
public:
    typedef u8 (*WaitCallback)(NetMessage* msg, void* ctx, int tries);

    mpsSendBuffer();
    virtual ~mpsSendBuffer();
    u8 Send();
    NetMessage* Begin(u16 size);
    void SetCallback(void* cb, void* ctx);
    void Reset(int mode);
    u8 Create(u32 size, u16 maxMessage);
    static void Reserve(u32 size, u16 maxMessage);

    u32 Room() {
        if (mSent <= mEnd) {
            return mSize - (mEnd - mSent) - 1;
        }
        return mSent - mEnd - 1;
    }

    /* 0x04 */ u32 mSize;
    /* 0x08 */ u8* mData;
    /* 0x0C */ u16 mMaxMessage; // (with its length)
    /* 0x10 */ u8* mScratch;
    /* 0x14 */ u8 mInScratch;
    /* 0x18 */ u32 mSent;
    /* 0x1C */ u32 mEnd;
    /* 0x20 */ u8 mBuilding;
    /* 0x24 */ NetMessage mMessage;
    /* 0x30 */ WaitCallback mCallback; // (asked while the buffer is full)
    /* 0x34 */ void* mCallbackContext;
};

// The throughput history (one slot per second).
struct mpsTraffic {
    /* 0x0 */ u32 mSent;
    /* 0x4 */ u32 mReceived;
};

// Opt-in shapes of Stop() and Send() (default: in-class bodies). MWCC emits
// the member-pointer constants of every inline body a TU parses, used or
// not (in-class bodies in reverse order: Run, Idle, Idle):
//  MPSCOMM_STATES_OUT_OF_CLASS: out-of-class inlines after the class
//      (constants in definition order: Idle, Idle, Run);
//  MPSCOMM_STATES_DECL_ONLY: declarations only (no constants; the TU must
//      not call them).
#define MPSCOMM_STOP_BODY \
    mStatus = 0; \
    mState = &mpsCommunicationModule::Idle; \
    mSubState = &mpsCommunicationModule::Idle;
#define MPSCOMM_SEND_BODY \
    if (mOut.Send()) { \
        if (mState == &mpsCommunicationModule::Run) { \
            if (!mSendIdle || !mB4) { \
                return 1; \
            } \
            PollSend(); \
        } \
        return 1; \
    } \
    return 0;

// A TCP session (client mpsClientCipherManager.cpp keeps the table of them).
class mpsCommunicationModule : public mtObject_static {
public:
    typedef void (mpsCommunicationModule::*State)();

    mpsCommunicationModule();
    virtual ~mpsCommunicationModule();

    void Idle();
    void Ping();
    void SetKeepAlive(u32 seconds);
    u8 PollReceive();
    void PollSend();
    void Run();
    void SetCallback(int kind, void* cb, void* ctx);
    void Connecting();
    void Close();
    void Attach(s16 socket);
    u8 Connect(const char* host, u16 port, u8 noDelay, u8 keepAlive);
    u8 Create(u32 sendSize, u32 recvSize, u16 port);
    static void Reserve(u32 sendSize, u32 recvSize, u16 port);
    static void SendDone(s16 result, int unused, void* ctx);
    static void ReceiveDone(s16 result, int unused, void* ctx);

    void Count(u32 sent, u32 received);

    NetMessage* Receive() {
        mIn.mClosed = 0;
        NetMessage* msg = mIn.mHead == mIn.mTail ? 0 : mIn.Receive();
        if (mIn.mClosed) {
            Close();
        }
        return msg;
    }
    void Release() { mIn.Release(); }
#if !defined(MPSCOMM_STATES_OUT_OF_CLASS) && !defined(MPSCOMM_STATES_DECL_ONLY)
    void Stop() {
        MPSCOMM_STOP_BODY
    }
#else
    void Stop();
#endif
    NetMessage* BeginSend() { return mOut.Begin(mPort); }
#if !defined(MPSCOMM_STATES_OUT_OF_CLASS) && !defined(MPSCOMM_STATES_DECL_ONLY)
    u8 Send() {
        MPSCOMM_SEND_BODY
    }
#else
    u8 Send();
#endif

    /* 0x04 */ State mState;
    /* 0x10 */ State mSubState;
    /* 0x1C */ s16 mSocket;
    /* 0x20 */ mpsSendBuffer mOut;
    /* 0x58 */ mpsReceiveBuffer mIn;
    /* 0x90 */ u16 mPort;
    /* 0x94 */ int mStatus; // 0 none, 1 connecting, 2 connected
    /* 0x98 */ s16 mError;
    /* 0x9C */ u32 mLocalAddress;
    /* 0xA0 */ u16 mLocalPort;
    /* 0xA4 */ u32 mRemoteAddress;
    /* 0xA8 */ u16 mRemotePort;
    /* 0xAA */ u8 mSendIdle;
    /* 0xAC */ s16 mSendResult;
    /* 0xB0 */ u32 mSending;
    /* 0xB4 */ u8 mB4;
    /* 0xB5 */ u8 mReceiveIdle;
    /* 0xB6 */ s16 mReceiveResult;
    /* 0xB8 */ void* mSendCallback;
    /* 0xBC */ void* mReceiveCallback;
    /* 0xC0 */ void (*mCallback)(int, void*, int);
    /* 0xC4 */ void* mCallbackContext;
    /* 0xC8 */ u32 mKeepAlive; // (seconds)
    /* 0xD0 */ s64 mLastPing;
    /* 0xD8 */ u16 mTrafficSize;
    /* 0xDC */ u32* mTrafficTimes;
    /* 0xE0 */ mpsTraffic* mTraffic;
    /* 0xE4 */ int mTrafficIndex;
};

#ifdef MPSCOMM_STATES_OUT_OF_CLASS
inline void mpsCommunicationModule::Stop() {
    MPSCOMM_STOP_BODY
}
inline u8 mpsCommunicationModule::Send() {
    MPSCOMM_SEND_BODY
}
#endif

// A library message: read from received data, written into its own
// buffer (or one given), with typed reader/writer streams over them.
class mpsMessage : public mtObject_static {
public:
    mpsMessage();
    virtual ~mpsMessage();
    virtual u8 Clear();
    virtual u32 HeaderSize();
    virtual void ReadHeader(mtStreamInputBuffer* in);
    virtual void WriteHeader(mtStreamOutputBuffer* out);

    void WriteTo(mtStreamOutputBuffer* out);
    void ReadFrom(mtStreamInputBuffer* in);
    void Reset();
    void Finish();
    mtStreamOutputBuffer* Writer();
    void EndRead();
    mtStreamInputBuffer* Reader();
    u8 Create(u32 capacity);
    static void Reserve(u32 capacity);

    /* 0x04 */ u16 mId;
    /* 0x06 */ u8 mHasOutput;
    /* 0x08 */ u8* mData;
    /* 0x0C */ u32 mSize;
    /* 0x10 */ u32 mReadPos;
    /* 0x14 */ mtNetStreamInputBuffer mReader;
    /* 0x24 */ u8 mReading;
    /* 0x28 */ u8* mBuffer;
    /* 0x2C */ u32 mBufferSize;
    /* 0x30 */ u8* mOutData; // (another buffer to write into)
    /* 0x34 */ u32 mOutSize;
    /* 0x38 */ u32 mLength;
    /* 0x3C */ mtNetStreamOutputBuffer mWriter;
    /* 0x4C */ u8 unk4C[4];
    /* 0x50 */ u8 mWriting;
};
typedef mpsMessage mpsMessageObject;

struct OSMutex {
    u8 unk0[0x18];
};

class mpsPingTarget {
public:
    virtual ~mpsPingTarget();
    virtual void Reset(u16 value);
    virtual void Poll();
};

// The keepalive ping's peers.
class mpsPingManager : public mtObject_static {
public:
    mpsPingManager();
    virtual ~mpsPingManager();
    u8 Create(u16 count);
    static void Reserve(int count);
    void Poll();
    void Reset();

    /* 0x04 */ u16 mCount;
    /* 0x06 */ s16 mSocket;
    /* 0x08 */ void* m8;
    /* 0x0C */ mpsPingTarget* mTarget;
    /* 0x10 */ u16 m10;
    /* 0x14 */ u8* mEntries; // [mCount], 0x28 each
    /* 0x18 */ OSMutex mMutex;
};

// A fixed-capacity stack.
template <class T>
class mtStack : public mtObject_static {
public:
    mtStack();
    virtual ~mtStack();
    static void Reserve(int capacity);
    u8 Create(int capacity);
    u8 Push(T value);
    T Pop();

    /* 0x4 */ int mCapacity;
    /* 0x8 */ T* mData;
    /* 0xC */ int mTop;
};

template <class T>
mtStack<T>::mtStack() {
    mCapacity = 0;
    mData = 0;
    mTop = -1;
}

// (MTSTACK_DTOR_INLINE: inline in units that see the definition before
// using it, like the server's mpsPlayerServerSystem.cpp; empty by default)
#ifndef MTSTACK_DTOR_INLINE
#define MTSTACK_DTOR_INLINE
#endif
template <class T>
MTSTACK_DTOR_INLINE mtStack<T>::~mtStack() {
    if (mData) {
        mtHeapFree(mData);
        mData = 0;
    }
}

template <class T>
void mtStack<T>::Reserve(int capacity) {
    if (capacity > 0) {
        mtHeapReserve(capacity * 4);
    }
}

template <class T>
u8 mtStack<T>::Create(int capacity) {
    if (capacity <= 0) {
        return 0;
    }
    mCapacity = capacity;
    mData = (T*)mtHeapAlloc(mCapacity * 4);
    if (!mData) {
        mCapacity = 0;
        return 0;
    }
    mTop = -1;
    return 1;
}

template <class T>
u8 mtStack<T>::Push(T value) {
    if (mTop >= mCapacity - 1) {
        return 0;
    }
    mData[++mTop] = value;
    return 1;
}

template <class T>
T mtStack<T>::Pop() {
    if (mTop == -1) {
        return 0;
    }
    return mData[mTop--];
}

// A peer's address as the TCP stack reports it (20 bytes).
struct mpsPeerAddress {
    u32 mKind;
    u32 mAddr[4]; // IPv4 or IPv6
};

// The server's listening socket, handing accepted connections to sessions
// from its pool.
class mpsListenModule : public mtObject_static {
public:
    mpsListenModule();
    virtual ~mpsListenModule();
    mpsCommunicationModule* Poll();
    static void AcceptCallback(s16 socket, int unused, mpsPeerAddress* peer, s16 port, void* ctx);
    void Release(mpsCommunicationModule* session);
    void Stop();
    u8 Listen(const char* host, u16 port, u8 noDelay, u8 keepAlive);
    u8 Create(u16 count, u32 sendSize, u32 recvSize, u16 maxMessage);
    static void Reserve(u16 count, u32 sendSize, u32 recvSize, u16 maxMessage);

    /* 0x04 */ u16 mCount;
    /* 0x08 */ mtStack<mpsCommunicationModule*> mPool;
    /* 0x18 */ s16 mSocket;
    /* 0x1C */ void* mDispatcher;
    /* 0x20 */ u8 mIdle;
    /* 0x22 */ s16 mAccepted; // (-4: none)
    /* 0x24 */ mpsPeerAddress mPeer;
    /* 0x38 */ s16 mPeerPort;
    /* 0x3C */ int mListening;
    /* 0x40 */ s16 mError;
};

// The server's cipher managers by session id.
class mpsMultiCipherManager : public mtObject_static {
public:
    mpsMultiCipherManager() {
        m4 = 1;
        m8 = 0;
    }
    virtual ~mpsMultiCipherManager() {}
    virtual u8 Register(u32 id, mpsCipherManager* manager) = 0;
    virtual void Unregister(u32 id) = 0;
    virtual mpsCipherManager* Get(u32 id) = 0;
    virtual void Reset() = 0;

    /* 0x4 */ int m4;
    /* 0x8 */ u8 m8;
};

class mpsMultiCipherManager_Table : public mpsMultiCipherManager {
public:
    mpsMultiCipherManager_Table();
    virtual ~mpsMultiCipherManager_Table();
    virtual u8 Register(u32 id, mpsCipherManager* manager);
    virtual void Unregister(u32 id);
    virtual mpsCipherManager* Get(u32 id);
    virtual void Reset();

    u8 Create(u32 maxId);
    static void Reserve(u32 maxId);

    /* 0x0C */ u32 mMaxId;
    /* 0x10 */ mpsCipherManager** mTable;
};

#endif
