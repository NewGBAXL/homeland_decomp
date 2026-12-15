// main.dol 0x80018648-0x800189CC: MemReader, a read cursor over a buffer, and
// mpsStream's big-endian readers (the writers are in msg_writer.cpp). The REL
// sources call fn_8001878C (read raw bytes) by address; other names are
// guesses.
#include "game/ManualMsgRecver.h"
#include "game/main/mpsStream.h"

f32 NormalizeAngle(f32 a);

extern "C" {
void fn_800186B4(MemReader* reader);
void fn_8001878C(mpsStream* stream, u8* out, u32 size);
void fn_800187B8(mpsStream* stream, u8* out, u32 size);
}

void MemReader::Init(void* buf, int size) {
    mCursor = (u8*)buf;
    mBase = (u8*)buf;
    mSize = size;
}

MemReader::~MemReader() {
    fn_800186B4(this);
}

// Hangs if the reader ran past the end of its buffer.
extern "C" void fn_800186B4(MemReader* reader) {
    if ((u32)(reader->mCursor - reader->mBase) > (u32)reader->mSize) {
        while (true) {
        }
    }
}

void mpsStream::ReadS8(s8* out) {
    *out = *mCur;
    mCur++;
}

void mpsStream::ReadU8(u8* out) {
    *out = *mCur;
    mCur++;
}

void mpsStream::ReadU16(u16* out) {
    u8* p = (u8*)out;
    p[0] = *mCur++;
    p[1] = *mCur++;
}

void mpsStream::ReadU32(u32* out) {
    u8* p = (u8*)out;
    p[0] = *mCur++;
    p[1] = *mCur++;
    p[2] = *mCur++;
    p[3] = *mCur++;
}

extern "C" void fn_8001878C(mpsStream* stream, u8* out, u32 size) {
    for (; size != 0; size--) {
        *out = *stream->mCur++;
        out++;
    }
}

extern "C" void fn_800187B8(mpsStream* stream, u8* out, u32 size) {
    fn_8001878C(stream, out, size);
}

void mpsStream::ReadU16s(u16* out, u32 count) {
    for (; count != 0; count--) {
        u8* p = (u8*)out;
        p[0] = *mCur++;
        p[1] = *mCur++;
        out++;
    }
}

void mpsStream::ReadU32s(u32* out, u32 count) {
    for (; count != 0; count--) {
        u8* p = (u8*)out;
        p[0] = *mCur++;
        p[1] = *mCur++;
        p[2] = *mCur++;
        p[3] = *mCur++;
        out++;
    }
}

void mpsStream::ReadVec2(f32* v) {
    ReadU32((u32*)&v[0]);
    ReadU32((u32*)&v[1]);
}

void mpsStream::ReadAngle(f32* out) {
    f32 value;
    ReadU32((u32*)&value);
    *out = NormalizeAngle(value);
}
