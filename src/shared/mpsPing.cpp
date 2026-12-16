// The network library's ping manager and library-level messages (client).
// NONMATCHING: every function matches, but the client REL does not link
// byte-identical (.text 540 bytes short): with MTNET_INLINE_DTORS this unit
// emits weak copies of ~mtObject_static, ~mtNetStreamInputBuffer and
// ~mtNetStreamOutputBuffer (and mtObject_static's vtable), which the
// original object does not have. mwld keeps the first weak copy, so ours
// replaces the ones in the units that own them. Needs the inlining rearranged
// without losing what MTNET_INLINE_DTORS gives the code here.
#define MPSCOMM_STATES_DECL_ONLY
#define MTNET_INLINE_DTORS // (the stream destructors inline here)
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
struct OSMutex;
extern "C" void OSInitMutex(OSMutex* m);
static const u32 npos = (u32)-1;
static inline u32 max_size() { return (u32)-2; }

#pragma readonly_strings on

// The ping manager and the library-level messages (mtStreamOutputBuffer.cpp).

extern "C" s32 ip4_close(s32 h); // closes a socket (avetcp api.c)

static mpsPingManager* sPingManager;

// ---- messages ----------------------------------------------------------------

struct mpsSessionRef {
    /* 0x0 */ u32 unk0;
    /* 0x4 */ u32 mSession;
};

static bool ReadPing(mtStreamInputBuffer* in, MpsPing* ping);
static bool WritePing(mtStreamOutputBuffer* out, MpsPing* ping);
static bool WriteAuth(mtStreamOutputBuffer* out, MpsAuth* auth);

static bool ReadPing(mtStreamInputBuffer* in, MpsPing* ping);

static bool WritePing(mtStreamOutputBuffer* out, MpsPing* ping);

u8 mpsSendAuth(u32 session, MpsAuth* auth) {
    NetMessage* msg = mpsBeginSend(session);
    mtNetStreamOutputBuffer out;
    out.Attach(msg->mBegin, msg->mSize);
    out.mtNetStreamOutputBuffer::Write((unsigned short)0x7000);
    if (!WriteAuth(&out, auth)) {
        msg->mCur = msg->mBegin;
        mpsEndSend(session);
        return 0;
    }
    msg->mCur += out.mPos;
    out.Detach();
    return mpsEndSend(session);
}

u8 mpsSendPing(u32 session, MpsPing ping) {
    NetMessage* msg = mpsBeginSend(session);
    mtNetStreamOutputBuffer out;
    out.Attach(msg->mBegin, msg->mSize);
    out.mtNetStreamOutputBuffer::Write((unsigned short)0x41);
    if (!WritePing(&out, &ping)) {
        msg->mCur = msg->mBegin;
        mpsEndSend(session);
        return 0;
    }
    msg->mCur += out.mPos;
    out.Detach();
    return mpsEndSend(session);
}

static bool WriteAuth(mtStreamOutputBuffer* out, MpsAuth* auth) {
    out->Write(auth->len1);
    if (auth->len1 && auth->len1 != out->Write(auth->data1, auth->len1, 0, 2)) {
        return 0;
    }
    out->Write(auth->len2);
    if (auth->len2 && auth->len2 != out->Write(auth->data2, auth->len2, 0, 2)) {
        return 0;
    }
    if (mtStreamOutputBuffer::sError != -1) {
        return 0;
    }
    return 1;
}

static bool WritePing(mtStreamOutputBuffer* out, MpsPing* ping) {
    out->Write(ping->value);
    return mtStreamOutputBuffer::sError == -1;
}

static bool ReadPing(mtStreamInputBuffer* in, MpsPing* ping) {
    in->Read(ping->value);
    return mtStreamInputBuffer::sError == -1;
}

u8 mpsReadPing(NetMessage* msg, MpsPing* out) {
    if (!msg) {
        return 0;
    }
    mtNetStreamInputBuffer in;
    in.Attach(msg->mCur, msg->mSize - (msg->mCur - msg->mBegin));
    if (ReadPing(&in, out)) {
        msg->mCur += in.mPos;
        in.Detach();
        return 1;
    }
    in.Detach();
    return 0;
}

u8 mpsSendMessage(mpsSessionRef* ref, mpsMessageObject* m) {
    mtNetStreamOutputBuffer out;
    NetMessage* msg = mpsBeginSend(ref->mSession);
    if (!msg) {
        return 0;
    }
    if (m->mLength + m->HeaderSize() <= msg->mSize) {
        out.Attach(msg->mBegin, msg->mSize);
        m->WriteTo(&out);
        msg->mCur += out.mPos;
        return mpsEndSend(ref->mSession);
    }
    mpsEndSend(ref->mSession);
    return 0;
}

void mpsPingManager::Reset() {
    mTarget->Reset(0xFFFF);
}

void mpsPingManager::Poll() {
    mTarget->Poll();
}

mpsPingManager::mpsPingManager() {
    mCount = 0;
    mSocket = -1;
    m8 = 0;
    mTarget = 0;
    m10 = 0;
    mEntries = 0;
    sPingManager = this;
}

mpsPingManager::~mpsPingManager() {
    if (mSocket != -1) {
        ip4_close(mSocket);
        mSocket = -1;
    }
    sPingManager = 0;
}

void mpsPingManager::Reserve(int count) {
    if ((u16)count != 0xFFFF) {
        mtHeapReserve(0x10);
        mtHeapReserve(0x10);
        mtHeapReserve((u16)count * 0x28);
    }
}

u8 mpsPingManager::Create(u16 count) {
    if (count == 0xFFFF) {
        return 0;
    }
    mCount = count;
    m8 = mtHeapAlloc(0x10);
    mTarget = (mpsPingTarget*)mtHeapAlloc(0x10);
    mEntries = (u8*)mtHeapAlloc(count * 0x28);
    if (!m8 || !mTarget || !mEntries) {
        return 0;
    }
    for (int i = 0; i < count; i++) {
        *(u32*)(mEntries + i * 0x28 + 4) = 0;
    }
    OSInitMutex(&mMutex);
    return 1;
}

