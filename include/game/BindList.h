#ifndef GAME_BINDLIST_H
#define GAME_BINDLIST_H
#include "types.h"

// The creatures binding a player (CPlayer::mBinders; SPlayer+0x558).
// One creature binding a player: its object ID and how it binds (1 near,
// 2 remote). Placeholder names.
struct BindEntry {
    bool operator==(const BindEntry& other) const { return mId == other.mId && mKind == other.mKind; }

    /* 0x0 */ u16 mId;
    /* 0x4 */ int mKind;
};

struct BindList {
    /* 0x00 */ BindEntry mItems[8];
    /* 0x40 */ int mCount;

    // Removes an entry if present.
    void Remove(BindEntry key) {
        int count = mCount;
        int i;
        for (i = 0; i < count; i++) {
            if (mItems[i] == key) {
                break;
            }
        }
        if (i < count) {
            Erase(i);
        }
    }
    // Removes the entry at i.
    void Erase(int i) {
        mCount--;
        for (; i < mCount; i++) {
            BindEntry* d = &mItems[i];
            int n = i + 1;
            d->mId = mItems[n].mId;
            d->mKind = mItems[n].mKind;
        }
    }

    const BindEntry& operator[](int i) const {
        if (i < 0 || i >= mCount) {
            while (true) {
            }
        }
        return mItems[i];
    }
};

// The index of an entry in a binder list (-1 if absent).
static inline int FindBinder(const BindList& list, BindEntry key) {
    for (int i = 0; i < list.mCount; i++) {
        if (list.mItems[i] == key) {
            return i;
        }
    }
    return -1;
}

// A position in a player's binder list; stepping and reading check bounds.
struct BindIter {
    BindIter(BindList* list) : mList(list), mIndex(0) {}
    bool IsEnd() const { return mIndex >= mList->mCount; }
    const BindEntry& operator*() const { return (*mList)[mIndex]; }
    void operator++() {
        if (mIndex >= mList->mCount) {
            while (true) {
            }
        }
        mIndex++;
    }

    BindList* mList;
    int mIndex;
};

// Adds an entry unless present or the list is full.
static inline u8 AddBinder(BindList& list, BindEntry key) {
    if (FindBinder(list, key) >= 0) {
        return 0;
    }
    if (list.mCount < 8) {
        list.mItems[list.mCount++] = key;
        return 1;
    }
    return 0;
}

// The position of an entry (the end if absent).
static inline BindIter FindIter(BindList* list, BindEntry key) {
    BindIter it(list);
    for (; !it.IsEnd(); ++it) {
        BindEntry entry = *it;
        if (entry == key) {
            break;
        }
    }
    return it;
}

// A walk over a binder list that keeps the count it started with.
struct BindCursor {
    BindCursor(const BindList* list) : mList(list), mIndex(0), mCount(list->mCount) {}
    bool IsEnd() const { return mIndex >= mCount; }
    const BindEntry& operator*() const {
        if (mIndex < 0 || mIndex >= mCount) {
            while (true) {
            }
        }
        return mList->mItems[mIndex];
    }
    void operator++() {
        if (mIndex >= mCount) {
            while (true) {
            }
        }
        mIndex++;
    }

    const BindList* mList;
    int mIndex;
    int mCount;
};

#endif
