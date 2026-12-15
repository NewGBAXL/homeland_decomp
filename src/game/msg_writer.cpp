// main.dol 0x800189CC-0x80018CF0: MsgWriter, a write cursor over a
// caller-supplied buffer, and mpsStream's big-endian writers.
#include "game/ManualMsgSender.h"
#include "game/main/mpsStream.h"

// The third word is the buffer's size (ManualMsgSender.h calls it mEnd).
MsgWriter::MsgWriter(void* buffer, u32 size) {
    mCur = (u8*)buffer;
    mBegin = (u8*)buffer;
    mEnd = (u8*)size;
}

MsgWriter::~MsgWriter() {
    Finish();
}

u32 MsgWriterRemaining(MsgWriter* writer) {
    return (u32)writer->mEnd - (writer->mCur - writer->mBegin);
}

void MsgWriter::Finish() {
    if ((u32)(mCur - mBegin) > (u32)mEnd) {
        while (true) {
        }
    }
}

void mpsStream::WriteS8(s8 value) {
    *mCur = value;
    mCur++;
}

void mpsStream::WriteU8(u8 value) {
    *mCur = value;
    mCur++;
}

void mpsStream::WriteS16(s16 value) {
    u8* p = (u8*)&value;
    *mCur++ = p[0];
    *mCur++ = p[1];
}

void mpsStream::WriteU32(u32 value) {
    u8* p = (u8*)&value;
    *mCur++ = p[0];
    *mCur++ = p[1];
    *mCur++ = p[2];
    *mCur++ = p[3];
}

void mpsStream::WriteFloat(f32 value) {
    u8* p = (u8*)&value;
    *mCur++ = p[0];
    *mCur++ = p[1];
    *mCur++ = p[2];
    *mCur++ = p[3];
}

void mpsStream::WriteData(void* data, u32 size) {
    u8* p = (u8*)data;
    for (; size != 0; size--) {
        *mCur++ = *p++;
    }
}

void mpsStream::WriteVec2(const f32* v) {
    WriteFloat(v[0]);
    WriteFloat(v[1]);
}

void mpsStream::WriteF32(const f32* v) {
    WriteFloat(*v);
}
