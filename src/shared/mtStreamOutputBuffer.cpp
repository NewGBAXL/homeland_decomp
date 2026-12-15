// The network library's output stream (writes into a buffer).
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

// The position an offset from the start, end or cursor (whence 0-2) names.
static inline u8 FindPosition(const u32& size, const u32& cur, int offset, int whence, u32& pos) {
    switch (whence) {
    case 0:
        if (offset < 0 || size < (u32)offset) {
            return 0;
        }
        pos = offset;
        break;
    case 1:
        if (offset > 0 || size < (u32)-offset) {
            return 0;
        }
        pos = size + offset;
        break;
    case 2:
        pos = cur + offset;
        if (size < pos) {
            return 0;
        }
        break;
    }
    return 1;
}

// ---- mtStreamOutputBuffer --------------------------------------------------

int mtStreamOutputBuffer::sError = -1;

#define WRITE(type, code)                                          \
    mtStreamOutputBuffer& mtStreamOutputBuffer::Write(type v) {    \
        if (mPos + sizeof(type) > mSize) {                         \
            sError = code;                                         \
            return *this;                                          \
        }                                                          \
        *(type*)(mBuffer + mPos) = v;                              \
        mPos += sizeof(type);                                      \
        return *this;                                              \
    }

mtStreamOutputBuffer::mtStreamOutputBuffer() {
    mBuffer = 0;
    mSize = 0;
    mPos = 0;
}

mtStreamOutputBuffer::~mtStreamOutputBuffer() {}

void mtStreamOutputBuffer::Attach(u8* buffer, u32 size) {
    if (buffer) {
        mBuffer = buffer;
        mSize = size;
        mPos = 0;
    }
}

u8* mtStreamOutputBuffer::Detach() {
    u8* buffer = mBuffer;
    mBuffer = 0;
    mSize = 0;
    mPos = 0;
    return buffer;
}

int mtStreamOutputBuffer::Write(const void* data, int size, int offset, int whence) {
    if (!data) {
        return -1;
    }
    if (size < 0) {
        return -1;
    }
    u32 pos;
    if (!FindPosition(mSize, mPos, offset, whence, pos)) {
        return -1;
    }
    if (mSize < pos + size) {
        size = mSize - pos;
    }
    memcpy(mBuffer + pos, data, size);
    mPos = pos + size;
    return size;
}

#if defined(MODULE_SERVER)
u32 mtStreamOutputBuffer::Seek(int offset, int whence) {
    u32 pos;
    if (FindPosition(mSize, mPos, offset, whence, pos)) {
        mPos = pos;
    }
    return mPos;
}
#endif

void mtStreamOutputBuffer::SetError(int error) {
    sError = error;
}

WRITE(unsigned char, 0)

WRITE(unsigned short, 1)

WRITE(unsigned int, 2)

WRITE(signed char, 4)

WRITE(short, 5)

WRITE(int, 6)

WRITE(float, 8)

WRITE(double, 9)

mtStreamOutputBuffer& mtStreamOutputBuffer::Write(const char* str) {
    u32 n = strlen(str) + 1;
    u32 pos = mPos;
    if (pos + n > mSize) {
        sError = 10;
        return *this;
    }
    memcpy(mBuffer + pos, str, n);
    mPos += n;
    return *this;
}

mtStreamOutputBuffer& mtStreamOutputBuffer::Write(const mtString& str) {
    mtString::Rep* r = str.mRep;
    u32 pos = mPos;
    u32 n = r->mLength + 1;
    if (pos + n > mSize) {
        sError = 10;
        return *this;
    }
    memcpy(mBuffer + pos, r->mData, n);
    mPos += n;
    return *this;
}

