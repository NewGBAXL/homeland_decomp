// main.dol 0x8000713C-0x80007390: a world entry (two 13-byte names, two
// words, a short and a byte) with its serialization, and the "name：suffix"
// formatting of names. Names are guesses.
#include "game/main/mpsStream.h"

extern "C" {
void fn_8001878C(mpsStream* stream, char* out, u32 size); // reads a fixed-size string
char* strcpy(char* dst, const char* src);
char* strcat(char* dst, const char* src);
unsigned long strlen(const char* s);
}

static const char sSeparator[] = "\201F";

class WorldEntry {
public:
    void Write(mpsStream* stream);
    void Read(mpsStream* stream);
    static void FormatName(char* dst, const char* name, const char* suffix);

    /* 0x00 */ char mName[0x10];
    /* 0x10 */ u32 m10;
    /* 0x14 */ char mOwner[0x10];
    /* 0x24 */ u32 m24;
    /* 0x28 */ u8 _28[4];
    /* 0x2C */ u16 m2C;
    /* 0x2E */ u8 m2E;
    /* 0x2F */ u8 m2F;
};

void WorldEntry::Write(mpsStream* stream) {
    stream->WriteData(mName, 13);
    stream->WriteU32(m10);
    stream->WriteData(mOwner, 13);
    stream->WriteU32(m24);
    stream->WriteS16(m2C);
    stream->WriteU8(m2E);
}

void WorldEntry::Read(mpsStream* stream) {
    fn_8001878C(stream, mName, 13);
    stream->ReadU32(&m10);
    fn_8001878C(stream, mOwner, 13);
    stream->ReadU32(&m24);
    stream->ReadU16(&m2C);
    stream->ReadU8(&m2E);
    m2F = 0;
}

void WorldEntry::FormatName(char* dst, const char* name, const char* suffix) {
    strcpy(dst, name);
    if (*suffix != 0) {
        if (strlen(dst) > 8) {
            dst[8] = 0;
        }
        strcat(dst, sSeparator);
        strcat(dst, suffix);
    }
}
