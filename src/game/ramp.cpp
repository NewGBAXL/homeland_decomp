// main.dol 0x8002CA60-0x8002CBA0: an integer value that moves linearly to a
// target over a number of steps. Names are guesses.

struct IntTween {
    /* 0x00 */ s32 mValue;
    /* 0x04 */ s32 mDelta; // target - start
    /* 0x08 */ s32 mTarget;
    /* 0x0C */ s32 mSteps;
    /* 0x10 */ u32 mLeft;
};

extern "C" void fn_8002CA60(IntTween* t, s32 target, u32 steps) {
    if (steps < 1) {
        steps = 1;
    }
    t->mTarget = target;
    t->mDelta = t->mTarget - t->mValue;
    t->mLeft = steps;
    t->mSteps = steps;
}

extern "C" s32 fn_8002CA8C(IntTween* t) {
    if (t->mLeft != 0) {
        t->mLeft--;
        t->mValue = t->mTarget - t->mDelta * (s32)t->mLeft / t->mSteps;
    } else {
        t->mValue = t->mTarget;
    }
    return t->mValue;
}
