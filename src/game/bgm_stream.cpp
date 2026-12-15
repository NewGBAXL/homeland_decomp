// main.dol 0x8002B1C8-0x8002BF6C: one channel of streamed background music.
// A MusyX stream plays a DSP ADPCM file through a double buffer that is
// refilled from the file (via stream_cache.cpp's readers) whenever the player
// has used up one half; looping files jump back to their loop start. Every
// state change is reported to the owning player (bgm_player.cpp). Names are
// guesses.

struct DVDFileInfo {
    /* 0x00 */ u8 _00[0x3C];
};

extern "C" {
void* memcpy(void* dst, const void* src, unsigned long n);
void* memset(void* dst, int c, unsigned long n);
char* strncpy(char* dst, const char* src, unsigned long n);

void* fn_800182A8(int heap, u32 size); // heap alloc
void fn_80018378(void* p);             // heap free

void DCStoreRange(void* addr, u32 nBytes);
}

struct DVDCommandBlock;
s32 DiscGetStatus(const DVDCommandBlock* block);

// From MusyX's musyx.h.
typedef u32 SND_STREAMID;
#define SND_ID_ERROR 0xFFFFFFFF

struct SND_ADPCMSTREAM_INFO {
    s16 coefTab[8][2];
};

extern "C" {
SND_STREAMID sndStreamAllocEx(u8 prio, void* buffer, u32 samples, u32 frq, u8 vol, u8 pan, u8 span, u8 auxa,
                              u8 auxb, u8 studio, u32 flags,
                              u32 (*updateFunction)(void* buffer1, u32 len1, void* buffer2, u32 len2, u32 user),
                              u32 user, SND_ADPCMSTREAM_INFO* adpcmInfo);
void sndStreamFree(SND_STREAMID stid);
void sndStreamMixParameterEx(SND_STREAMID stid, u8 vol, u8 pan, u8 span, u8 auxa, u8 auxb);
void sndStreamADPCMParameter(SND_STREAMID stid, SND_ADPCMSTREAM_INFO* adpcmInfo);
void sndStreamFrq(SND_STREAMID stid, u32 frq);
bool sndStreamActivate(SND_STREAMID stid);
void sndStreamDeactivate(SND_STREAMID stid);
void sndStreamARAMUpdate(SND_STREAMID stid, u32 off1, u32 len1, u32 off2, u32 len2);
}

// stream_cache.cpp.
struct StreamCache;
struct StreamReader;
typedef void (*StreamCallback)(s32 result, StreamReader* reader);

struct StreamReader {
    /* 0x00 */ DVDFileInfo mFile;
    /* 0x3C */ StreamCallback mAramCallback;
    /* 0x40 */ StreamCallback mDiscCallback;
    /* 0x44 */ StreamCache* mCache;
    /* 0x48 */ int mState;
};

extern "C" {
void fn_8002C5EC(StreamReader* r);
u8 fn_8002C5FC(StreamReader* r, const char* path);
void fn_8002C6F8(StreamReader* r);
void fn_8002C770(StreamReader* r, void* dst, s32 size, s32 offset, StreamCallback cb);
u8 fn_8002C964(StreamReader* r);
}

// A DSP ADPCM file header.
struct DspHeader {
    /* 0x00 */ u32 mSamples;
    /* 0x04 */ u32 mNibbles;
    /* 0x08 */ u32 mRate;
    /* 0x0C */ u16 mLoop;
    /* 0x0E */ u16 mFormat;
    /* 0x10 */ u32 mLoopStart;
    /* 0x14 */ u32 mLoopEnd;
    /* 0x18 */ u32 mCurrent;
    /* 0x1C */ SND_ADPCMSTREAM_INFO mCoefs;
    /* 0x3C */ u8 _3C[0x60 - 0x3C];
};

struct Bgm;

// 0x140 bytes.
struct BgmStream {
    /* 0x000 */ DspHeader mHeader;
    /* 0x060 */ Bgm* mOwner;
    /* 0x064 */ char mPath[0x40];
    /* 0x0A4 */ u32 mDataEnd; // byte offsets in the file's sample data
    /* 0x0A8 */ u32 mLoopStart;
    /* 0x0AC */ u32 mLoopEnd;
    /* 0x0B0 */ SND_ADPCMSTREAM_INFO mCoefs;
    /* 0x0D0 */ StreamReader mReader;
    /* 0x11C */ SND_STREAMID mStream;
    /* 0x120 */ u32 mReadPos;
    /* 0x124 */ void* mBuffer;
    /* 0x128 */ u32 mHalfBytes;
    /* 0x12C */ u32 mSamples;
    /* 0x130 */ u8 mHalf; // the half being refilled next
    /* 0x131 */ u8 mVolume;
    /* 0x132 */ u8 mPan;
    /* 0x133 */ u8 mState; // 0 idle, 1 opening, 2 loading, 3 ready, 4 playing, 5 stopping
    /* 0x134 */ u8 mEnded;
    /* 0x135 */ u8 mStop;
    /* 0x136 */ u8 mBusy; // a read is pending
    /* 0x138 */ int mLoopRest;

    int State() const { return mState; }
};

extern "C" {
u8 fn_8002AF58(Bgm* bgm, BgmStream* stream, int state);

u8 fn_8002B2D0(BgmStream* s, int state);
void fn_8002B59C(BgmStream* s);
u8 fn_8002B5FC(BgmStream* s);
void fn_8002B690(BgmStream* s, s32 result);
void fn_8002B7F4(BgmStream* s);
void fn_8002B85C(BgmStream* s);
void fn_8002B9B4(BgmStream* s);
void fn_8002BAAC(BgmStream* s, s32 result);
void fn_8002BB90(BgmStream* s, s32 result);
void* fn_8002BC3C(BgmStream* s, u32 offset);
u32 fn_8002BC64(void* buffer1, u32 len1, void* buffer2, u32 len2, u32 user);
u32 fn_8002BC9C(BgmStream* s, u32 len);
void fn_8002BD74(s32 result, StreamReader* r);
void fn_8002BDD8(s32 result, StreamReader* r);
void fn_8002BE3C(s32 result, StreamReader* r);
}

static BgmStream* sStreams[4];

extern "C" void fn_8002B1C8(BgmStream* s) {
    s->mState = 0;
    s->mBuffer = fn_800182A8(1, 0xD680);
    if (!s->mBuffer) {
        while (true) {}
    }
    s->mStream = sndStreamAllocEx(0xFF, s->mBuffer, 0x17760, 48000, 0, 0x40, 0, 0, 0, 0, 0x30001, fn_8002BC64,
                                  (u32)s, 0);
    if (s->mStream == SND_ID_ERROR) {
        while (true) {}
    }
}

extern "C" void fn_8002B284(BgmStream* s) {
    if (s->mBuffer) {
        sndStreamFree(s->mStream);
        fn_80018378(s->mBuffer);
        s->mBuffer = 0;
    }
}

extern "C" u8 fn_8002B2D0(BgmStream* s, int state) {
    s->mState = state;
    if (state == 0 && s->mReader.mState == 1) {
        fn_8002C6F8(&s->mReader);
    }
    return fn_8002AF58(s->mOwner, s, state);
}

extern "C" u8 fn_8002B330(BgmStream* s, Bgm* owner, const char* path, u8 volume, int pan) {
    if (s->State() != 0) {
        while (true) {}
    }
    strncpy(s->mPath, path, 0x40);
    s->mVolume = volume;
    s->mPan = pan;
    s->mOwner = owner;
    s->mEnded = 0;
    s->mStop = 0;
    return fn_8002B5FC(s);
}

extern "C" void fn_8002B3AC(BgmStream* s) {
    switch (s->State()) {
    case 1:
        fn_8002B7F4(s);
        break;
    case 2:
    case 4:
        if (!s->mStop) {
            s->mStop = 1;
        }
        break;
    case 3:
        fn_8002B2D0(s, 0);
        break;
    }
}

extern "C" void fn_8002B41C(BgmStream* s, u8 volume) {
    s->mVolume = volume;
    sndStreamMixParameterEx(s->mStream, volume, s->mPan, 0, 0, 0);
}

// Whether two streams' files have the same format (and so can play in sync).
extern "C" u8 fn_8002B458(BgmStream* s, BgmStream* other) {
    u8 same = 0;
    if (s->mHeader.mRate == other->mHeader.mRate && s->mHeader.mLoop == other->mHeader.mLoop &&
        s->mHeader.mLoopStart == other->mHeader.mLoopStart && s->mHeader.mLoopEnd == other->mHeader.mLoopEnd &&
        s->mHeader.mSamples == other->mHeader.mSamples && s->mHeader.mNibbles == other->mHeader.mNibbles) {
        same = 1;
    }
    return same;
}

extern "C" u8 fn_8002B4C8(BgmStream* s) {
    sndStreamMixParameterEx(s->mStream, s->mVolume, s->mPan, 0, 0, 0);
    sndStreamFrq(s->mStream, s->mHeader.mRate);
    sndStreamADPCMParameter(s->mStream, &s->mHeader.mCoefs);
    sndStreamARAMUpdate(s->mStream, 0, s->mSamples / 2, 0, 0);
    if (fn_8002B2D0(s, 4)) {
        if (sndStreamActivate(s->mStream)) {
            if (s->mHeader.mLoop) {
                fn_8002B9B4(s);
            } else {
                fn_8002B85C(s);
            }
            return 1;
        }
        fn_8002B2D0(s, 0);
    }
    return 0;
}

extern "C" void fn_8002B59C(BgmStream* s) {
    s->mStop = 0;
    sndStreamDeactivate(s->mStream);
    if (s->mBusy) {
        fn_8002B2D0(s, 5);
    } else {
        fn_8002B2D0(s, 0);
    }
}

// Opens the file and reads its header.
extern "C" u8 fn_8002B5FC(BgmStream* s) {
    if (fn_8002C5FC(&s->mReader, s->mPath)) {
        if (!fn_8002B2D0(s, 1)) {
            return 0;
        }
        s->mBusy = 1;
        fn_8002C770(&s->mReader, s, 0x60, 0, fn_8002BD74);
        return 1;
    }
    fn_8002B2D0(s, 0);
    return 0;
}

// The header has arrived: read the first half buffer.
extern "C" void fn_8002B690(BgmStream* s, s32 result) {
    if (s->State() != 1 && s->State() != 5) {
        while (true) {}
    }
    s->mBusy = 0;
    if (s->State() == 5 || result < 0) {
        fn_8002B2D0(s, 0);
        return;
    }
    memcpy(&s->mCoefs, &s->mHeader.mCoefs, sizeof(SND_ADPCMSTREAM_INFO));
    s->mDataEnd = (s->mHeader.mNibbles >> 1) & ~0x1F;
    s->mLoopStart = (s->mHeader.mLoopStart >> 1) & ~7;
    s->mLoopEnd = ((s->mHeader.mLoopEnd + 0xF) >> 1) & ~7;
    if (s->mHeader.mLoop) {
        if (s->mLoopStart & 0x1F) {
            while (true) {}
        }
        if (s->mLoopEnd & 0x1F) {
            while (true) {}
        }
    }
    s->mSamples = 0x17760;
    s->mHalfBytes = 0x6B40;
    if (fn_8002B2D0(s, 2)) {
        u32 size;
        if (s->mDataEnd < s->mHalfBytes) {
            size = s->mDataEnd;
            memset((u8*)s->mBuffer + s->mDataEnd, 0, s->mHalfBytes - s->mDataEnd);
        } else {
            size = s->mHalfBytes;
        }
        s->mHalf = 1;
        s->mReadPos = s->mHalfBytes + 0x60;
        s->mBusy = 1;
        fn_8002C770(&s->mReader, s->mBuffer, size, 0x60, fn_8002BDD8);
    }
}

extern "C" void fn_8002B7F4(BgmStream* s) {
    if (s->State() != 1) {
        while (true) {}
    }
    fn_8002C964(&s->mReader);
    if (s->mBusy) {
        fn_8002B2D0(s, 5);
    } else {
        fn_8002B2D0(s, 0);
    }
}

// Refills a half buffer (no loop: pads with silence at the end).
extern "C" void fn_8002B85C(BgmStream* s) {
    if (s->mBusy) {
        s->mHalf ^= 1;
        return;
    }
    u32 half;
    u32 size = half = s->mHalfBytes;
    u8* dst = (u8*)fn_8002BC3C(s, 0);
    if (s->mReadPos + size > s->mDataEnd) {
        if (s->mDataEnd > s->mReadPos) {
            size = s->mDataEnd - s->mReadPos;
            if (size > s->mHalfBytes) {
                while (true) {}
            }
            memset(dst + size, 0, half - size);
        } else {
            memset(dst, 0, half);
            DCStoreRange(dst, half);
            sndStreamARAMUpdate(s->mStream, s->mHalf ? s->mSamples / 2 : 0, s->mSamples / 2, 0, 0);
            size = 0;
        }
    }
    s->mHalf ^= 1;
    if (size) {
        s->mBusy = 1;
        u32 pos = s->mReadPos;
        s->mReadPos = pos + size;
        fn_8002C770(&s->mReader, dst, size, pos, fn_8002BDD8);
    } else if (!s->mEnded) {
        s->mEnded = 1;
    } else {
        fn_8002B59C(s);
    }
}

// Refills a half buffer of a looping file.
extern "C" void fn_8002B9B4(BgmStream* s) {
    if (s->mBusy) {
        s->mHalf ^= 1;
        return;
    }
    u32 half;
    u32 size = half = s->mHalfBytes;
    void* dst = fn_8002BC3C(s, 0);
    s->mLoopRest = 0;
    if (s->mReadPos + size > s->mLoopEnd) {
        if (s->mLoopEnd > s->mReadPos) {
            size = s->mLoopEnd - s->mReadPos;
            s->mLoopRest = half - size;
        } else {
            s->mReadPos = s->mLoopStart;
        }
    }
    s->mBusy = 1;
    u32 pos = s->mReadPos;
    s->mReadPos = pos + size;
    if (s->mLoopRest > 0) {
        fn_8002C770(&s->mReader, dst, size, pos, fn_8002BE3C);
    } else {
        s->mHalf ^= 1;
        fn_8002C770(&s->mReader, dst, size, pos, fn_8002BDD8);
    }
}

extern "C" void fn_8002BAAC(BgmStream* s, s32 result) {
    s->mBusy = 0;
    fn_8002C5EC(&s->mReader);
    if (s->State() == 5 || result < 0) {
        fn_8002B2D0(s, 0);
        return;
    }
    if (DiscGetStatus((DVDCommandBlock*)&s->mReader.mFile) == 1) {
        return;
    }
    switch (s->State()) {
    case 2:
        fn_8002B2D0(s, 3);
        break;
    case 3:
        break;
    case 4:
        sndStreamARAMUpdate(s->mStream, s->mHalf ? 0 : s->mSamples / 2, s->mSamples / 2, 0, 0);
        break;
    }
}

// The part before the loop end has arrived: read the rest from the loop start.
extern "C" void fn_8002BB90(BgmStream* s, s32 result) {
    if (s->State() == 5 || result < 0) {
        s->mBusy = 0;
        fn_8002B2D0(s, 0);
        return;
    }
    void* dst = fn_8002BC3C(s, s->mHalfBytes - s->mLoopRest);
    s->mReadPos = s->mLoopStart + s->mLoopRest;
    int size = s->mLoopRest;
    s->mLoopRest = 0;
    s->mHalf ^= 1;
    s->mBusy = 1;
    fn_8002C770(&s->mReader, dst, size, s->mLoopStart, fn_8002BDD8);
}

extern "C" void* fn_8002BC3C(BgmStream* s, u32 offset) {
    u32 base = s->mHalf ? (u32)s->mBuffer + s->mHalfBytes : (u32)s->mBuffer;
    return (void*)(offset + base);
}

// The stream's update callback.
extern "C" u32 fn_8002BC64(void* buffer1, u32 len1, void* buffer2, u32 len2, u32 user) {
    BgmStream* s = (BgmStream*)user;
    if (len1 + len2 > s->mSamples) {
        while (true) {}
    }
    return fn_8002BC9C(s, len1 + len2);
}

extern "C" u32 fn_8002BC9C(BgmStream* s, u32 len) {
    if (s->mStop) {
        fn_8002B59C(s);
        return 0;
    }
    if (len < s->mSamples / 2) {
        return 0;
    }
    if (s->mHeader.mLoop) {
        fn_8002B9B4(s);
    } else {
        fn_8002B85C(s);
    }
    return s->mSamples / 2;
}

extern "C" void fn_8002BD14() {
    for (int i = 0; i < 4; i++) {
        sStreams[i] = 0;
    }
}

extern "C" void fn_8002BD3C(BgmStream* s) {
    for (int i = 0; i < 4; i++) {
        if (!sStreams[i]) {
            sStreams[i] = s;
            return;
        }
    }
    while (true) {}
}

extern "C" void fn_8002BD74(s32 result, StreamReader* r) {
    for (int i = 0; i < 4; i++) {
        BgmStream* s = sStreams[i];
        if (s && &s->mReader == r) {
            fn_8002B690(s, result);
            return;
        }
    }
    while (true) {}
}

extern "C" void fn_8002BDD8(s32 result, StreamReader* r) {
    for (int i = 0; i < 4; i++) {
        BgmStream* s = sStreams[i];
        if (s && &s->mReader == r) {
            fn_8002BAAC(s, result);
            return;
        }
    }
    while (true) {}
}

extern "C" void fn_8002BE3C(s32 result, StreamReader* r) {
    for (int i = 0; i < 4; i++) {
        BgmStream* s = sStreams[i];
        if (s && &s->mReader == r) {
            fn_8002BB90(s, result);
            return;
        }
    }
    while (true) {}
}
