// The HUD marker (client unk_018F54, alone unk_01A480): a model and its
// animation shown over the creature or place the HUD points at.
// Placeholder names.
#include "types.h"
#ifdef MODULE_ALONE
#include "alone/unk_018F54.h"
#endif

// Unreferenced in this unit; kept as in the original (see HostRodata.h).
static const u32 sRodataMask[2] = {0xEBEBEBE6, 0x10101010};

#include "game/StateCCP.h"
#include "game/common.h"

extern "C" {
ModelSkeleton* fn_80036FB8(u32 id, void* buffer, int size, int align); // loads a model (main.dol)
void* fn_80037250(int id, void* buffer, int size, int align);          // loads an animation
void fn_800322AC(void* anim, ModelSkeleton* model);
void fn_800370C8(ModelSkeleton* model); // frees a model
void fn_80037360(void* anim);           // frees an animation
int fn_80037130(ModelSkeleton* model);  // shows a model
void fn_800373BC(void* anim);           // starts an animation
void fn_80037494(void* anim);           // stops an animation
}

// A model's root transform. Placeholder names.
struct MarkerNode {
    /* 0x00 */ u8 unk0[0x20];
    /* 0x20 */ Vec3 mPos;
    /* 0x2C */ Vec3 mRot;
    /* 0x38 */ Vec3 mScale;
};

static inline MarkerNode* Root(ModelSkeleton* model) {
    return model->mBones ? (MarkerNode*)model->mBones[0] : 0;
}

// An angle brought into [0, 2pi].
static inline f32 Wrap(f32 a) {
    while (a < 0.0f) {
        a += 6.2831855f;
    }
    while (a > 6.2831855f) {
        a -= 6.2831855f;
    }
    return a;
}

// The models drawn (TFHModelSubstance.cpp's list; as in SerLoader.cpp).
template <class T, int N>
struct TFHModelList {
    struct Node {
        Node* mNext;
        u8 mUsed;
        T mValue;
    };
    struct Iterator {
        Iterator() : mList(0), mNode(0) {}
        Iterator(TFHModelList* list, Node* node) : mList(list), mNode(node) {}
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

        TFHModelList* mList;
        Node* mNode;
    };

    Iterator Begin() { return Iterator(this, mHead); }
    Iterator Find(T value) {
        for (Iterator it = Begin(); !it.IsEnd(); ++it) {
            if (*it == value) {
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
    bool Remove(T value) { return Erase(Find(value)); }

    Node* mHead;
    Node mNodes[N];
};
extern TFHModelList<ModelSkeleton*, 1> lbl_80461DEC;

extern "C" HudMarker* fn_3_18F54(HudMarker* m) {
    m->mModel = fn_80036FB8(0xF1, 0, 0, 2);
    m->mAnim = fn_80037250(0xF2, 0, 0, 2);
    if (!m->mModel) {
        while (true) {
        }
    }
    if (!m->mAnim) {
        while (true) {
        }
    }
    MarkerNode* n = Root(m->mModel);
    n->mScale.x = 4.0f;
    n->mScale.y = 4.0f;
    n->mScale.z = 4.0f;
    n = Root(m->mModel);
    n->mRot.x = 1.5707964f;
    n->mRot.y = 0.0f;
    n->mRot.z = 0.0f;
    n->mRot.x = Wrap(n->mRot.x);
    n->mRot.y = Wrap(n->mRot.y);
    n->mRot.z = Wrap(n->mRot.z);
    m->mModel->mShown15 = 1;
    fn_800322AC(m->mAnim, m->mModel);
    ((u8*)((void**)m->mAnim)[1])[0x18] = 1;
    m->mShown = 0;
    return m;
}

extern "C" HudMarker* fn_3_19100(HudMarker* m, s16 flags) {
    if (m) {
        fn_3_19254(m);
        fn_800370C8(m->mModel);
        fn_80037360(m->mAnim);
        if (flags > 0) {
            ::operator delete(m);
        }
    }
    return m;
}

// (The next three are written last first: deferred inlining emits them in
// reverse, and the original has fn_3_19160, fn_3_191C8, fn_3_19254.)
extern "C" void fn_3_19254(HudMarker* m) {
    if (m->mShown) {
        fn_80037494(m->mAnim);
        lbl_80461DEC.Remove(m->mModel);
        m->mShown = 0;
    }
}

extern "C" void fn_3_191C8(HudMarker* m, const Vec3* pos) {
    Vec3 p(pos->x, 4.0f + pos->y, pos->z);
    Root(m->mModel)->mPos = p;
    if (!m->mShown) {
        fn_80037130(m->mModel);
        fn_800373BC(m->mAnim);
        m->mShown = 1;
    }
}

extern "C" void fn_3_19160(HudMarker* m, CCreature* c) {
    if (c) {
        Vec3 head;
        c->mModel->HeadPosition(&head);
        Vec3 at = head;
        fn_3_191C8(m, &at);
    } else {
        fn_3_19254(m);
    }
}
