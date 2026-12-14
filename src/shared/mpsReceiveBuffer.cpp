// The network library's session receive buffer.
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

// ---- mpsReceiveBuffer ------------------------------------------------------

mpsReceiveBuffer::mpsReceiveBuffer() {
    mSize = 0;
    mData = 0;
    mMaxMessage = 0;
    mScratch = 0;
    mWrapped = 0;
    mHead = 0;
    mTail = 0;
    mMessageStart = 0;
    mMessageLength = 0;
    mHaveLength = 0;
    mHolding = 0;
    mClosed = 0;
}

mpsReceiveBuffer::~mpsReceiveBuffer() {
    if (mData) {
        mtHeapFree(mData);
        mData = 0;
    }
    if (mScratch) {
        mtHeapFree(mScratch);
        mScratch = 0;
    }
}

void mpsReceiveBuffer::Reserve(u32 size, u16 maxMessage) {
    if (size) {
        mtHeapReserve(size);
        mtHeapReserve(maxMessage);
    }
}

u8 mpsReceiveBuffer::Create(u32 size, u16 maxMessage) {
    if (!size) {
        return 0;
    }
    mData = (u8*)mtHeapAlloc(size);
    if (!mData) {
        return 0;
    }
    mSize = size;
    mScratch = (u8*)mtHeapAlloc(maxMessage);
    if (!mScratch) {
        mtHeapFree(mData);
        mData = 0;
        mSize = 0;
        return 0;
    }
    mMaxMessage = maxMessage;
    mHead = 0;
    mTail = 0;
    mMessageStart = 0;
    mMessageLength = 0;
    mHaveLength = 0;
    mHolding = 0;
    return 1;
}

void mpsReceiveBuffer::Reset() {
    mHead = 0;
    mTail = 0;
    mMessageStart = 0;
    mMessageLength = 0;
    mHaveLength = 0;
    mHolding = 0;
}

NetMessage* mpsReceiveBuffer::Receive() {
    if (mHolding) {
        return 0;
    }
    if (!mHaveLength) {
        u32 tail = mTail;
        u32 head = mHead;
        if ((tail > head && tail < head + 2) || (tail < head && tail + mSize < head + 2)) {
            return 0;
        }
        if (head + 2 <= mSize) {
            mMessageLength = *(u16*)(mData + head);
            mHead += 2;
            if (mHead == mSize) {
                mHead = 0;
            }
        } else {
            mLengthBytes[0] = mData[mSize - 1];
            mLengthBytes[1] = mData[0];
            mMessageLength = *(u16*)mLengthBytes;
            mHead = 1;
        }
        mMessageStart = mHead;
        mHaveLength = 1;
    }
    u16 length = mMessageLength;
    u16 max;
    if (length == 0 || (max = mMaxMessage) < length) {
        mClosed = 1;
        return 0;
    }
    u32 start = mMessageStart;
    u32 tail = mTail;
    if (start == tail || (start < tail && tail < start + length) || (tail < start && tail + mSize < start + length)) {
        return 0;
    }
    u32 size = mSize;
    if (start + length <= size) {
        mMessage.mBegin = mData + start;
        mMessage.mCur = mMessage.mBegin;
        mMessage.mSize = mMessageLength;
    } else {
        if (max < length) {
            return 0;
        }
        u32 first = size - start;
        memcpy(mScratch, mData + start, first);
        memcpy(mScratch + first, mData, mMessageLength - first);
        mMessage.mBegin = mScratch;
        mMessage.mCur = mScratch;
        mMessage.mSize = mMessageLength;
        mWrapped = 1;
    }
    mHolding = 1;
    return &mMessage;
}

u8 mpsReceiveBuffer::Release() {
    if (!mHolding) {
        return 0;
    }
    if (!mWrapped) {
        mHead += mMessageLength;
        if (mHead == mSize) {
            mHead = 0;
        }
    } else {
        mHead += mMessageLength;
        mHead -= mSize;
        mWrapped = 0;
    }
    mHaveLength = 0;
    mHolding = 0;
    return 1;
}

