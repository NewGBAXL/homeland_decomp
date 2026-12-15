// main.dol 0x8002843C-0x800287C0: the play time clock: accumulated OS ticks,
// saved as 8 bytes and shown as "hhh:mm". Names are guesses.
#include "game/main/mpsStream.h"

extern "C" {
s64 OSGetTime(void);
int sprintf(char* buf, const char* format, ...);
// MemReader.cpp: reads size raw bytes (the REL sources name it by address).
void fn_8001878C(mpsStream* stream, char* out, u32 size);
}

class PlayTime {
public:
    PlayTime();
    void Reset();
    void Read(mpsStream* stream);
    void Write(mpsStream* stream);
    s64 GetTicks();
    s64 GetSeconds();
    s64 GetMinutes();
    int GetHours();
    void Format(char* buf);

    /* 0x00 */ s64 mTotal;
    /* 0x08 */ s64 mStart;
    /* 0x10 */ s8 mStopped;
};

PlayTime::PlayTime() {
    Reset();
}

void PlayTime::Reset() {
    mTotal = 0;
    mStart = OSGetTime();
}

void PlayTime::Read(mpsStream* stream) {
    fn_8001878C(stream, (char*)this, 8);
    mStart = OSGetTime();
}

void PlayTime::Write(mpsStream* stream) {
    s64 ticks = GetTicks();
    stream->WriteData(&ticks, 8);
}

s64 PlayTime::GetTicks() {
    if (mStopped) {
        return mTotal;
    }
    mTotal += OSGetTime() - mStart;
    mStart = OSGetTime();
    return mTotal;
}

s64 PlayTime::GetSeconds() {
    return GetTicks() / (*(u32*)0x800000F8 / 4);
}

s64 PlayTime::GetMinutes() {
    return GetSeconds() / 60;
}

int PlayTime::GetHours() {
    return GetMinutes() / 60;
}

void PlayTime::Format(char* buf) {
    s64 minutes = GetMinutes();
    int hours;
    int mins;
    if (minutes > 60000) {
        hours = 999;
        mins = 59;
    } else {
        hours = minutes / 60;
        mins = minutes % 60;
    }
    sprintf(buf, "%03d:%02d", hours, mins);
}
