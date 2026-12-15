// main.dol 0x80007B20-0x80007CF4: a random 31-bit id with a counter, saved
// as two words (used by system_save.cpp). Names are guesses.
#include "game/main/mpsStream.h"

extern "C" {
u32 OSGetTick(void);
void fn_8001A608(void* rng, u32 seed);     // seeds a random generator
int fn_8001A938(void* rng, int lo, int hi); // random in [lo, hi]
}

struct RandomState {
    u32 mState[4];
};

class GameId {
public:
    void Clear();
    void Generate();
    void ClearCount();
    void Write(mpsStream* stream);
    void Read(mpsStream* stream);

    /* 0x0 */ u32 mId;
    /* 0x4 */ u32 mCount;
};

void GameId::Clear() {
    mId = 0xFFFFFFFF;
    mCount = 0;
}

void GameId::Generate() {
    RandomState rng;
    fn_8001A608(&rng, OSGetTick());
    mId = fn_8001A938(&rng, 0, 0x7FFFFFFF);
}

void GameId::ClearCount() {
    mCount = 0;
}

void GameId::Write(mpsStream* stream) {
    stream->WriteU32(mId);
    stream->WriteU32(mCount);
}

void GameId::Read(mpsStream* stream) {
    stream->ReadU32(&mId);
    stream->ReadU32(&mCount);
}
