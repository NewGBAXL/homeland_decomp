// main.dol 0x80007520-0x8000770C: the 0x80-byte settings block of
// unk_800081BC with two more bytes, and its serialization. Names are
// guesses.
#include "game/main/mpsStream.h"

extern "C" {
void fn_800081BC(void* settings);                         // resets the block
void fn_800187B8(mpsStream* stream, void* data, u32 size); // reads raw data
}

class GameSettings {
public:
    GameSettings();
    void Clear();
    void Write(mpsStream* stream);
    void Read(mpsStream* stream);

    /* 0x00 */ u8 mBlock[0x80];
    /* 0x80 */ s8 m80;
    /* 0x81 */ s8 m81;
};

GameSettings::GameSettings() {
    Clear();
}

void GameSettings::Clear() {
    fn_800081BC(mBlock);
    m80 = 0;
    m81 = 0;
}

void GameSettings::Write(mpsStream* stream) {
    stream->WriteS8(m80);
    stream->WriteS8(m81);
    stream->WriteData(this, 0x80);
}

void GameSettings::Read(mpsStream* stream) {
    stream->ReadS8(&m80);
    stream->ReadS8(&m81);
    fn_800187B8(stream, this, 0x80);
}
