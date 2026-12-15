// The network library's message (server; the client keeps only WriteTo).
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

#ifdef MODULE_SERVER
// ---- mpsMessage --------------------------------------------------------------

#else
#endif

#if !(defined(MODULE_SERVER))
// Writes the message's data (the second buffer when set).
void mpsMessage::WriteTo(mtStreamOutputBuffer* out) {
    WriteHeader(out);
    if (mHasOutput) {
        if (mLength) {
            out->Write(mBuffer, mLength, 0, 2);
        }
    } else {
        if (mSize) {
            out->Write(mData, mSize, 0, 2);
        }
    }
}
#endif

#if defined(MODULE_SERVER)
mpsMessage::mpsMessage()
    : mId(0), mHasOutput(0), mData(0), mSize(0), mReadPos(0), mReading(0), mBuffer(0), mBufferSize(0),
      mOutData(0), mOutSize(0), mLength(0), mWriting(0) {
    Clear();
}
#endif

#if defined(MODULE_SERVER)
mpsMessage::~mpsMessage() {
    if (mBuffer) {
        mtHeapFree(mBuffer);
        mBuffer = 0;
    }
}
#endif

#if defined(MODULE_SERVER)
void mpsMessage::Reserve(u32 capacity) {
    if (capacity) {
        mtHeapReserve(capacity);
    }
}
#endif

#if defined(MODULE_SERVER)
u8 mpsMessage::Create(u32 capacity) {
    if (capacity) {
        mBuffer = (u8*)mtHeapAlloc(capacity);
        if (!mBuffer) {
            return 0;
        }
    }
    mBufferSize = capacity;
    return 1;
}
#endif

#if defined(MODULE_SERVER)
u8 mpsMessage::Clear() {
    mId = 0;
    mHasOutput = 0;
    if (mReading) {
        mReading = 0;
    }
    if (mWriting) {
        mWriting = 0;
    }
    if (!mReading && !mWriting) {
        mData = 0;
        mSize = 0;
        mReadPos = 0;
        mOutData = 0;
        mOutSize = 0;
        mLength = 0;
        mReader.Detach();
        mWriter.Detach();
    }
    return 1;
}
#endif

#if defined(MODULE_SERVER)
void mpsMessage::ReadFrom(mtStreamInputBuffer* in) {
    Clear();
    ReadHeader(in);
    mData = in->mBuffer + in->mPos;
    mSize = in->mSize - in->mPos;
    mLength = mSize;
}
#endif

#if defined(MODULE_SERVER)
void mpsMessage::ReadHeader(mtStreamInputBuffer* in) {
    in->Read(mId);
}
#endif

#if defined(MODULE_SERVER)
void mpsMessage::WriteTo(mtStreamOutputBuffer* out) {
    WriteHeader(out);
    if (mHasOutput) {
        if (mLength) {
            out->Write(mBuffer, mLength, 0, 2);
        }
    } else if (mSize) {
        out->Write(mData, mSize, 0, 2);
    }
}
#endif

#if defined(MODULE_SERVER)
u32 mpsMessage::HeaderSize() {
    return 2;
}
#endif

#if defined(MODULE_SERVER)
void mpsMessage::WriteHeader(mtStreamOutputBuffer* out) {
    out->Write(mId);
}
#endif

#if defined(MODULE_SERVER)
mtStreamInputBuffer* mpsMessage::Reader() {
    if (!mReading) {
        mReading = 1;
        mReader.Attach(mData, mSize);
        mReader.Seek(mReadPos, 2);
    }
    return &mReader;
}
#endif

#if defined(MODULE_SERVER)
void mpsMessage::EndRead() {
    if (mReading) {
        mReadPos = mReader.mPos;
        mReader.Detach();
        mReading = 0;
    }
}
#endif

#if defined(MODULE_SERVER)
mtStreamOutputBuffer* mpsMessage::Writer() {
    if (!mWriting) {
        mWriting = 1;
        if (mOutData) {
            mWriter.Attach(mOutData, mOutSize);
        } else {
            mWriter.Attach(mBuffer, mBufferSize);
        }
        mWriter.Seek(mLength, 2);
    }
    return &mWriter;
}
#endif

#if defined(MODULE_SERVER)
void mpsMessage::Finish() {
    if (mWriting) {
        mLength = mWriter.mPos;
        mWriter.Detach();
        mWriting = 0;
        mHasOutput = 1;
    }
}
#endif

#if defined(MODULE_SERVER)
void mpsMessage::Reset() {
    if (mReading || mWriting) {
        return;
    }
    mData = 0;
    mSize = 0;
    mReadPos = 0;
    mOutData = 0;
    mOutSize = 0;
    mLength = 0;
    mReader.Detach();
    mWriter.Detach();
}
#endif

