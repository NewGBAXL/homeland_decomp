// mtIntervalTimer (server; mtStreamOutputBuffer.cpp): per-slot timers
// against a time the owner updates (mNow).

extern "C" s64 OSGetTime();

class mtIntervalTimer : public mtObject_static {
public:
    mtIntervalTimer();
    virtual ~mtIntervalTimer();
    void Clear(u16 i);
    void Restart(u16 i);
    u8 Expired(u16 i);
    u8 Set(u16 i, u32 ms, u8 repeat);
    u8 Create(u16 count);
    static void Reserve(u16 count);

    /* 0x04 */ u16 mCount;
    /* 0x08 */ s64 mNow;
    /* 0x10 */ s64* mIntervals;
    /* 0x14 */ s64* mDeadlines;
    /* 0x18 */ u8* mRepeat;
};

#ifndef OS_TIMER_CLOCK
#define OS_TIMER_CLOCK (*(u32*)0x800000F8 / 4) // the bus clock / 4
#endif

void mtIntervalTimer::Clear(u16 i) {
    if (mCount > i) {
        mIntervals[i] = 0;
        mDeadlines[i] = 0;
        mRepeat[i] = 1;
    }
}

void mtIntervalTimer::Restart(u16 i) {
    if (i < mCount) {
        if (mIntervals[i] != 0) {
            mDeadlines[i] = mNow + mIntervals[i];
        }
    }
}

u8 mtIntervalTimer::Expired(u16 i) {
    if (i < mCount) {
        s64 interval = mIntervals[i];
        if (interval != 0) {
            s64 now = mNow;
            s64* deadline = &mDeadlines[i];
            if (now >= *deadline) {
                if (mRepeat[i]) {
                    *deadline += interval;
                } else {
                    *deadline = now + interval;
                }
                return 1;
            }
            return 0;
        }
    }
    return 0;
}

u8 mtIntervalTimer::Set(u16 i, u32 ms, u8 repeat) {
    if (!ms) {
        return 0;
    }
    if (mCount <= i || mIntervals[i] != 0) {
        return 0;
    }
    mIntervals[i] = (s64)ms * (OS_TIMER_CLOCK / 1000);
    mRepeat[i] = repeat;
    mDeadlines[i] = mNow + mIntervals[i];
    return 1;
}

u8 mtIntervalTimer::Create(u16 count) {
    u32 n = count;
    if (n == 0xFFFF) {
        return 0;
    }
    mIntervals = (s64*)mtHeapAlloc(count * 8);
    if (!mIntervals) {
        return 0;
    }
    mDeadlines = (s64*)mtHeapAlloc(count * 8);
    if (!mDeadlines) {
        return 0;
    }
    mRepeat = (u8*)mtHeapAlloc(n);
    if (!mRepeat) {
        return 0;
    }
    mNow = OSGetTime();
    mCount = count;
    for (u16 i = 0; i < mCount; i++) {
        mIntervals[i] = 0;
        mDeadlines[i] = 0;
        mRepeat[i] = 1;
    }
    return 1;
}

void mtIntervalTimer::Reserve(u16 count) {
    u32 n = count;
    if (n != 0xFFFF) {
        mtHeapReserve(count * 8); // the intervals
        mtHeapReserve(count * 8); // the deadlines
        mtHeapReserve(n);         // the repeat flags
    }
}

mtIntervalTimer::~mtIntervalTimer() {
    if (mIntervals) {
        mtHeapFree(mIntervals);
        mIntervals = 0;
    }
    if (mDeadlines) {
        mtHeapFree(mDeadlines);
        mDeadlines = 0;
    }
    if (mRepeat) {
        mtHeapFree(mRepeat);
        mRepeat = 0;
    }
}

mtIntervalTimer::mtIntervalTimer() {
    mIntervals = 0;
    mDeadlines = 0;
    mRepeat = 0;
}
