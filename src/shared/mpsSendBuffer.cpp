// The network library's session send buffer.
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

// ---- mpsSendBuffer ---------------------------------------------------------

mpsSendBuffer::mpsSendBuffer() {
    mSize = 0;
    mData = 0;
    mMaxMessage = 0;
    mScratch = 0;
    mInScratch = 0;
    mSent = 0;
    mEnd = 0;
    mBuilding = 0;
    mCallback = 0;
    mCallbackContext = 0;
}

mpsSendBuffer::~mpsSendBuffer() {
    if (mData) {
        mtHeapFree(mData);
        mData = 0;
    }
    if (mScratch) {
        mtHeapFree(mScratch);
        mScratch = 0;
    }
}

void mpsSendBuffer::Reserve(u32 size, u16 maxMessage) {
    if (!size || maxMessage > 0xFFFD) {
        return;
    }
    mtHeapReserve(size);
    mtHeapReserve(maxMessage + 2);
}

u8 mpsSendBuffer::Create(u32 size, u16 maxMessage) {
    if (!size) {
        return 0;
    }
    if (maxMessage > 0xFFFD) {
        return 0;
    }
    mData = (u8*)mtHeapAlloc(size);
    if (!mData) {
        return 0;
    }
    mSize = size;
    u32 total = maxMessage + 2;
    mScratch = (u8*)mtHeapAlloc(total);
    if (!mScratch) {
        mtHeapFree(mData);
        mData = 0;
        mSize = 0;
        return 0;
    }
    mMaxMessage = total;
    mSent = 0;
    mEnd = 0;
    mBuilding = 0;
    return 1;
}

void mpsSendBuffer::Reset(int mode) {
    mSent = 0;
    mEnd = 0;
    mBuilding = 0;
}

void mpsSendBuffer::SetCallback(void* cb, void* ctx) {
    mCallback = (WaitCallback)cb;
    mCallbackContext = ctx;
}

NetMessage* mpsSendBuffer::Begin(u16 size) {
    if (mBuilding) {
        return 0;
    }
    u16 total = size + 2;
    if (mSize < size || mMaxMessage < total) {
        return 0;
    }
    u32 room = mSent - mEnd - 1;
    if (mSent <= mEnd) {
        room = mSize - (mEnd - mSent) - 1;
    }
    if (total <= room && total <= mSize - mEnd) {
        mMessage.mBegin = mData + (mEnd + 2);
        mMessage.mCur = mMessage.mBegin;
        mMessage.mSize = size;
    } else {
        mMessage.mBegin = mScratch + 2;
        mMessage.mCur = mMessage.mBegin;
        mMessage.mSize = size;
        mInScratch = 1;
    }
    mBuilding = 1;
    return &mMessage;
}

u8 mpsSendBuffer::Send() {
    if (!mBuilding) {
        return 0;
    }
    u8 ok = 1;
    u16 length = mMessage.mCur - mMessage.mBegin;
    if (!mInScratch) {
        *(u16*)(mData + mEnd) = length;
        mEnd += 2;
        mEnd += length;
        if (mEnd == mSize) {
            mEnd = 0;
        }
    } else {
        u16 total = length + 2;
        *(u16*)mScratch = length;
        if (mCallback) {
            int tries = 1;
            while (Room() < total) {
                if (!mCallback(&mMessage, mCallbackContext, tries++)) {
                    break;
                }
                OSYieldThread();
            }
        }
        if (total <= Room()) {
            u32 end = mEnd;
            u32 first = mSize - end;
            if (total <= first) {
                memcpy(mData + end, mScratch, total);
                mEnd += total;
                if (mEnd == mSize) {
                    mEnd = 0;
                }
            } else {
                memcpy(mData + end, mScratch, first);
                mEnd = total - first;
                memcpy(mData, mScratch + first, mEnd);
            }
        } else {
            ok = 0;
        }
        mInScratch = 0;
    }
    mBuilding = 0;
    return ok;
}

