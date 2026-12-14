// main.dol 0x8000770C-0x80007B20: StatLog (the REL's MsConnect name), a saved
// record of three bytes and a list of up to 35 (id, value) entries kept in a
// ring buffer; Write pads the list with empty entries. Names are guesses.
#include "game/main/mpsStream.h"

class StatLog;

extern "C" {
// MemReader.cpp: reads size raw bytes.
void fn_800187B8(mpsStream* stream, void* out, u32 size);
// StatLog's Clear (the REL sources call it by address).
void fn_8000777C(StatLog* log);
}

// A fixed-capacity ring buffer.
template <class T, u32 N>
class TRing {
public:
    TRing() {
        mStart = 0;
        mCount = 0;
    }

    void Clear() {
        mStart = 0;
        mCount = 0;
    }

    int Count() { return mCount; }
    bool IsFull() { return mCount >= N; }

    T& At(int i) {
        if (!(i < mCount)) {
            while (true) {
            }
        }
        u32 index = mStart + i;
        if (index >= N) {
            index -= N;
        }
        return mData[index];
    }

    T& operator[](int i) {
        if (!(i < mCount)) {
            while (true) {
            }
        }
        u32 index = i + mStart;
        if (index >= N) {
            index -= N;
        }
        return mData[index];
    }

    void PushBack(const T& value) {
        u32 index = mStart + mCount;
        if (index >= N) {
            index -= N;
        }
        mData[index] = value;
        mCount++;
    }

    void RemoveAt(int i) {
        if (!(i < mCount)) {
            while (true) {
            }
        }
        int n = mCount - i;
        u32 index = mStart + i;
        if (index >= N) {
            index -= N;
        }
        mCount--;
        for (n--; n > 0; n--) {
            u32 next = index + 1;
            if (next >= N) {
                next = 0;
            }
            mData[index] = mData[next];
            index = next;
        }
    }

    /* 0x000 */ T mData[N];
    /* 0x118 */ u32 mStart;
    /* 0x11C */ int mCount;
};

struct IdEntry {
    IdEntry() {
        mId = -1;
        mValue = 0;
    }

    /* 0x0 */ int mId; // -1: empty
    /* 0x4 */ u32 mValue;
};

class StatLog {
public:
    StatLog();
    void Set(u8 r, u8 g, u8 b);
    void Remove(int id);
    void Write(mpsStream* stream);
    void Read(mpsStream* stream);

    /* 0x000 */ s8 mFlag;
    /* 0x001 */ u8 mR;
    /* 0x002 */ u8 mG;
    /* 0x003 */ u8 mB;
    /* 0x004 */ TRing<IdEntry, 35> mEntries;
};

extern "C" void fn_8000777C(StatLog* log) {
    log->mFlag = 0;
    log->mR = 0xFF;
    log->mG = 0xFF;
    log->mB = 0xFF;
    log->mEntries.Clear();
}

StatLog::StatLog() {
    fn_8000777C(this);
}

void StatLog::Set(u8 r, u8 g, u8 b) {
    mR = r;
    mG = g;
    mB = b;
    mEntries.Clear();
}

void StatLog::Remove(int id) {
    for (int i = 0; i < mEntries.Count(); i++) {
        IdEntry& e = mEntries[i];
        if (e.mId == id) {
            mEntries.RemoveAt(i);
            return;
        }
    }
}

void StatLog::Write(mpsStream* stream) {
    stream->WriteS8(mFlag);
    stream->WriteU8(mR);
    stream->WriteU8(mG);
    stream->WriteU8(mB);
    int i;
    for (i = 0; i < mEntries.Count(); i++) {
        stream->WriteData(&mEntries.At(i), 8);
    }
    IdEntry empty;
    for (u32 j = mEntries.Count(); j < 35; j++) {
        stream->WriteData(&empty, 8);
    }
}

void StatLog::Read(mpsStream* stream) {
    stream->ReadS8(&mFlag);
    stream->ReadU8(&mR);
    stream->ReadU8(&mG);
    stream->ReadU8(&mB);
    mEntries.Clear();
    IdEntry entry;
    for (u32 i = 0; i < 35; i++) {
        fn_800187B8(stream, &entry, 8);
        if (entry.mId != -1 && !mEntries.IsFull()) {
            mEntries.PushBack(entry);
        }
    }
}
