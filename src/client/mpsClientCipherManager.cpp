// The client's mps layer (client): the messages' read/write cursor
// (NetMessage), the session API over the session table (each handle is an
// index + 1; a session may have a cipher wrapper that takes the calls), and
// the cipher manager. The sessions themselves are in mtStreamOutputBuffer.cpp.
// Placeholder names.
// NONMATCHING: draft.
#include "types.h"
#include "game/NetMessage.h"
#include "game/mtStream.h"

extern "C" {
void* memcpy(void* dst, const void* src, u32 n);
void* memset(void* dst, int c, u32 n);
}

// ---- NetMessage ----------------------------------------------------------

u8 NetMessage::ReadString(char* out) {
    for (int n = mSize - (mCur - mBegin); n > 0; n--) {
        char c = *mCur++;
        *out++ = c;
        if ((s8)c == 0) {
            return 1;
        }
    }
    *out = 0;
    return 0;
}

u8 NetMessage::WriteString(const char* str) {
    u32 len = 0;
    u32 room = mSize - (mCur - mBegin);
    for (u32 i = 0; i < room; i++) {
        if (str[i] == 0) {
            break;
        }
        len++;
    }
    if (room < len + 1) {
        return 0;
    }
    memcpy(mCur, str, len + 1);
    mCur += len + 1;
    return 1;
}

u8 NetMessage::ReadData(void* out, u16 size) {
    memcpy(out, mCur, size);
    mCur += size;
    return 1;
}

u8 NetMessage::WriteData(void* data, u16 size) {
    memcpy(mCur, data, size);
    mCur += size;
    return 1;
}

f32* NetMessage::ReadF32(f32* out) {
    *(u32*)out = *(u32*)mCur;
    mCur += 4;
    return out;
}

u32* NetMessage::ReadU32(u32* out) {
    *out = *(u32*)mCur;
    mCur += 4;
    return out;
}

u16* NetMessage::ReadU16(u16* out) {
    *out = *(u16*)mCur;
    mCur += 2;
    return out;
}

u8* NetMessage::ReadU8(u8* out) {
    *out = *mCur;
    mCur += 1;
    return out;
}

s32* NetMessage::ReadS32(s32* out) {
    *out = *(s32*)mCur;
    mCur += 4;
    return out;
}

s16* NetMessage::ReadS16(s16* out) {
    *out = *(s16*)mCur;
    mCur += 2;
    return out;
}

s8* NetMessage::ReadS8(s8* out) {
    *out = *(s8*)mCur;
    mCur += 1;
    return out;
}

u8 NetMessage::WriteFloat(f32 value) {
    *(u32*)mCur = *(u32*)&value;
    mCur += 4;
    return 1;
}

u8 NetMessage::WriteU32(u32 value) {
    *(u32*)mCur = value;
    mCur += 4;
    return 1;
}

u8 NetMessage::WriteU16(u16 value) {
    *(u16*)mCur = value;
    mCur += 2;
    return 1;
}

u8 NetMessage::WriteU8(u8 value) {
    *mCur = value;
    mCur += 1;
    return 1;
}

u8 NetMessage::WriteS32(s32 value) {
    *(s32*)mCur = value;
    mCur += 4;
    return 1;
}

u8 NetMessage::WriteS16(s16 value) {
    *(s16*)mCur = value;
    mCur += 2;
    return 1;
}

u8 NetMessage::WriteS8(s8 value) {
    *(s8*)mCur = value;
    mCur += 1;
    return 1;
}

// ---- the sessions --------------------------------------------------------

extern "C" {
void fn_3_A1BD8(void* p);   // the library heap
void* fn_3_A1C04(u32 size);
void fn_3_A1CE0(u32 size);  // (counts an allocation, for the heap size)
int rand();
void srand(u32 seed);
s64 OSGetTime();
}

extern "C" {
}

// The network byte order is the host's.
inline u16 MpsNetToHost(u16 x) {
    return x;
}

// A session (mtStreamOutputBuffer.cpp).
typedef mpsCommunicationModule MpsSession;

// The cipher configuration (CNetStartupTask.cpp's MpsCipherConfig).
struct MpsCipherConfig {
    /* 0x00 */ u8 mOn;
    /* 0x04 */ const u8* mKey;
    /* 0x08 */ u16 mKeyLength;
    /* 0x0A */ u16 mClientKeyLength;
    /* 0x0C */ u16 mSessionKeyLength;
    /* 0x0E */ u16 mBlockLength;
    /* 0x10 */ u16 mHeaderLength;
    /* 0x14 */ const u16* mPlainIds; // the message IDs sent unencrypted
    /* 0x18 */ u16 mPlainIdCount;
};



// A cipher session: wraps a session, encrypting what it sends and decrypting
// what it receives (message 0x30), with a key exchange (0x34-0x36) and
// rekeying (0x31). The configuration's plain IDs go unencrypted.
// (Whether the message ID goes unencrypted.)
#define IS_PLAIN(id) (mPlain && (id) >= mMinId && mMaxId >= (id) && mPlain[(id) - mMinId])

class mpsClientCipherManager : public mtObject_static {
public:
    mpsClientCipherManager();
    virtual ~mpsClientCipherManager();

    static void CountHeap(const MpsCipherConfig* config);
    u8 Init(const MpsCipherConfig* config);
    u8 Matches(const MpsCipherConfig* config);
    void ReleaseMessage();
    NetMessage* Receive();
    u8 EndSend();
    NetMessage* BeginSend();
    u8 Answer();
    u8 Hello();

    u8 Flush() {
        NetMessage* msg = mPending;
        u16 id = *(u16*)msg->mBegin;
        if (mPlain && mMinId <= id && id <= mMaxId && mPlain[id - mMinId]) {
            mPending = 0;
            mSession->Send();
            return 1;
        }
        u8* cur = msg->mCur;
        int size = mBufSize;
        if (!mCipher.Encrypt(mPending->mBegin, mPending->mCur - mPending->mBegin, mBuf, (u32*)&size)) {
            return 0;
        }
        mPending->mCur = mPending->mBegin;
        if (!mPending->WriteU16(0x30) || !mPending->WriteData(mBuf, size)) {
            mPending->mCur = cur;
            return 0;
        }
        u8 ok = mSession->Send();
        if (ok) {
            mPending = 0;
        }
        return ok;
    }

    /* 0x04 */ mpsCipherManager mCipher;
    /* 0x34 */ mtBlowfishCipherModule mKey;
    /* 0x48 */ mtBlowfishCipherModule mClientKey;
    /* 0x5C */ mtBlowfishCipherModule mSessionKey;
    /* 0x70 */ u8* mKeyData;
    /* 0x74 */ u16 mKeyLength;
    /* 0x76 */ u16 mClientKeyLength;
    /* 0x78 */ u8* mRandom;
    /* 0x7C */ u16 mRandomLength;
    /* 0x7E */ u16 mBlockLength;
    /* 0x80 */ u16 mHeaderLength;
    /* 0x82 */ u16 mMinId;
    /* 0x84 */ u16 mMaxId;
    /* 0x88 */ u8* mPlain;
    /* 0x8C */ u8* mBuf;
    /* 0x90 */ u16 mBufSize;
    /* 0x94 */ NetMessage* mPending;
    /* 0x98 */ NetMessage mHeld;
    /* 0xA4 */ u8 mHolding;
    /* 0xA8 */ MpsSession* mSession;
};
typedef mpsClientCipherManager MpsCipherSession;

// The library's configuration (CNetStartupTask.cpp's MpsConfig).
struct MpsSessionConfig {
    /* 0x0 */ u32 mBuffer;
    /* 0x4 */ u32 mCipher;
    /* 0x8 */ u16 mPort;
};
struct MpsConfig {
    /* 0x00 */ u32 mMode;
    /* 0x04 */ u32 mHeapSize;
    /* 0x08 */ u16 m8;
    /* 0x0C */ MpsSessionConfig* mConfigs;
    /* 0x10 */ MpsCipherConfig* mCipherConfigs;
    /* 0x14 */ u8 mConfigCount;
};

typedef mpsPingManager MpsListener;

// The session table (separate statics, as in the original).
static MpsConfig sMgr; // the configuration
static u8 sConfigSet;
static u8 sInitialized;
static void* sHeapMemory;
static u8 sStarted;
static u16 sCount;
static MpsSession** sSessions;
static MpsCipherSession** sCiphers; // (null: no ciphers)
static u8* sUsed;
static u8 sPortSet;
static u16 sPortValue;
static MpsListener* sListener;
extern "C" {
}




// (Each call checks the handle the same way.)
#define BAD(i) ((i) < 0 || sCount <= (i) || !sUsed[i])

// Sets the session's key.
extern "C" void fn_3_9F378(u32 session, int key) {
    int i = session - 1;
    if (BAD(i)) {
        return;
    }
    sSessions[i]->SetKeepAlive(key);
}

// Sets one of its callbacks.
extern "C" void fn_3_9F3D4(u32 session, void* cb, void* ctx, int kind) {
    int i = session - 1;
    if (BAD(i)) {
        return;
    }
    sSessions[i]->SetCallback(kind, cb, ctx);
}

// Releases the received message.
extern "C" void fn_3_9F444(u32 session) {
    int i = session - 1;
    if (BAD(i)) {
        return;
    }
    if (sCiphers && sCiphers[i]) {
        sCiphers[i]->ReleaseMessage();
    } else {
        sSessions[i]->mIn.Release();
    }
}

// The next received message, or null.
extern "C" NetMessage* fn_3_9F4C8(u32 session) {
    int i = session - 1;
    if (BAD(i)) {
        return 0;
    }
    if (sCiphers && sCiphers[i]) {
        return sCiphers[i]->Receive();
    }
    return sSessions[i]->Receive();
}

u8 mpsEndSend(u32 session) {
    int i = session - 1;
    if (BAD(i)) {
        return 0;
    }
    if (sCiphers && sCiphers[i]) {
        return sCiphers[i]->EndSend();
    }
    MpsSession* s = sSessions[i];
    if (s->mOut.Send()) {
        if (s->mState == &mpsCommunicationModule::Run) {
            if (!s->mSendIdle || !s->mB4) {
                return 1;
            }
            s->PollSend();
        }
        return 1;
    }
    return 0;
}

NetMessage* mpsBeginSend(u32 session) {
    int i = session - 1;
    if (BAD(i)) {
        return 0;
    }
    if (sCiphers && sCiphers[i]) {
        return sCiphers[i]->BeginSend();
    }
    MpsSession* s = sSessions[i];
    return s->mOut.Begin(s->mPort);
}

// Authenticates (cipher sessions only).
extern "C" u8 fn_3_9F708(u32 session) {
    int i = session - 1;
    if (BAD(i)) {
        return 0;
    }
    if (sCiphers && sCiphers[i]) {
        return sCiphers[i]->Answer();
    }
    return 0;
}

extern "C" u8 fn_3_9F780(u32 session) {
    int i = session - 1;
    if (BAD(i)) {
        return 0;
    }
    if (sCiphers && sCiphers[i]) {
        return sCiphers[i]->Hello();
    }
    return 0;
}

// The session's error.
extern "C" int fn_3_9F7F8(u32 session) {
    int i = session - 1;
    if (BAD(i)) {
        return 0;
    }
    return sSessions[i]->mError;
}

// The session's status.
extern "C" int fn_3_9F840(u32 session) {
    int i = session - 1;
    if (BAD(i)) {
        return 0;
    }
    return sSessions[i]->mStatus;
}

// Disconnects.
extern "C" void fn_3_9F888(u32 session) {
    int i = session - 1;
    if (BAD(i)) {
        return;
    }
    sSessions[i]->Close();
}

// Connects.
extern "C" u8 fn_3_9F8E4(u32 session, const char* host, u16 port, u8 a, u8 b) {
    int i = session - 1;
    if (BAD(i)) {
        return 0;
    }
    return sSessions[i]->Connect(host, port, a, b);
}

// Closes the session (its slot is free again).
extern "C" void fn_3_9F944(u32 session) {
    int i = session - 1;
    if (BAD(i)) {
        return;
    }
    sSessions[i]->Close();
    sUsed[i] = 0;
}

struct MpsBufferConfig {
    u32 mBuffer;
    u32 mCipher;
    u16 mPort;
};

// Opens a free session made for the buffer (and cipher) configuration.
extern "C" u32 fn_3_9F9BC(const MpsBufferConfig* buf, const MpsCipherConfig* cipher) {
    if (!buf) {
        return 0;
    }
    int i;
    for (i = 0; i < sCount; i++) {
        if (sUsed[i]) {
            continue;
        }
        MpsSession* s = sSessions[i];
        MpsBufferConfig own; // the session's own configuration
        own.mBuffer = s->mOut.mSize;
        own.mCipher = s->mIn.mSize;
        own.mPort = s->mPort;
        if (buf->mBuffer != own.mBuffer || buf->mCipher != own.mCipher || buf->mPort != own.mPort) {
            continue;
        }
        if (cipher && cipher->mOn) {
            if (!(sCiphers && sCiphers[i]) || !sCiphers[i]->Matches(cipher)) {
                continue;
            }
        } else if (sCiphers && sCiphers[i]) {
            continue;
        }
        break;
    }
    if (i == sCount) {
        return 0;
    }
    sUsed[i] = 1;
    return i + 1;
}

// Runs the session's state.
extern "C" void fn_3_9FAE0(u32 session) {
    int i = session - 1;
    if (i >= 0 && i < sCount && sUsed[i]) {
        MpsSession* s = sSessions[i];
        (s->*s->mState)();
    }
}

// ---- the library -----------------------------------------------------------

// The caller's network settings (CNetStartupTask.cpp's NetConfig).
struct NetConfig {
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
    /* 0x28 */ u32 m28[7];
};

// The same, as the network library wants it.
struct MpsNetSettings {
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
    /* 0x2C */ u32 m2C[7];
};

#define CONVERT(dst, src) \
    do { \
    memset(dst, 0, sizeof(*dst)); \
    dst->mMode = sMgr.mMode; \
    dst->m4 = src->m0; \
    dst->m8 = src->m4; \
    dst->mC = src->m8; \
    dst->m10 = src->mC; \
    dst->m14 = src->m10; \
    dst->m15 = src->m11; \
    dst->m18 = src->m14; \
    dst->m1C = src->m24; \
    dst->m20 = src->m18; \
    dst->m24 = src->m1C; \
    dst->m28 = src->m20; \
    dst->m29 = src->m21; \
    dst->m2A = src->m22; \
    dst->m2C[0] = src->m28[0]; \
    dst->m2C[1] = src->m28[1]; \
    dst->m2C[2] = src->m28[2]; \
    dst->m2C[3] = src->m28[3]; \
    dst->m2C[4] = src->m28[4]; \
    dst->m2C[5] = src->m28[5]; \
    dst->m2C[6] = src->m28[6]; \
} while (0)

int mpsNetPoll();
u8 mpsNetTerm();
u8 mpsNetInit();
struct mpsNetDefaults;
void mpsNetGetDefaults(mpsNetDefaults* out);
u8 mpsNetConfigure(mpsNetDefaults* d);
u8 mpsNetStop();
int mpsIsLinkUp();
struct mpsNetSettings;
int mpsNetStart(mpsNetSettings* s);
int mpsNetStartBlocking(mpsNetSettings* s);

extern "C" {
void fn_3_A1C30();
u32 fn_3_A1C58(void* mem, u32 size);
u32 fn_3_A1C8C();
}

// Stops the network link.
extern "C" void fn_3_9FB40() {
    mpsNetStop();
    sStarted = 0;
}

// Polls the link starting (0 fine, 1 no library, 2 already up, else its error).
extern "C" int fn_3_9FB6C() {
    if (!sInitialized) {
        return 1;
    }
    if (sStarted) {
        return 2;
    }
    int error = mpsNetPoll();
    if (error != 0) {
        return error;
    }
    if (mpsIsLinkUp() == 1) {
        sStarted = 1;
    }
    return 0;
}

// Starts bringing the link up with the settings.
extern "C" int fn_3_9FBE4(const NetConfig* config) {
    if (!sInitialized) {
        return 1;
    }
    if (sStarted) {
        return 2;
    }
    if (!config) {
        return 0x14;
    }
    MpsNetSettings s;
    CONVERT((&s), config);
    return mpsNetStart((mpsNetSettings*)&s);
}

extern "C" int fn_3_9FD14() {
    return mpsIsLinkUp();
}

extern "C" void fn_3_9FD34() {
    mpsNetStop();
    sStarted = 0;
}

// Brings the link up with the settings at once.
extern "C" int fn_3_9FD60(const NetConfig* config) {
    if (!sInitialized) {
        return 1;
    }
    if (sStarted) {
        return 2;
    }
    if (!config) {
        return 0x14;
    }
    MpsNetSettings s;
    CONVERT((&s), config);
    int error = mpsNetStartBlocking((mpsNetSettings*)&s);
    if (error != 0) {
        return error;
    }
    sStarted = 1;
    return 0;
}

// Tears the library down.
extern "C" void fn_3_9FEA8() {
    if (sCount != 0) {
        int i;
        if (sCiphers) {
            for (i = 0; i < sCount; i++) {
                if (sCiphers[i]) {
                    delete sCiphers[i];
                    sCiphers[i] = 0;
                }
            }
        }
        if (sSessions) {
            for (i = 0; i < sCount; i++) {
                if (sSessions[i]) {
                    delete sSessions[i];
                    sSessions[i] = 0;
                }
            }
        }
        sCount = 0;
        if (sCiphers) {
            fn_3_A1BD8(sCiphers);
            sCiphers = 0;
        }
        if (sSessions) {
            fn_3_A1BD8(sSessions);
            sSessions = 0;
        }
        if (sUsed) {
            fn_3_A1BD8(sUsed);
            sUsed = 0;
        }
    }
    mpsNetTerm();
    if (sHeapMemory) {
        fn_3_A1C30();
        sHeapMemory = 0;
    }
    sConfigSet = 0;
    sInitialized = 0;
}

// Makes the sessions (and their cipher wrappers).
// NONMATCHING (this and fn_3_A036C): the original copies &sMgr into a
// register of its own (addi rX,r31,0) for each block that uses it, and
// keeps that copy alive. Ours always folds it into the base. A local
// pointer (at the top or per block), a reference, and an inline accessor
// all fold the same way.
extern "C" u8 fn_3_A0030() {
    int i;
    if (!mpsNetInit()) {
        return 0;
    }
    MpsSession** sessions = (MpsSession**)fn_3_A1C04(sCount * 4);
    sSessions = sessions;
    if (!sessions) {
        return 0;
    }
    for (i = 0; i < sCount; i++) {
        sSessions[i] = 0;
    }
    u8* used = (u8*)fn_3_A1C04(sCount);
    sUsed = used;
    if (!used) {
        return 0;
    }
    for (i = 0; i < sCount; i++) {
        sUsed[i] = 0;
    }
    if (sMgr.mCipherConfigs) {
        MpsCipherSession** ciphers = (MpsCipherSession**)fn_3_A1C04(sCount * 4);
        sCiphers = ciphers;
        if (!ciphers) {
            return 0;
        }
        for (i = 0; i < sCount; i++) {
            sCiphers[i] = 0;
        }
    }
    for (i = 0; i < sCount; i++) {
        sSessions[i] = new MpsSession;
        if (!sSessions[i]) {
            return 0;
        }
    }
    for (i = 0; i < sMgr.mConfigCount; i++) {
        MpsSessionConfig* c = &sMgr.mConfigs[i];
        if (!sSessions[i]->Create(c->mBuffer, c->mCipher, c->mPort)) {
            return 0;
        }
    }
    if (sMgr.mCipherConfigs) {
        for (i = 0; i < sCount; i++) {
            if (sMgr.mCipherConfigs[i].mOn) {
                sCiphers[i] = new MpsCipherSession;
                if (!sCiphers[i]) {
                    return 0;
                }
                if (!sCiphers[i]->Init(&sMgr.mCipherConfigs[i])) {
                    return 0;
                }
                sCiphers[i]->mSession = sSessions[i];
            }
        }
    }
    return 1;
}

// Gives the library its heap.
extern "C" u8 fn_3_A02B4(void* mem, u32 size) {
    if (!mem || !size) {
        return 0;
    }
    if (sHeapMemory) {
        return 0;
    }
    if (size < fn_3_A1C8C()) {
        return 0;
    }
    sHeapMemory = mem;
    return fn_3_A1C58(mem, size) != 0;
}

extern "C" u32 fn_3_A034C() {
    return fn_3_A1C8C();
}

// The network library's defaults.
struct MpsNetDefaults {
    /* 0x00 */ u8 mOnline;
    /* 0x01 */ u8 mLocal;
    /* 0x02 */ u16 m2;
    /* 0x04 */ u16 mSessions;
    /* 0x08 */ u32 mHeapSize;
    /* 0x0C */ u8 unkC[8];
    /* 0x14 */ u16 m14;
    /* 0x18 */ int m18;
    /* 0x1C */ u8 unk1C[4];
};

extern "C" {
}

// Sets the library up with the configuration (counting the heap it needs).
extern "C" u8 fn_3_A036C(const MpsConfig* config) {
    if (!config) {
        return 0;
    }
    if (sInitialized) {
        return 0;
    }
    if (!config->mConfigs || !config->mConfigCount) {
        return 0;
    }
    MpsConfig* c = &sMgr;
    c->mMode = config->mMode;
    c->mHeapSize = config->mHeapSize;
    c->m8 = config->m8;
    c->mConfigs = config->mConfigs;
    c->mCipherConfigs = config->mCipherConfigs;
    sCount = c->mConfigCount = config->mConfigCount;
    for (int i = 0; i < c->mConfigCount; i++) {
        MpsSessionConfig* sc = &c->mConfigs[i];
        if (sc->mPort == 0) {
            return 0;
        }
        if (sc->mBuffer < sc->mPort || sc->mCipher < sc->mPort) {
            return 0;
        }
        mpsCommunicationModule::Reserve(sc->mBuffer, sc->mCipher, sc->mPort);
        if (c->mCipherConfigs && c->mCipherConfigs[i].mOn) {
            mpsClientCipherManager::CountHeap(&c->mCipherConfigs[i]);
        }
    }
    MpsNetDefaults d;
    mpsNetGetDefaults((mpsNetDefaults*)&d);
    d.mOnline = sMgr.mMode != 0;
    d.mLocal = sMgr.mMode <= 1;
    d.m2 = 1;
    d.mSessions = sCount >= 2 ? sCount : 2;
    d.mHeapSize = c->mHeapSize;
    d.m14 = c->m8;
    d.m18 = 1;
    if (!mpsNetConfigure((mpsNetDefaults*)&d)) {
        return 0;
    }
    fn_3_A1CE0(sCount * 4);
    fn_3_A1CE0(sCount);
    for (int i = 0; i < sCount; i++) {
        fn_3_A1CE0(sizeof(MpsSession));
    }
    if (c->mCipherConfigs) {
        fn_3_A1CE0(sCount * sizeof(mpsClientCipherManager));
        for (int i = 0; i < sCount; i++) {
            fn_3_A1CE0(sizeof(mpsClientCipherManager));
        }
    }
    sInitialized = 1;
    sConfigSet = 1;
    return 1;
}

// The configuration (the network library's defaults until one is set).
extern "C" void fn_3_A05A0(MpsConfig* out) {
    if (!out) {
        return;
    }
    if (!sConfigSet) {
        memset(&sMgr, 0, sizeof(sMgr));
        MpsNetDefaults d;
        mpsNetGetDefaults((mpsNetDefaults*)&d);
        if (d.mOnline) {
            if (d.mLocal) {
                sMgr.mMode = 1;
            } else {
                sMgr.mMode = 3;
            }
        } else {
            sMgr.mMode = 0;
        }
        sMgr.mHeapSize = d.mHeapSize;
        sMgr.m8 = d.m14;
        sMgr.mConfigs = 0;
        sMgr.mCipherConfigs = 0;
        sMgr.mConfigCount = 0;
        sConfigSet = 1;
    }
    out->mMode = sMgr.mMode;
    out->mHeapSize = sMgr.mHeapSize;
    out->m8 = sMgr.m8;
    out->mConfigs = sMgr.mConfigs;
    out->mCipherConfigs = sMgr.mCipherConfigs;
    out->mConfigCount = sMgr.mConfigCount;
}


// The sessions' empty state.
void mpsCommunicationModule::Idle() {}

// ---- the cipher session ----------------------------------------------------

void mpsClientCipherManager::ReleaseMessage() {
    if (mHolding) {
        mHolding = 0;
        mHeld.mCur = 0;
        mHeld.mBegin = 0;
        mHeld.mSize = 0;
        return;
    }
    mSession->Release();
}

// The next message, decrypted (rekeying as the peer asks).
inline NetMessage* mpsClientCipherManager::Receive() {
    NetMessage* msg = mSession->Receive();
    if (!msg) {
        return 0;
    }
    msg->mCur += mHeaderLength;
    u16 id;
    msg->ReadU16(&id);
    if (id != 0x30) {
        msg->mCur = msg->mBegin;
        if (!IS_PLAIN(id)) {
            mSession->Release();
            mSession->Close();
            return 0;
        }
        return msg;
    }
    int size = mBufSize;
    if (!mCipher.Decrypt(msg->mCur, msg->mSize - mHeaderLength - 2, mBuf, (u32*)&size)) {
        mSession->Release();
        mSession->Close();
        return 0;
    }
    mSession->Release();
    id = MpsNetToHost(*(u16*)(mBuf + mHeaderLength));
    if (id == 0x31) {
        mCipher.SetRecvKey(mBuf + mHeaderLength + 2, size - mHeaderLength - 2);
        return Receive();
    }
    mHolding = 1;
    mHeld.mBegin = mHeld.mCur = mBuf;
    mHeld.mSize = size;
    return &mHeld;
}

// Sends the message begun (then the new key, when it is time to rekey).
u8 mpsClientCipherManager::EndSend() {
    if (!Flush()) {
        return 0;
    }
    if (mCipher.mRekeyPending) {
        for (int i = 0; i < mRandomLength; i++) {
            mRandom[i] = rand() % 256;
        }
        NetMessage* msg = mSession->BeginSend();
        if (msg) {
            mPending = msg;
        }
        msg->WriteU16(0x31);
        msg->WriteData(mRandom, mRandomLength);
        Flush();
        if (mCipher.mSendKey->SetKey(mRandom, mRandomLength)) {
            mCipher.mSendSeq = 1;
        }
        mCipher.mRekeyPending = 0;
    }
    return 1;
}

NetMessage* mpsClientCipherManager::BeginSend() {
    NetMessage* msg = mSession->BeginSend();
    if (msg) {
        mPending = msg;
    }
    return msg;
}

// Answers the server's key (0x35) with ours (0x36).
u8 mpsClientCipherManager::Answer() {
    (mSession->*mSession->mState)();
    NetMessage* msg = mSession->Receive();
    if (!msg) {
        return 0;
    }
    u16 id;
    msg->ReadU16(&id);
    if (id != 0x35) {
        mSession->Release();
        mSession->Close();
        return 0;
    }
    int size = mBufSize;
    if (!mCipher.Respond(msg->mCur, msg->mSize - (msg->mCur - msg->mBegin), mBuf, (u32*)&size)) {
        mSession->Close();
        return 0;
    }
    mSession->Release();
    NetMessage* out = mSession->BeginSend();
    out->WriteU16(0x36);
    out->WriteData(mBuf, size);
    return mSession->Send();
}

// Starts the key exchange (0x34) with a new random send key.
u8 mpsClientCipherManager::Hello() {
    for (int i = 0; i < mRandomLength; i++) {
        mRandom[i] = rand() % 256;
    }
    if (mCipher.mSendKey->SetKey(mRandom, mRandomLength)) {
        mCipher.mSendSeq = 1;
    }
    int size = mBufSize;
    if (!mCipher.MakeHello(mBuf, (u32*)&size)) {
        mSession->Close();
        return 0;
    }
    NetMessage* out = mSession->BeginSend();
    out->WriteU16(0x34);
    out->WriteData(mBuf, size);
    return mSession->Send();
}

// Whether the session was made with this configuration.
u8 mpsClientCipherManager::Matches(const MpsCipherConfig* config) {
    if (config->mKeyLength != mKeyLength) {
        return 0;
    }
    for (int i = 0; i < mKeyLength; i++) {
        if (mKeyData[i] != config->mKey[i]) {
            return 0;
        }
    }
    if (config->mClientKeyLength != mClientKeyLength) {
        return 0;
    }
    if (config->mSessionKeyLength != mRandomLength) {
        return 0;
    }
    if (config->mBlockLength != mBlockLength) {
        return 0;
    }
    if (config->mHeaderLength != mHeaderLength) {
        return 0;
    }
    const u16* ids = config->mPlainIds;
    if (ids) {
        if (config->mPlainIdCount) {
            if (!mPlain) {
                return 0;
            }
            for (int id = mMinId; id <= mMaxId; id++) {
                if (mPlain[id - mMinId]) {
                    int j;
                    for (j = 0; j < config->mPlainIdCount; j++) {
                        if (id == ids[j]) {
                            break;
                        }
                    }
                    if (j == config->mPlainIdCount) {
                        return 0;
                    }
                }
            }
            for (int j = 0; j < config->mPlainIdCount; j++) {
                u16 id = ids[j];
                if (id < mMinId || mMaxId < id) {
                    return 0;
                }
                if (!mPlain[id - mMinId]) {
                    return 0;
                }
            }
            return 1;
        }
    }
    if (mPlain) {
        return 0;
    }
    return 1;
}

// The buffer a message needs: the larger of a block-padded payload and the
// padded key exchange.
static inline u32 Round8(u32 n) {
    if (n & 7) {
        n = ((n >> 3) + 1) * 8;
    }
    return n;
}

static inline u16 BufferSize(const MpsCipherConfig* config) {
    u32 block = config->mBlockLength + 8;
    block = Round8(block);
    u16 size = block + 2;
    u32 keys = 0xA + config->mClientKeyLength + config->mSessionKeyLength;
    keys = Round8(keys);
    u16 size2 = keys + 2;
    if (size < size2) {
        size = size2;
    }
    return size;
}

u8 mpsClientCipherManager::Init(const MpsCipherConfig* config) {
    int i;
    if (!config->mKey || !config->mKeyLength || !config->mClientKeyLength || !config->mSessionKeyLength || !config->mBlockLength) {
        return 0;
    }
    u16 bufSize = BufferSize(config);
    if (mKey.Create(config->mKeyLength)) {
        mKey.SetKey(config->mKey, config->mKeyLength);
        mKeyLength = config->mKeyLength;
        mKeyData = (u8*)fn_3_A1C04(mKeyLength);
        if (mKeyData) {
            memcpy(mKeyData, config->mKey, mKeyLength);
            if (mClientKey.Create(config->mClientKeyLength)) {
                mClientKeyLength = config->mClientKeyLength;
                if (mSessionKey.Create(config->mSessionKeyLength)) {
                    mRandom = (u8*)fn_3_A1C04(config->mSessionKeyLength);
                    mRandomLength = config->mSessionKeyLength;
                    if (mRandom) {
                        if (mCipher.Setup(&mKey, &mSessionKey, &mClientKey, config->mSessionKeyLength, config->mClientKeyLength, config->mBlockLength)) {
                            mBlockLength = config->mBlockLength;
                            mHeaderLength = config->mHeaderLength;
                            if (config->mPlainIds && config->mPlainIdCount) {
                                mMinId = 0xFFFF;
                                mMaxId = 0;
                                for (i = 0; i < config->mPlainIdCount; i++) {
                                    u16 id = config->mPlainIds[i];
                                    if (id < mMinId) {
                                        mMinId = id;
                                    }
                                    if (mMaxId < id) {
                                        mMaxId = id;
                                    }
                                }
                                mPlain = (u8*)fn_3_A1C04(mMaxId - mMinId + 1);
                                if (!mPlain) {
                                    return 0;
                                }
                                for (int id = mMinId; id <= mMaxId; id++) {
                                    mPlain[id - mMinId] = 0;
                                }
                                for (i = 0; i < config->mPlainIdCount; i++) {
                                    mPlain[config->mPlainIds[i] - mMinId] = 1;
                                }
                            } else {
                                mMinId = 0;
                                mMaxId = 0;
                                mPlain = 0;
                            }
                            mBuf = (u8*)fn_3_A1C04(bufSize);
                            if (mBuf) {
                                mBufSize = bufSize;
                                mPending = 0;
                                mHeld.mCur = 0;
                                mHeld.mBegin = 0;
                                mHeld.mSize = 0;
                                mHolding = 0;
                                srand((u32)this * (u32)OSGetTime());
                                return 1;
                            }
                            return 0;
                        }
                    }
                }
            }
        }
    }
    return 0;
}

// Counts the allocations Init makes.
void mpsClientCipherManager::CountHeap(const MpsCipherConfig* config) {
    u16 bufSize = BufferSize(config);
    mtBlowfishCipherModule::Reserve(config->mKeyLength);
    fn_3_A1CE0(config->mKeyLength);
    mtBlowfishCipherModule::Reserve(config->mClientKeyLength);
    mtBlowfishCipherModule::Reserve(config->mSessionKeyLength);
    fn_3_A1CE0(config->mSessionKeyLength);
    mpsCipherManager::Reserve(config->mSessionKeyLength, config->mClientKeyLength, config->mBlockLength);
    const u16* ids = config->mPlainIds;
    if (ids) {
        if (config->mPlainIdCount) {
            u16 min = 0xFFFF;
            u16 max = 0;
            for (int i = 0; i < config->mPlainIdCount; i++) {
                u16 id = ids[i];
                if (id < min) {
                    min = id;
                }
                if (max < id) {
                    max = id;
                }
            }
            fn_3_A1CE0(max - min + 1);
        }
    }
    fn_3_A1CE0(bufSize);
}

mpsClientCipherManager::~mpsClientCipherManager() {
    fn_3_A1BD8(mBuf);
    fn_3_A1BD8(mPlain);
    fn_3_A1BD8(mRandom);
}

mpsClientCipherManager::mpsClientCipherManager() {
    mRandom = 0;
    mRandomLength = 0;
    mBlockLength = 0;
    mHeaderLength = 0;
    mMinId = 0;
    mMaxId = 0;
    mPlain = 0;
    mBuf = 0;
    mBufSize = 0;
    mPending = 0;
    mHolding = 0;
    mSession = 0;
}

// ---- the port listener -----------------------------------------------------


extern "C" void fn_3_A1AA0() {
    if (sListener) {
        delete sListener;
        sListener = 0;
    }
    sPortValue = 0;
    sPortSet = 0;
}

extern "C" u8 fn_3_A1B04() {
    if (!sPortSet) {
        return 0;
    }
    MpsListener* l = new mpsPingManager;
    sListener = l;
    if (!l) {
        return 0;
    }
    return l->Create(sPortValue) != 0;
}

extern "C" void fn_3_A1B8C(int port) {
    fn_3_A1CE0(0x30);
    mpsPingManager::Reserve(port);
    sPortValue = port;
    sPortSet = 1;
}

// ---- the library heap ------------------------------------------------------

static mtStaticMemoryManager sStaticHeap;
static mtDynamicMemoryManager sDynamicHeap;


extern "C" void fn_3_A1BD8(void* p) {
    sStaticHeap.Free(p);
}

extern "C" void* fn_3_A1C04(u32 size) {
    return sStaticHeap.Alloc(size);
}

extern "C" void fn_3_A1C30() {
    sStaticHeap.Release();
}

extern "C" u32 fn_3_A1C58(void* mem, u32 size) {
    return (u32)sStaticHeap.Init(mem, size);
}

extern "C" u32 fn_3_A1C8C() {
    return sStaticHeap.GetSize();
}

extern "C" void fn_3_A1CB4(u32 size) {
    sStaticHeap.Unreserve(size);
}

extern "C" void fn_3_A1CE0(u32 size) {
    sStaticHeap.Reserve(size);
}
