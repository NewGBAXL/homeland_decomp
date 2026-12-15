// main.dol 0x8002A8CC-0x8002B1C8: the background music player. A tune is a
// pair of DSP streams (sound/BGM/<name>_L.dsp and _R.dsp, played by
// bgm_stream.cpp) with a fading volume; a tune asked for while another plays
// waits in mNext until the first has stopped. Names are guesses.

extern "C" {
char* strcpy(char* dst, const char* src);
char* strcat(char* dst, const char* src);
char* strncpy(char* dst, const char* src, unsigned long n);

// The interrupt lock (interrupt_lock.cpp).
void fn_8001B364();
void fn_8001B3A4();
}

// One channel's DSP stream (bgm_stream.cpp; 0x140 bytes).
struct BgmStream {
    /* 0x000 */ u8 _000[0x133];
    /* 0x133 */ u8 mState;
    /* 0x134 */ u8 _134[0x140 - 0x134];

    int State() const { return mState; }
    bool Is(int state) const { return state == mState; }
};

// A value moving linearly to a target (ramp.cpp).
struct IntTween {
    /* 0x00 */ s32 mValue;
    /* 0x04 */ s32 mDelta;
    /* 0x08 */ s32 mTarget;
    /* 0x0C */ s32 mSteps;
    /* 0x10 */ u32 mLeft;

    void Set(s32 v) {
        mValue = mTarget = v;
        mLeft = 0;
    }
};

struct Bgm;

extern "C" {
// bgm_stream.cpp (the streams).
void fn_8002B1C8(BgmStream* s);
void fn_8002B284(BgmStream* s);
u8 fn_8002B330(BgmStream* s, Bgm* owner, const char* path, u8 volume, int pan);
void fn_8002B3AC(BgmStream* s);
void fn_8002B41C(BgmStream* s, u8 volume);
u8 fn_8002B458(BgmStream* s, BgmStream* other);
u8 fn_8002B4C8(BgmStream* s);
void fn_8002BD3C(BgmStream* s);

void fn_8002CA60(IntTween* t, s32 target, u32 steps);
s32 fn_8002CA8C(IntTween* t);
}

// Music muted (set elsewhere).
extern u8 lbl_804D7B6A;

struct Bgm {
    /* 0x000 */ u32 mId;
    /* 0x004 */ u8 _004[0x20 - 0x4];
    /* 0x020 */ BgmStream mLeft;
    /* 0x160 */ BgmStream mRight;
    /* 0x2A0 */ char mName[0x40];
    /* 0x2E0 */ char mNext[0x40]; // queued tune
    /* 0x320 */ u8 mNextVolume;
    /* 0x324 */ int mNextFade;
    /* 0x328 */ IntTween mVolume;
    /* 0x33C */ u8 mStopAfterFade;
    /* 0x33D */ u8 mMuted;
    /* 0x340 */ int mState; // 0 idle, 1 playing, 5 stopping, 6 stopped
    /* 0x344 */ int m344;
};

extern "C" {
void fn_8002ACF4(Bgm* bgm, const char* name, u8 volume, int fade);
void fn_8002AE68(Bgm* bgm, const char* name, u8 volume, int fade);
void fn_8002AEB4(Bgm* bgm);
}

char* lbl_804D5C68 = "sound/BGM/";
char* lbl_804D5C74 = "_L.dsp";
char* lbl_804D5C80 = "_R.dsp";

// Builds the paths of a tune's two streams.
extern "C" void fn_8002A8CC(const char* name, char* left, char* right) {
    strcpy(left, lbl_804D5C68);
    strcat(left, name);
    strcat(left, lbl_804D5C74);
    strcpy(right, lbl_804D5C68);
    strcat(right, name);
    strcat(right, lbl_804D5C80);
}

extern "C" void fn_8002A94C(Bgm* bgm, u32 id) {
    bgm->mId = id;
    fn_8002B1C8(&bgm->mLeft);
    fn_8002B1C8(&bgm->mRight);
    fn_8002BD3C(&bgm->mLeft);
    fn_8002BD3C(&bgm->mRight);
    bgm->mName[0] = 0;
    bgm->mNext[0] = 0;
    bgm->mNextVolume = 0;
    bgm->mNextFade = 0;
    bgm->mVolume.Set(0);
    bgm->mMuted = 0;
    bgm->mStopAfterFade = 0;
    bgm->mState = 0;
    bgm->m344 = 0;
}

extern "C" void fn_8002A9C8(Bgm* bgm) {
    fn_8002B284(&bgm->mLeft);
    fn_8002B284(&bgm->mRight);
}

// Plays a tune.
extern "C" void fn_8002AA00(Bgm* bgm, const char* name, u8 volume) {
    fn_8002ACF4(bgm, name, volume, 0);
}

// Stops the music (and drops the queued tune).
extern "C" void fn_8002AA24(Bgm* bgm) {
    bgm->mNext[0] = 0;
    fn_8002AEB4(bgm);
}

// Sets the volume.
extern "C" void fn_8002AA4C(Bgm* bgm, u8 volume) {
    if (bgm->mNext[0]) {
        bgm->mNextVolume = volume;
        bgm->mNextFade = 0;
    } else if (bgm->mState == 5 || bgm->mState == 6) {
        fn_8002ACF4(bgm, bgm->mName, volume, 0);
    } else {
        bgm->mStopAfterFade = 0;
        bgm->mVolume.Set(volume);
        fn_8002B41C(&bgm->mLeft, volume);
        fn_8002B41C(&bgm->mRight, volume);
    }
}

extern "C" void fn_8002AB70(Bgm* bgm, const char* name, u8 volume, int fade);

// Fades the volume to volume over fade frames.
extern "C" void fn_8002AAF4(Bgm* bgm, u8 volume, int fade) {
    if (bgm->mNext[0]) {
        bgm->mNextVolume = volume;
        bgm->mNextFade = fade;
    } else if (bgm->mState == 5 || bgm->mState == 6) {
        fn_8002AB70(bgm, bgm->mName, volume, fade);
    } else {
        if (volume) {
            bgm->mStopAfterFade = 0;
        }
        fn_8002CA60(&bgm->mVolume, volume, fade);
    }
}

// Plays a tune, fading it in over fade frames.
extern "C" void fn_8002AB70(Bgm* bgm, const char* name, u8 volume, int fade) {
    fn_8002ACF4(bgm, name, volume, fade);
}

// Fades out over fade frames, then stops.
extern "C" void fn_8002AB90(Bgm* bgm, int fade) {
    bgm->mNext[0] = 0;
    bgm->mStopAfterFade = 1;
    fn_8002CA60(&bgm->mVolume, 0, fade);
}

extern "C" void fn_8002ABD0(Bgm* bgm) {
    if (bgm->mState == 0) {
        return;
    }
    if (bgm->mVolume.mLeft != 0) {
        int volume = fn_8002CA8C(&bgm->mVolume);
        if (lbl_804D7B6A) {
            fn_8002B41C(&bgm->mLeft, 0);
            fn_8002B41C(&bgm->mRight, 0);
        } else {
            fn_8002B41C(&bgm->mLeft, volume);
            fn_8002B41C(&bgm->mRight, volume);
        }
        if (bgm->mVolume.mLeft == 0) {
            if (volume == 0 && bgm->mStopAfterFade) {
                fn_8002AEB4(bgm);
            }
            bgm->mStopAfterFade = 0;
        }
    } else if (bgm->mMuted != lbl_804D7B6A) {
        bgm->mMuted = lbl_804D7B6A;
        if (bgm->mMuted) {
            fn_8002B41C(&bgm->mLeft, 0);
            fn_8002B41C(&bgm->mRight, 0);
        } else {
            fn_8002B41C(&bgm->mLeft, bgm->mVolume.mValue);
            fn_8002B41C(&bgm->mRight, bgm->mVolume.mValue);
        }
    }
}

extern "C" void fn_8002ACF4(Bgm* bgm, const char* name, u8 volume, int fade) {
    char right[0x40];
    char left[0x40];
    if (bgm->mState != 0) {
        fn_8001B364();
        fn_8002AE68(bgm, name, volume, fade);
        fn_8002AEB4(bgm);
        fn_8001B3A4();
        return;
    }
    if (!name || !name[0]) {
        bgm->mName[0] = 0;
        bgm->mNext[0] = 0;
        bgm->mState = 0;
        return;
    }
    fn_8001B364();
    strncpy(bgm->mName, name, 0x40);
    if (fade <= 0) {
        bgm->mVolume.Set(volume);
    } else {
        bgm->mVolume.Set(0);
        fn_8002CA60(&bgm->mVolume, volume, fade);
        volume = 0;
    }
    bgm->mStopAfterFade = 0;
    char* r = right;
    fn_8002A8CC(name, left, r);
    bgm->mNext[0] = 0;
    bgm->mState = 1;
    if (fn_8002B330(&bgm->mLeft, bgm, left, volume, 0)) {
        if (!fn_8002B330(&bgm->mRight, bgm, r, volume, 0x7F)) {
            fn_8002B3AC(&bgm->mLeft);
        }
    } else {
        bgm->mState = 0;
    }
    fn_8001B3A4();
}

// Queues a tune.
extern "C" void fn_8002AE68(Bgm* bgm, const char* name, u8 volume, int fade) {
    strncpy(bgm->mNext, name, 0x40);
    bgm->mNextVolume = volume;
    bgm->mNextFade = fade;
}

// Stops the streams; once both have stopped, plays the queued tune.
extern "C" void fn_8002AEB4(Bgm* bgm) {
    if (bgm->mState != 0 && bgm->mState != 6) {
        bgm->mState = 5;
        fn_8001B364();
        fn_8002B3AC(&bgm->mLeft);
        fn_8002B3AC(&bgm->mRight);
        bgm->mStopAfterFade = 0;
        fn_8001B3A4();
        if (bgm->mState == 5 && bgm->mLeft.State() == 0 && bgm->mRight.State() == 0) {
            bgm->mState = 0;
            fn_8002ACF4(bgm, bgm->mNext, bgm->mNextVolume, bgm->mNextFade);
        }
    }
}

// Called by a stream when its state changes.
extern "C" u8 fn_8002AF58(Bgm* bgm, BgmStream* stream, int state) {
    BgmStream* other;
    if (stream == &bgm->mLeft) {
        other = &bgm->mRight;
    } else if (stream == &bgm->mRight) {
        other = &bgm->mLeft;
    } else {
        return 0;
    }
    bool same = other->Is(state);
    if (state == 0) {
        if (same) {
            if (bgm->mState == 5) {
                return 1;
            }
            bgm->mState = 0;
            fn_8002ACF4(bgm, bgm->mNext, bgm->mNextVolume, bgm->mNextFade);
        } else {
            bgm->mState = 6;
        }
        return 1;
    }
    if (bgm->mState == 6) {
        switch (state) {
        case 1:
        case 2:
        case 3:
        case 4:
            fn_8002B3AC(stream);
            return 0;
        }
        return 1;
    }
    switch (state) {
    case 2:
        if (same) {
            if (!fn_8002B458(stream, other)) {
                while (true) {
                }
            }
        }
        break;
    case 3:
        if (same) {
            fn_8001B364();
            u8 a = fn_8002B4C8(stream);
            u8 ok = 0;
            if (fn_8002B4C8(other) && a) {
                ok = 1;
            }
            fn_8001B3A4();
            return ok;
        }
        break;
    case 0:
        if (!same) {
            fn_8002B3AC(other);
        }
        break;
    }
    bgm->mState = state;
    return 1;
}
