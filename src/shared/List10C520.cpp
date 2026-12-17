// A pooled linked list of object references with some event data (alone
// unk_10C520, server unk_0635F4): allocated from a cell pool, nodes from a
// node pool (ListIter10CC00.cpp walks them). Also collects players from a
// filtered object range. Unnamed callees go through
// game/ScriptBuiltinCallees.h. Names are placeholders.
#include "types.h"
#include "game/ScriptBuiltinCallees.h"

class CellArray {
public:
    void* Alloc(u32 size);
    int IndexOf(void* p);

    u8 unk0[0x14];
    virtual void V8();
    virtual void VC();
    virtual void V10();
    virtual void Free(int index);
};

struct GameClock {
    int mTicks;
};
extern GameClock gGameClock;

struct WorldObject {
    u8 unk0[4];
    u16 mKind;
};

// A node (Pool10C0D4.cpp; SetUser returns the entry).
struct PoolEntry10C {
    PoolEntry10C* SetUser(void* user);

    /* 0x00 */ WorldObject* mObject;
    /* 0x04 */ u8 unk4[0x24 - 4];
    /* 0x24 */ PoolEntry10C* mNext;
};
typedef PoolEntry10C ListNode10C;
void* PoolAlloc10C(u32 size);
void PoolFree10C(void* p);

class List10C;
class ListIter10C {
public:
    ListIter10C(List10C* list);
    void Next();
    bool IsDone();

    List10C* mList;
    ListNode10C* mCur;
};

class FilteredRange {
public:
    FilteredRange(void* filter, void* table);
    bool IsDone();
    WorldObject* Get();
    void Next();

    void* mFilter;
    void* mRange[3];
};

class List10C {
public:
    static void* operator new(unsigned long size);
    static void operator delete(void* p);
    List10C(void* a, void* b, void* c, int d, u8 e, s16 f, u16 g, u8 h);
    ~List10C();
    int UseA();
    int UseB();
    void SetNext(List10C* next);
    int Tick();
    ListNode10C* Add();
    void Append(ListNode10C* node);
    void Merge(List10C* other);

    /* 0x00 */ int mCount;
    /* 0x04 */ ListNode10C* mHead;
    /* 0x08 */ ListNode10C* mTail;
    /* 0x0C */ void* mA;
    /* 0x10 */ void* mB;
    /* 0x14 */ void* m14;
    /* 0x18 */ void* m18;
    /* 0x1C */ u8 m1C;
    /* 0x20 */ int m20;
    /* 0x24 */ List10C* mNext;
    /* 0x28 */ int mTimer;
    /* 0x2C */ s16 m2C;
    /* 0x2E */ u8 m2E;
    /* 0x30 */ u16 m30;
    /* 0x32 */ u8 m32;
};

void* List10C::operator new(unsigned long size) {
    return ((CellArray*)SBC_108964())->Alloc(size);
}

void List10C::operator delete(void* p) {
    CellArray* pool = (CellArray*)SBC_108964();
    pool->Free(pool->IndexOf(p));
}

List10C::List10C(void* a, void* b, void* c, int d, u8 e, s16 f, u16 g, u8 h) {
    mCount = 0;
    mHead = 0;
    mTail = 0;
    mA = a;
    m14 = b;
    if (h) {
        mB = b;
    } else {
        mB = mA;
    }
    m18 = c;
    m1C = 0;
    m20 = d;
    m2E = e;
    m2C = f;
    m30 = g;
    m32 = h;
    mNext = 0;
    mTimer = 0;
}

List10C::~List10C() {
    ListNode10C* p = mHead;
    while (p != 0) {
        ListNode10C* next = p->mNext;
        PoolFree10C(p);
        p = next;
    }
}

int List10C::UseA() {
    return SBC_1017EC(mA);
}

int List10C::UseB() {
    return SBC_1017EC(mB);
}

void List10C::SetNext(List10C* next) {
    mNext = next;
}

int List10C::Tick() {
    if (mTimer > 0) {
        mTimer -= gGameClock.mTicks;
    }
    if (mTimer < 0) {
        mTimer = 0;
    }
    return mTimer;
}

ListNode10C* List10C::Add() {
    ListNode10C* node = (ListNode10C*)PoolAlloc10C(0x28);
    if (node) {
        node = node->SetUser(this);
    }
    if (node == 0) {
        while (true) {
        }
    }
    Append(node);
    return node;
}

void List10C::Append(ListNode10C* node) {
    if (mHead == 0) {
        mHead = node;
        mTail = node;
    } else {
        mTail->mNext = node;
    }
    mTail = node;
    mTail->mNext = 0;
    mCount++;
}

// FilteredRange10CD50.cpp calls this with the filter as void*.
u8 RangeFilterRejects(void* filter, void* obj) {
    ListIter10C it = ListIter10C((List10C*)filter);
    for (; !it.IsDone(); it.Next()) {
        if (it.mCur->mObject == obj) {
            return 1;
        }
    }
    return 0;
}

u8 ListHasPlayer(List10C* list) {
    ListIter10C it = ListIter10C(list);
    for (; !it.IsDone(); it.Next()) {
        if (it.mCur->mObject->mKind == 0x8011) {
            return 1;
        }
    }
    return 0;
}

void ListObjects(List10C* list, WorldObject** out) {
    int i = 0;
    ListIter10C it = ListIter10C(list);
    for (; !it.IsDone(); it.Next()) {
        out[i++] = it.mCur->mObject;
    }
}

static inline WorldObject* AsPlayer(WorldObject* o) {
    if (o->mKind == 0x8011) {
        return o;
    }
    return 0;
}

void CollectPlayers(void* filter, void* table, WorldObject** out, int* count) {
    FilteredRange range = FilteredRange(filter, table);
    *count = 0;
    for (; !range.IsDone(); range.Next()) {
        WorldObject* p = AsPlayer(range.Get());
        if (p) {
            out[*count] = p;
            (*count)++;
        }
    }
}

void ListObjectIds(List10C* list, u16* out) {
    ListIter10C it = ListIter10C(list);
    int i = 0;
    for (; !it.IsDone(); it.Next()) {
        out[i++] = *(u16*)it.mCur->mObject;
    }
}

void List10C::Merge(List10C* other) {
#ifdef MODULE_SERVER
    ListNode10C* nodes[36];
#else
    ListNode10C* nodes[20];
#endif
    ListIter10C it = ListIter10C(other);
    int n = 0;
    for (; !it.IsDone(); it.Next()) {
        nodes[n++] = it.mCur;
    }
    other->mCount = 0;
    other->mHead = 0;
    other->mTail = 0;
    delete other;
    for (int i = 0; i < n; i++) {
        Append(nodes[i]);
    }
}
