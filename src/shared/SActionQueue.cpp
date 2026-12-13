// NONMATCHING: Add/AddFor/IsTurn/Remove 88-98% (scheduling of the node
// stores and the pair's loads); the rest exact.
// The zone's turn queue of actions (SZone::mActions; alone unk_0CA068,
// server unk_03B364): a pool list (game/main/PoolList.inc) of who acts on
// whom, and the queries the action states make of it. Placeholder names.
#include "types.h"
#include "game/common.h"
#include "game/SCreature.h"
#include "game/StateS.h"

#ifdef MODULE_SERVER
#define fn_2_CA55C fn_4_3B804
#define fn_2_CA5B4 fn_4_3B85C
#define fn_2_CA618 fn_4_3B8C0
#endif

// SActionQueue's real shape (SCreature.h's ActionSlotList has its layout).
class ActionPool {
public:
    typedef IdPair T;
    enum { N = ActionSlotList::SLOT_MAX };
    struct Node {
        Node() { mUsed = 0; }
        ~Node() {
            mUsed = 0;
            mNext = 0;
        }

        /* 0x0 */ Node* mNext;
        /* 0x4 */ s8 mUsed;
        /* 0x8 */ T mValue;
    };

    // Trivially copyable: an inlined function taking or returning one by
    // value goes through a stack temporary (Erase(Find(v))). The assignment
    // is user-declared: using an implicit operator= also defers a function
    // to the end of the TU.
    struct Iterator {
        Iterator() : mList(0), mNode(0) {}
        Iterator(ActionPool* list, Node* node) : mList(list), mNode(node) {}
        Iterator& operator=(const Iterator& o) {
            mList = o.mList;
            mNode = o.mNode;
            return *this;
        }

        T& operator*() {
            if (!mNode) {
                while (true) {
                }
            }
            return mNode->mValue;
        }
        void operator++() {
            if (mNode) {
                mNode = mNode->mNext;
            }
        }
        bool IsEnd() const { return mNode == 0; }
        bool IsValid() const { return mList != 0; }
        bool HasNext() const {
            if (mNode && mNode->mNext) {
                return true;
            }
            return false;
        }
        // The same test; Advance's loop materializes this one's result
        // (cntlzw) where IsEnd compiles to a compare.
        bool AtEnd() const {
            if (mNode) {
                return false;
            }
            return true;
        }

        /* 0x0 */ ActionPool* mList;
        /* 0x4 */ Node* mNode;
    };

    ActionPool() { Clear(); }

    void Clear() {
        mHead = 0;
        memset(mNodes, 0, sizeof(mNodes));
    }

    Iterator Begin() { return Iterator(this, mHead); }
    Iterator End() { return Iterator(this, 0); }

    Node* AllocNode() {
        Node* node = mNodes;
        for (int i = 0; i < N; i++, node++) {
            if (!node->mUsed) {
                return node;
            }
        }
        return 0;
    }

    Iterator Insert(Iterator pos, const T& value) {
        Node** p = &mHead;
        while (true) {
            Node* n = *p;
            if (n == pos.mNode) {
                Node* node = AllocNode();
                if (!node) {
                    return Iterator();
                }
                T v;
                v.a = value.a;
                v.b = value.b;
                node->mUsed = 1;
                node->mValue = v;
                node->mNext = *p;
                *p = node;
                return Iterator(this, node);
            }
            if (!n) {
                return Iterator();
            }
            p = &n->mNext;
        }
    }

    bool PushBack(const T& value) {
        Iterator end = End();
        Iterator it = Insert(end, value);
        return it.mList != 0;
    }

    Iterator Find(const T& value) {
        T v;
        v.a = value.a;
        v.b = value.b;
        for (Iterator it = Begin(); !it.IsEnd(); ++it) {
            if (*it == v) {
                return it;
            }
        }
        return Iterator();
    }

    bool Erase(Iterator it) {
        if (!it.mList) {
            return false;
        }
        Node** p = &mHead;
        while (*p) {
            if (*p == it.mNode) {
                *p = it.mNode->mNext;
                if (it.mNode) {
                    it.mNode->mUsed = 0;
                    it.mNode->mNext = 0;
                }
                return true;
            }
            p = &(*p)->mNext;
        }
        return false;
    }

    bool Remove(const T& value) { return Erase(Find(value)); }

    // The position of it (the count for the end, -1 if not in the list).
    u32 IndexOf(Iterator it) {
        u32 i = 0;
        for (Iterator p = Begin(); !p.IsEnd(); ++p, i++) {
            if (it.mNode == p.mNode) {
                return i;
            }
        }
        if (it.mNode == 0) {
            return i;
        }
        return -1;
    }

    // The node index nodes from the front (the end if past it).
    Iterator At(u32 index) {
        Iterator it = Begin();
        while (index != 0 && !it.IsEnd()) {
            index--;
            ++it;
        }
        return it;
    }

    Iterator Advance(Iterator it, s16 n, bool wrap);

    /* 0x0 */ Node* mHead;
    /* 0x4 */ Node mNodes[N];
};


static inline ActionPool* Pool(SActionQueue* q) {
    return (ActionPool*)q;
}

static inline bool Same(const ActionPool::Iterator& a, const ActionPool::Iterator& b) {
    return a.mList == b.mList && a.mNode == b.mNode;
}

static inline const IdPair& PairOf(ActionKey* key) {
    return *(IdPair*)&key->mActorId;
}

const IdPair gNoIdPair = {0xFFFF, 0xFFFF};

// Queues the key's pair last.
void SActionQueue::Add(ActionKey* key) {
    if (!Pool(this)->Insert(Pool(this)->End(), PairOf(key)).IsValid()) {
        while (true) {
        }
    }
}

// Queues the key's pair right after pair.
void SActionQueue::AddFor(ActionKey* key, IdPair* pair) {
    ActionPool::Iterator it = Pool(this)->Find(*pair);
    if (it.AtEnd()) {
        while (true) {
        }
    }
    ++it;
    Pool(this)->Insert(it, PairOf(key));
}

// Whether the key's actor may act now: nothing queued before its pair
// involves it (or, with a target, the target).
u8 SActionQueue::IsTurn(ActionKey* key) {
    ActionPool::Iterator begin = Pool(this)->Begin();
    ActionPool::Iterator self = Pool(this)->Find(PairOf(key));
    *self;
    if (key->mTargetId == 0xFFFF) {
        u16 actor = key->mActorId;
        for (ActionPool::Iterator it = begin; !Same(it, self); ++it) {
            if ((*it).b == actor) {
                return 0;
            }
        }
    } else {
        const u16 actor = key->mActorId;
        for (ActionPool::Iterator it = begin; !Same(it, self); ++it) {
            if ((*it).b == actor || (*it).a == key->mTargetId || (*it).b == key->mTargetId) {
                return 0;
            }
        }
    }
    return 1;
}

// Drops pair from the queue (it must be there).
void SActionQueue::Remove(IdPair* pair) {
    if (!Pool(this)->Remove(*pair)) {
        while (true) {
        }
    }
}

// Whether id has a queued action.
u8 SActionQueue::Has(u16 id) {
    for (ActionPool::Iterator it = Pool(this)->Begin(); !it.IsEnd(); ++it) {
        if ((*it).a == id) {
            return 1;
        }
    }
    return 0;
}

extern "C" {

// The pair queued for id's action (gNoIdPair if none).
const IdPair* fn_2_CA55C(SActionQueue* queue, u16 id) {
    for (ActionPool::Iterator it = Pool(queue)->Begin(); !it.IsEnd(); ++it) {
        if ((*it).a == id) {
            return &*it;
        }
    }
    return &gNoIdPair;
}

// Whether someone other than b has queued an action on a.
u8 fn_2_CA5B4(SActionQueue* queue, u16 a, u16 b) {
    for (ActionPool::Iterator it = Pool(queue)->Begin(); !it.IsEnd(); ++it) {
        if ((*it).a != b && (*it).b == a) {
            return 1;
        }
    }
    return 0;
}

// Whether one of ids has queued an action on id.
u8 fn_2_CA618(SActionQueue* queue, u16 id, int count, const u16* ids) {
    for (ActionPool::Iterator it = Pool(queue)->Begin(); !it.IsEnd(); ++it) {
        if ((*it).b == id) {
            for (int i = 0; i < count; i++) {
                if (ids[i] == (*it).a) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

}
