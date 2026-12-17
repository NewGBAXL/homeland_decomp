// m2c draft (build/scratch/tfhconv.py)
#include "types.h"
#include "game/common.h"
#include "game/main/CellArray.h"
#include "game/main/TFHNode.h"
#include "game/main/TFHSubstNode.h"
#include "game/main/TFHFCurve.h"
#include "game/main/DataStream.h"
#include "game/main/SerLoader.h"
// SDK declarations (dolphin/gx, dolphin/mtx; enums as int)
typedef unsigned long size_t;
typedef Vec Point3d;
typedef f32 Mtx44[4][4];
typedef f32 (*Mtx44Ptr)[4];
typedef struct { f32 x, y, z, w; } Quaternion;
typedef struct { u8 r, g, b, a; } GXColor;
typedef u8 GXBool;
enum {
    GX_PERSPECTIVE,
    GX_ORTHOGRAPHIC,
};
enum {
    GX_NEVER,
    GX_LESS,
    GX_EQUAL,
    GX_LEQUAL,
    GX_GREATER,
    GX_NEQUAL,
    GX_GEQUAL,
    GX_ALWAYS,
};
enum {
    GX_AOP_AND,
    GX_AOP_OR,
    GX_AOP_XOR,
    GX_AOP_XNOR,
    GX_MAX_ALPHAOP,
};
enum {
    GX_QUADS = 0x80,
    GX_TRIANGLES = 0x90,
    GX_TRIANGLESTRIP = 0x98,
    GX_TRIANGLEFAN = 0xA0,
    GX_LINES = 0xA8,
    GX_LINESTRIP = 0xB0,
    GX_POINTS = 0xB8,
};
enum {
    GX_VTXFMT0,
    GX_VTXFMT1,
    GX_VTXFMT2,
    GX_VTXFMT3,
    GX_VTXFMT4,
    GX_VTXFMT5,
    GX_VTXFMT6,
    GX_VTXFMT7,
    GX_MAX_VTXFMT,
};
enum {
    GX_TF_I4 = 0x0,
    GX_TF_I8 = 0x1,
    GX_TF_IA4 = 0x2,
    GX_TF_IA8 = 0x3,
    GX_TF_RGB565 = 0x4,
    GX_TF_RGB5A3 = 0x5,
    GX_TF_RGBA8 = 0x6,
    GX_TF_CMPR = 0xE,
    GX_CTF_R4 = 0x0 | 0x20,
    GX_CTF_RA4 = 0x2 | 0x20,
    GX_CTF_RA8 = 0x3 | 0x20,
    GX_CTF_YUVA8 = 0x6 | 0x20,
    GX_CTF_A8 = 0x7 | 0x20,
    GX_CTF_R8 = 0x8 | 0x20,
    GX_CTF_G8 = 0x9 | 0x20,
    GX_CTF_B8 = 0xA | 0x20,
    GX_CTF_RG8 = 0xB | 0x20,
    GX_CTF_GB8 = 0xC | 0x20,
    GX_TF_Z8 = 0x1 | 0x10,
    GX_TF_Z16 = 0x3 | 0x10,
    GX_TF_Z24X8 = 0x6 | 0x10,
    GX_CTF_Z4 = 0x0 | 0x10 | 0x20,
    GX_CTF_Z8M = 0x9 | 0x10 | 0x20,
    GX_CTF_Z8L = 0xA | 0x10 | 0x20,
    GX_CTF_Z16L = 0xC | 0x10 | 0x20,
    GX_TF_A8 = GX_CTF_A8,
};
enum {
    GX_CLAMP,
    GX_REPEAT,
    GX_MIRROR,
    GX_MAX_TEXWRAPMODE,
};
enum {
    GX_NEAR,
    GX_LINEAR,
    GX_NEAR_MIP_NEAR,
    GX_LIN_MIP_NEAR,
    GX_NEAR_MIP_LIN,
    GX_LIN_MIP_LIN,
};
enum {
    GX_ANISO_1,
    GX_ANISO_2,
    GX_ANISO_4,
    GX_MAX_ANISOTROPY,
};
enum {
    GX_TEXMAP0,
    GX_TEXMAP1,
    GX_TEXMAP2,
    GX_TEXMAP3,
    GX_TEXMAP4,
    GX_TEXMAP5,
    GX_TEXMAP6,
    GX_TEXMAP7,
    GX_MAX_TEXMAP,
    GX_TEXMAP_NULL = 0xFF,
    GX_TEX_DISABLE = 0x100,
};
enum {
    GX_TEXCOORD0,
    GX_TEXCOORD1,
    GX_TEXCOORD2,
    GX_TEXCOORD3,
    GX_TEXCOORD4,
    GX_TEXCOORD5,
    GX_TEXCOORD6,
    GX_TEXCOORD7,
    GX_MAX_TEXCOORD,
    GX_TEXCOORD_NULL = 0xFF,
};
enum {
    GX_TEVSTAGE0,
    GX_TEVSTAGE1,
    GX_TEVSTAGE2,
    GX_TEVSTAGE3,
    GX_TEVSTAGE4,
    GX_TEVSTAGE5,
    GX_TEVSTAGE6,
    GX_TEVSTAGE7,
    GX_TEVSTAGE8,
    GX_TEVSTAGE9,
    GX_TEVSTAGE10,
    GX_TEVSTAGE11,
    GX_TEVSTAGE12,
    GX_TEVSTAGE13,
    GX_TEVSTAGE14,
    GX_TEVSTAGE15,
    GX_MAX_TEVSTAGE,
};
enum {
    GX_MODULATE,
    GX_DECAL,
    GX_BLEND,
    GX_REPLACE,
    GX_PASSCLR,
};
enum {
    GX_MTX3x4,
    GX_MTX2x4,
};
enum {
    GX_TG_MTX3x4,
    GX_TG_MTX2x4,
    GX_TG_BUMP0,
    GX_TG_BUMP1,
    GX_TG_BUMP2,
    GX_TG_BUMP3,
    GX_TG_BUMP4,
    GX_TG_BUMP5,
    GX_TG_BUMP6,
    GX_TG_BUMP7,
    GX_TG_SRTG,
};
enum {
    GX_COLOR0,
    GX_COLOR1,
    GX_ALPHA0,
    GX_ALPHA1,
    GX_COLOR0A0,
    GX_COLOR1A1,
    GX_COLOR_ZERO,
    GX_ALPHA_BUMP,
    GX_ALPHA_BUMPN,
    GX_COLOR_NULL = 0xFF,
};
enum {
    GX_TG_POS,
    GX_TG_NRM,
    GX_TG_BINRM,
    GX_TG_TANGENT,
    GX_TG_TEX0,
    GX_TG_TEX1,
    GX_TG_TEX2,
    GX_TG_TEX3,
    GX_TG_TEX4,
    GX_TG_TEX5,
    GX_TG_TEX6,
    GX_TG_TEX7,
    GX_TG_TEXCOORD0,
    GX_TG_TEXCOORD1,
    GX_TG_TEXCOORD2,
    GX_TG_TEXCOORD3,
    GX_TG_TEXCOORD4,
    GX_TG_TEXCOORD5,
    GX_TG_TEXCOORD6,
    GX_TG_COLOR0,
    GX_TG_COLOR1,
};
enum {
    GX_BM_NONE,
    GX_BM_BLEND,
    GX_BM_LOGIC,
    GX_BM_SUBTRACT,
    GX_MAX_BLENDMODE,
};
enum {
    GX_BL_ZERO,
    GX_BL_ONE,
    GX_BL_SRCCLR,
    GX_BL_INVSRCCLR,
    GX_BL_SRCALPHA,
    GX_BL_INVSRCALPHA,
    GX_BL_DSTALPHA,
    GX_BL_INVDSTALPHA,
    GX_BL_DSTCLR = GX_BL_SRCCLR,
    GX_BL_INVDSTCLR = GX_BL_INVSRCCLR,
};
enum {
    GX_LO_CLEAR,
    GX_LO_AND,
    GX_LO_REVAND,
    GX_LO_COPY,
    GX_LO_INVAND,
    GX_LO_NOOP,
    GX_LO_XOR,
    GX_LO_OR,
    GX_LO_NOR,
    GX_LO_EQUIV,
    GX_LO_INV,
    GX_LO_REVOR,
    GX_LO_INVCOPY,
    GX_LO_INVOR,
    GX_LO_NAND,
    GX_LO_SET,
};
enum {
    GX_POS_XY = 0,
    GX_POS_XYZ = 1,
    GX_NRM_XYZ = 0,
    GX_NRM_NBT = 1,
    GX_NRM_NBT3 = 2,
    GX_CLR_RGB = 0,
    GX_CLR_RGBA = 1,
    GX_TEX_S = 0,
    GX_TEX_ST = 1,
};
enum {
    GX_U8 = 0,
    GX_S8 = 1,
    GX_U16 = 2,
    GX_S16 = 3,
    GX_F32 = 4,
    GX_RGB565 = 0,
    GX_RGB8 = 1,
    GX_RGBX8 = 2,
    GX_RGBA4 = 3,
    GX_RGBA6 = 4,
    GX_RGBA8 = 5,
};
enum {
    GX_TEVPREV,
    GX_TEVREG0,
    GX_TEVREG1,
    GX_TEVREG2,
    GX_MAX_TEVREG,
};
enum {
    GX_DF_NONE,
    GX_DF_SIGN,
    GX_DF_CLAMP,
};
enum {
    GX_SRC_REG,
    GX_SRC_VTX,
};
enum {
    GX_AF_SPEC,
    GX_AF_SPOT,
    GX_AF_NONE,
};
enum {
    GX_LIGHT0 = 0x001,
    GX_LIGHT1 = 0x002,
    GX_LIGHT2 = 0x004,
    GX_LIGHT3 = 0x008,
    GX_LIGHT4 = 0x010,
    GX_LIGHT5 = 0x020,
    GX_LIGHT6 = 0x040,
    GX_LIGHT7 = 0x080,
    GX_MAX_LIGHT = 0x100,
    GX_LIGHT_NULL = 0,
};
enum {
    GX_CULL_NONE,
    GX_CULL_FRONT,
    GX_CULL_BACK,
    GX_CULL_ALL
};
enum {
    GX_FOG_NONE = 0,
    GX_FOG_PERSP_LIN = 2,
    GX_FOG_PERSP_EXP = 4,
    GX_FOG_PERSP_EXP2 = 5,
    GX_FOG_PERSP_REVEXP = 6,
    GX_FOG_PERSP_REVEXP2 = 7,
    GX_FOG_ORTHO_LIN = 10,
    GX_FOG_ORTHO_EXP = 12,
    GX_FOG_ORTHO_EXP2 = 13,
    GX_FOG_ORTHO_REVEXP = 14,
    GX_FOG_ORTHO_REVEXP2 = 15,
    GX_FOG_LIN = 2,
    GX_FOG_EXP = 4,
    GX_FOG_EXP2 = 5,
    GX_FOG_REVEXP = 6,
    GX_FOG_REVEXP2 = 7,
};
enum {
    GX_CC_CPREV = 0,
    GX_CC_APREV = 1,
    GX_CC_C0 = 2,
    GX_CC_A0 = 3,
    GX_CC_C1 = 4,
    GX_CC_A1 = 5,
    GX_CC_C2 = 6,
    GX_CC_A2 = 7,
    GX_CC_TEXC = 8,
    GX_CC_TEXA = 9,
    GX_CC_RASC = 10,
    GX_CC_RASA = 11,
    GX_CC_ONE = 12,
    GX_CC_HALF = 13,
    GX_CC_KONST = 14,
    GX_CC_ZERO = 15,
    GX_CC_TEXRRR = 16,
    GX_CC_TEXGGG = 17,
    GX_CC_TEXBBB = 18,
    GX_CC_QUARTER = 14,
};
enum {
    GX_CA_APREV = 0,
    GX_CA_A0 = 1,
    GX_CA_A1 = 2,
    GX_CA_A2 = 3,
    GX_CA_TEXA = 4,
    GX_CA_RASA = 5,
    GX_CA_KONST = 6,
    GX_CA_ZERO = 7,
    GX_CA_ONE = 6,
};
enum {
    GX_TEV_ADD = 0,
    GX_TEV_SUB = 1,
    GX_TEV_COMP_R8_GT = 8,
    GX_TEV_COMP_R8_EQ = 9,
    GX_TEV_COMP_GR16_GT = 10,
    GX_TEV_COMP_GR16_EQ = 11,
    GX_TEV_COMP_BGR24_GT = 12,
    GX_TEV_COMP_BGR24_EQ = 13,
    GX_TEV_COMP_RGB8_GT = 14,
    GX_TEV_COMP_RGB8_EQ = 15,
    GX_TEV_COMP_A8_GT = GX_TEV_COMP_RGB8_GT,
    GX_TEV_COMP_A8_EQ = GX_TEV_COMP_RGB8_EQ
};
enum {
    GX_TB_ZERO,
    GX_TB_ADDHALF,
    GX_TB_SUBHALF,
    GX_MAX_TEVBIAS
};
enum {
    GX_CS_SCALE_1,
    GX_CS_SCALE_2,
    GX_CS_SCALE_4,
    GX_CS_DIVIDE_2,
    GX_MAX_TEVSCALE
};
// The renderer's manager (class name from the RTTI of its module table,
// "TCellArray<TFHManager::ModuleInfo>").
struct TFHManager {
    // A loaded module (8-byte cells of lbl_80461DC8).
    struct ModuleInfo {
        /* 0x0 */ TFHModule* mModule;
        /* 0x4 */ s8 mOwned; // its block was allocated here
    };
};
typedef TFHManager::ModuleInfo TFHResEntry;

// An animation group (main.dol model_group.cpp; placeholder layout).
struct TFHAnimData {
    /* 0x00 */ u8 unk0[0x14];
    /* 0x14 */ f32 mLength;
};
struct TFHAnimState {
    /* 0x00 */ u8 unk0[8];
    /* 0x08 */ TFHAnimData* mAnim;
    /* 0x0C */ u8 unkC[4];
    /* 0x10 */ f32 mTime;
    /* 0x14 */ u8 unk14[4];
    /* 0x18 */ u8 m18; // looping
};
struct TFHAnimGroup {
    /* 0x00 */ TFHModule* mModule;
    /* 0x04 */ TFHAnimState* mState;
    /* 0x08 */ u8 unk8[0x54];
    /* 0x5C */ u32 mSize;
    /* 0x60 */ s8 mOwned;
    /* 0x61 */ s8 mAutoFree; // destroyed when it ends
};

inline void* operator new(unsigned long, void* p) {
    return p;
}

extern "C" u8 lbl_804D73E1; // allocate from the tail of the heap
extern "C" void* fn_800182A8(int heap, u32 size);

// A block from the tail of heap 4.
static inline void* TailAlloc(u32 size) {
    lbl_804D73E1 = 1;
    void* p = fn_800182A8(4, size);
    lbl_804D73E1 = 0;
    return p;
}

// A polygon and a light submitted for the frame.
struct TFHPolyEntry {
    /* 0x0 */ u32 m0;
    /* 0x4 */ TFHSubstNodeTransform* mTransform;
    /* 0x8 */ TFHSubstNodeObjectPolygon* mPolygon;
    /* 0xC */ f32 mDepth; // in view space
};
struct TFHLightEntry {
    /* 0x0 */ TFHSubstNodeObjectLight* mLight;
    /* 0x4 */ TFHSubstNodeTransform* mTransform;
};

// A loader over a block in memory (as client/alone FieldDiscLoader.cpp's).
class SerLoaderLinear : public SerLoaderBuffered {
public:
    SerLoaderLinear(void* data, u32 size) : SerLoaderBuffered(size, 0) {
        mData = (u8*)data;
        mBuffer = (u8*)data;
    }
    virtual ~SerLoaderLinear() {}

    /* 0x14 */ u8* mData;
};

// The camera the renderer draws with (gTFHCamera; placeholder layout).
struct TFHCameraLens {
    /* 0x00 */ u8 unk0[0xC];
    /* 0x0C */ f32 mNear;
    /* 0x10 */ f32 mFar;
};
struct TFHCameraView {
    /* 0x00 */ u8 unk0[0xC];
    /* 0x0C */ TFHCameraLens* mLens;
    /* 0x10 */ u8 unk10[4];
    /* 0x14 */ int mOrtho; // 1: orthographic
};

// A module's source (lbl_8016D418).
struct TFHSource {
    /* 0x0 */ int mKind; // 0 memory segments, 1 disc file, 2 TFH pack entry
    /* 0x4 */ int mArg;
};

extern "C" void* memset(void* dest, int ch, size_t count);

// The renderer's lists: singly linked through a fixed pool of nodes, with
// {list, node} iterators passed by value (placeholder reconstruction). Each
// item type is its own instantiation (their weak node and list destructors
// end the unit).
template <class T, int N>
struct TFHList {
    struct Node {
        Node() { mUsed = 0; }
        ~Node() {
            mUsed = 0;
            mNext = 0;
        }
        /* 0x0 */ Node* mNext;
        /* 0x4 */ s8 mUsed;
        /* 0x8 */ T mItem;
    };
    struct It {
        It() : mList(0), mNode(0) {}
        It(TFHList* list, Node* node) : mList(list), mNode(node) {}
        T operator*() const {
            if (mNode == 0) {
                while (true) {
                }
            }
            return mNode->mItem;
        }
        void Next() {
            if (mNode != 0) {
                mNode = mNode->mNext;
            }
        }
        TFHList* mList;
        Node* mNode;
    };

    TFHList() { Clear(); }
    It Begin() { return It(this, mHead); }
    It End() { return It(this, 0); }
    Node* NewNode() {
        Node* n = mNodes;
        for (int i = N; i > 0; i--, n++) {
            if (!n->mUsed) {
                return n;
            }
        }
        return 0;
    }
    TFHList* Insert(It pos, T item) {
        Node* p = (Node*)pos.mList;
        while (true) {
            if (p->mNext == pos.mNode) {
                Node* n = NewNode();
                if (n == 0) {
                    return 0;
                }
                n->mUsed = 1;
                n->mItem = item;
                n->mNext = p->mNext;
                p->mNext = n;
                return this;
            }
            if (p->mNext == 0) {
                return 0;
            }
            p = p->mNext;
        }
    }
    void Erase(It it) {
        if (it.mList != 0) {
            for (Node* p = (Node*)this; p->mNext != 0; p = p->mNext) {
                if (p->mNext == it.mNode) {
                    p->mNext = it.mNode->mNext;
                    if (it.mNode != 0) {
                        it.mNode->mUsed = 0;
                        it.mNode->mNext = 0;
                    }
                    return;
                }
            }
        }
    }
    u32 Count() {
        u32 n = 0;
        It it = Begin();
        while (it.mNode != 0) {
            it.Next();
            n++;
        }
        return n;
    }
    // The first node holding item (or none).
    It Find(T item) {
        It it = Begin();
        while (it.mNode != 0) {
            if (*it == item) {
                return it;
            }
            it.Next();
        }
        return It(0, 0);
    }
    // Unlinks it's node (false when it is none or not in this list).
    bool Remove(It it) {
        if (it.mList == 0) {
            return false;
        }
        for (Node* p = (Node*)this; p->mNext != 0; p = p->mNext) {
            if (p->mNext == it.mNode) {
                p->mNext = it.mNode->mNext;
                if (it.mNode != 0) {
                    it.mNode->mUsed = 0;
                    it.mNode->mNext = 0;
                }
                return true;
            }
        }
        return false;
    }
    void Clear() {
        mHead = 0;
        memset(mNodes, 0, sizeof(mNodes));
    }
    bool PushBack(T item) { return Insert(End(), item) != 0; }

    /* 0x0 */ Node* mHead;
    /* 0x4 */ Node mNodes[N];
};
typedef TFHList<TFHModelSubstance*, 1000> TFHModelList;
typedef TFHList<TFHAnimGroup*, 1000> TFHAnimList;
typedef TFHList<TFHSubstNode*, 500> TFHNodeList;

// Walks a list: the node is checked before its item is read.
template <class L>
struct TFHIter {
    TFHIter(typename L::Node* n) : mNode(n) {}
    bool IsEnd() const { return mNode == 0; }
    typename L::Node* Get() const {
        if (mNode == 0) {
            while (true) {
            }
        }
        return mNode;
    }
    void Next() {
        if (mNode != 0) {
            mNode = mNode->mNext;
        }
    }
    typename L::Node* mNode;
};

// The module table (lbl_80461DC8) and the lists, defined here.
template <class T>
class TCellArray : public CellArray {
public:
    TCellArray() {}
    ~TCellArray() {}
};
extern TCellArray<TFHResEntry> lbl_80461DC8;
extern TFHModelList lbl_80461DEC; // the model instances to draw
extern TFHAnimList lbl_80464CDC;  // the running animation groups
extern TFHNodeList lbl_80467BCC;  // the nodes to update
extern TFHNodeList lbl_8046934C;  // the nodes queued again

extern "C" {
// --- hand prototypes ---
void fn_800390B0();
void fn_80037E6C();
Vec* fn_80039B68(Vec* p);
struct TFHRenderMode { u32 mTvMode; u16 mFbWidth; u16 mEfbHeight; u16 mXfbHeight; u16 mViXOrigin; u16 mViYOrigin; }; // GXRenderModeObj's head
extern TFHRenderMode lbl_801ACACC; // the render mode
#define FIFO_F32 (*(volatile f32*)0xCC008000) // the GX write-gather pipe
void fn_800398FC();
void fn_80037C14(TFHSubstNode* node, int where);
void fn_80037900(TFHSubstNode* node, int where);
void fn_80039820(s8 on);
extern s8 lbl_804D8248; // the fog is on
extern GXColor lbl_804D8244; // the fog colour
int fn_80039CDC(TFHPolyEntry** a, TFHPolyEntry** b);
int fn_80039CA0(TFHPolyEntry** a, TFHPolyEntry** b);
void fn_80038F34(int file, int b, void* data);
void fn_80038E44(int file, int b, u32* pack, int heap, u8 must);
TFHModule* fn_80038CFC(int file, int b, void* data, int heap, u8 must);
u32 fn_80023394(int file); // the size read
void fn_80037D90(void (TFHSubstNode::*f)());
void fn_80037B40();
bool fn_80037A88(TFHSubstNode* node);
void fn_800376C0();
bool fn_80037494(TFHAnimGroup* g);
int fn_800373BC(TFHAnimGroup* g);
int fn_80037130(void* item);
void fn_800375F4();
void fn_80032794(TFHAnimGroup* g);
void fn_8003A458(void* model);
void fn_8003A4B4(void* model);
u32 fn_800388C8(u8 mask, const Vec* eye, f32 shininess);
u32 fn_8003880C(u8 mask);
void fn_800387AC(const GXColor* color, u8 mask);
GXColor* fn_80038784(u8 mask);
int fn_80038748(TFHSubstNodeTransform* transform, TFHSubstNodeObjectLight* light);
int fn_8003870C(TFHSubstNodeTransform* transform, TFHSubstNodeObjectPolygon* polygon);
extern u32 lbl_804D821C; // how many
extern u32 lbl_804D8218; // the GX lights it loaded
extern u8 lbl_804D8214; // the light mask loaded
extern GXColor lbl_804D81F4; // (no ambient)
extern u32 lbl_804D8208; // their count
extern TFHLightEntry lbl_80486698[8]; // the lights submitted this frame
extern u32 lbl_804D81FC; // their count
extern TFHPolyEntry lbl_8046AAC0[7100]; // the polygons submitted this frame
void GXLoadLightObjIndx(u32 index, u32 light);
SerLoader* fn_80038F68(TFHSource* src, u32 id);
void fn_80038C58();
void fn_80036870();
extern TFHSource lbl_8016D418[]; // the field modules' sources
extern Mtx gTFHViewMtx;
extern u8 lbl_80460C28[]; // the module cells
extern u8 lbl_80170420[]; // a 32x32 RGBA8 texture
extern u32 lbl_801703D0[3]; // the work buffers' word counts
extern char lbl_80170380[]; // "ModuleInfo"?
extern GXColor lbl_804D8210;
extern GXColor lbl_804D820C;
extern void* gTFHCamera;
void fn_8003246C(TFHAnimGroup* g);
void fn_800324D0(TFHAnimGroup* g);
u32 fn_8003758C(TFHModule* m, u32* sizes);
void fn_80037360(TFHAnimGroup* g);
TFHAnimGroup* fn_80037250(u32 id, void* buffer, u32 size, int heap);
TFHAnimGroup* fn_800321D4(TFHAnimGroup* g, TFHModule* m, u32* heap);
void fn_80032258(TFHAnimGroup* g, int flags);
void fn_80032930(u32* sizes, TFHModule* m);
u32 fn_800371E8(TFHModule* m, u32* sizes);
void fn_800370C8(TFHModelSubstance* s);
TFHModelSubstance* fn_80036FB8(u32 id, void* buffer, u32 size, int heap);
void fn_80036F30();
void fn_80036EAC(int heap);
TFHModule* fn_80036B6C(u32 id, DataStream* stream, void* buffer, u32 size, int heap, u8 must);
extern u8 lbl_804D73E1; // allocate from the tail of the heap
void fn_80036E58();
void fn_80036DD4(TFHResEntry* e);
void fn_80036DA8(u32 id);
TFHResEntry* fn_80036D2C(u32 id);
void fn_80036ACC();
extern void* lbl_804D81F8;
extern void* lbl_80486680[3]; // the three work buffers
extern void* lbl_804D8230; // the environment texture's buffer
s32 IndexOf__9CellArrayFPv(CellArray* a, void* p);
u32 GXGetTexBufferSize(u16 width, u16 height, u32 format, u8 mipmap, u8 max_lod);
u8 IsEnd__Q29CellArray8IteratorCFv(CellArray::Iterator* it);
void *memset(void *dest, int ch, size_t count);
void C_MTXLightOrtho(Mtx m, f32 t, f32 b, f32 l, f32 r, f32 scaleS, f32 scaleT, f32 transS, f32 transT);
void C_MTXLookAt(Mtx m, const Point3d* camPos, const Vec* camUp, const Point3d* target);
void C_MTXOrtho(Mtx44 m, f32 t, f32 b, f32 l, f32 r, f32 n, f32 f);
void DCInvalidateRange(void* addr, u32 nBytes);
void DCStoreRange(void* addr, u32 nBytes);
void GXBegin(int type, int vtxfmt, u16 nverts);
void GXCallDisplayList(void* list, u32 nbytes);
void GXClearVtxDesc(void);
void GXCopyTex(void* dest, GXBool clear);
void GXInvalidateTexAll(void);
void GXLoadNrmMtxImm(const f32 mtx[3][4], u32 id);
void GXLoadPosMtxImm(const f32 mtx[3][4], u32 id);
void GXLoadTexMtxImm(const f32 mtx[][4], u32 id, int type);
void GXPixModeSync(void);
void GXSetAlphaCompare(int comp0, u8 ref0, int op, int comp1, u8 ref1);
void GXSetArray(int attr, void* base_ptr, u8 stride);
void GXSetBlendMode(int type, int src_factor, int dst_factor, int op);
void GXSetChanCtrl(int chan, GXBool enable, int amb_src, int mat_src, u32 light_mask, int diff_fn, int attn_fn);
void GXSetChanMatColor(int chan, GXColor mat_color);
void GXSetCullMode(int mode);
void GXSetCurrentMtx(u32 id);
void GXSetFog(int type, f32 startz, f32 endz, f32 nearz, f32 farz, GXColor color);
void GXSetNumChans(u8 nChans);
void GXSetNumTevStages(u8 nStages);
void GXSetNumTexGens(u8 nTexGens);
void GXSetProjection(const f32 mtx[4][4], int type);
void GXSetScissor(u32 left, u32 top, u32 wd, u32 ht);
void GXSetTevAlphaIn(int stage, int a, int b, int c, int d);
void GXSetTevAlphaOp(int stage, int op, int bias, int scale, GXBool clamp, int out_reg);
void GXSetTevColorIn(int stage, int a, int b, int c, int d);
void GXSetTevColorOp(int stage, int op, int bias, int scale, GXBool clamp, int out_reg);
void GXSetTevOp(int id, int mode);
void GXSetTevOrder(int stage, int coord, int map, int color);
void GXSetTexCoordGen2(int dst_coord, int func, int src_param, u32 mtx, GXBool normalize, u32 pt_texmtx);
void GXSetTexCopyDst(u16 wd, u16 ht, int fmt, GXBool mipmap);
void GXSetTexCopySrc(u16 left, u16 top, u16 wd, u16 ht);
void GXSetViewport(f32 left, f32 top, f32 wd, f32 ht, f32 nearz, f32 farz);
void GXSetVtxAttrFmt(int vtxfmt, int attr, int cnt, int type, u8 frac);
void GXSetVtxDesc(int attr, int type);
void GXSetZCompLoc(GXBool before_tex);
void GXSetZMode(GXBool compare_enable, int func, GXBool update_enable);
void Init__9CellArrayFPvlli(CellArray* a, void* mem, s32 cellSize, s32 count, s32 arg);
void Next__Q29CellArray8IteratorFv(CellArray::Iterator* it);
void PSMTX44MultVec(const Mtx44 m, const Vec* src, Vec* dst);
void PSMTXMultVec(const Mtx m, const Vec* src, Vec* dst);
void PSMTXMultVecSR(const Mtx m, const Vec* src, Vec* dst);
void PSMTXRotRad(Mtx m, char axis, f32 rad);
void PSMTXScale(Mtx m, f32 xS, f32 yS, f32 zS);
void PSMTXTrans(Mtx m, f32 xT, f32 yT, f32 zT);
void PSMTXTranspose(const Mtx src, Mtx xPose);
void fn_80018378(void* p);
void* fn_800182A8(int heap, u32 size);
void* memset(void* dst, int c, u32 n);
void** Alloc__9CellArrayFUl(CellArray* a, u32 size);
void** Get__Q29CellArray8IteratorCFv(CellArray::Iterator* it);
}

struct _struct_lbl_8046AAC0_0x10 {
    /* 0x00 */ f32 (*unk0)[4];                      /* inferred */
    /* 0x04 */ s32 unk4;                            /* inferred */
    /* 0x08 */ void *unk8;                          /* inferred */
    /* 0x0C */ f32 unkC;                            /* inferred */
};                                                  /* size = 0x10 */
struct _struct_lbl_80486698_0x8 {
    /* 0x0 */ char pad0[4];
    /* 0x4 */ s32 unk4;                             /* inferred */
};                                                  /* size = 0x8 */
extern "C" {
extern s32 __vt__12SerLoaderMem;
extern s32 __vt__17SerLoaderBuffered;
extern s32 __vt__7TFHBase;
extern s32 __vt__9SerLoader;
extern s32 __vt__9TFHModule;
extern s32 gTFHMaterial;
extern int gTFHProjection;
extern s32 lbl_804D81D8;
extern s32 lbl_804D81E0;
extern s32 lbl_804D81E4;
extern s32 lbl_804D81E8;
extern s32 lbl_804D81EC;
extern s32 lbl_804D81F0;
extern u32 lbl_804D8200;
extern s32 lbl_804D8228;
extern int lbl_804D822C;
extern u32 lbl_804D8234;
extern int lbl_804D8238;
extern f32 lbl_804D823C;
extern f32 lbl_804D8240;
extern f32 lbl_804D824C;
extern s32 lbl_804DA778;
extern s32 lbl_804DA77C;
extern Vec lbl_801703DC; // the shadow light's position
extern Vec lbl_801703AC[3]; // the shadow camera: eye, up, target
extern s32 lbl_80170400[]; // a 0x20-byte display list
extern s32 lbl_80171470;
extern s32 lbl_801714F0;
static Vec sZeroVecs[3]; // after VEC3_ZERO (section offsets 0xC, 0x18, 0x24)
#define TFH_ZERO_VEC(off) (sZeroVecs[(off) / 0xC - 1])
extern u32 lbl_8048668C[3]; // the work buffers' counts
extern GXLightObj lbl_804866D8[8]; // the lights' GX objects
extern f32 gTFHProjMtx[0x10];
extern f32 gTFHEnvTexMtx[0xC];
extern Point3d lbl_80486978;
extern Point3d lbl_80486984;
extern Point3d lbl_80486990;
extern Point3d lbl_8048699C;
extern GXTexObj gTFHEnvTexObj;
extern GXTexObj lbl_804869C8;
extern GXColor lbl_804D6238; // the shadow texture's clear colour
extern GXColor lbl_804D623C; // the shadow colour
extern s32 lbl_804D9B68;
s32 Apply__24TFHSubstNodeObjectCameraFv(void *);
s32 CalcSize__9TFHModuleFPUlP10DataStream(s32 *, s32 *);
f32 (*CalcViewMatrices__21TFHSubstNodeTransformFv(s32))[4];
s32 Draw__25TFHSubstNodeObjectPolygonFi(s32, u32);
u8 IsInPass__25TFHSubstNodeObjectPolygonFi(void *, u32);
s32 Load__9TFHModuleFP10DataStreamPUl(void *, s32 *, void **);
s32 Release__9CellArrayFv(CellArray *);
s32 Seek__17SerLoaderBufferedFii(s32 *, s32, s32);
s32 __construct_array(s32 **, void (*)(void *), void *(*)(void *, s16), s32, s32);
void *__ct__13SerLoaderDiskFiUli(s32 *, s32, s32);
s32 __ct__17SerLoaderBufferedFUlUl(s32 *, s32, s32, u8, u8, u8);
void *__ct__17TFHModelSubstanceFP9TFHModulePUl(void *, void **);
void *__ct__20SerLoaderPackTfhFileFiUlUl(s32 *, s32, s32);
s32 __ct__5ColorFUcUcUcUc(s32 *, s32, s32, s32, s32);
s32 __ct__9CellArrayFv(void *, s32 *, s32 *);
s32 __ct__Q29CellArray8IteratorFP9CellArray(CellArray::Iterator *, CellArray *);
s32 __destroy_arr(s32, void *(*)(void *, s16), s32, s32);
s32 __dl__FPv(void *);
s32 __dt__9CellArrayFv(s32, s32 *);
s32 __ptmf_scall(s32 *);
s32 __register_global_object(s32 **, void *(*)(void *, s16), s32 *);
u8 fn_80018224(void *, s32);
s32 fn_8002FF78();
s32 fn_800300A0();
void fn_8003AA7C(u32* size, TFHModule* module);
void qsort(void* base, u32 count, u32 size, int (*cmp)(const void*, const void*));
double tan(double x);
double fabs(double x);
void PSMTXConcat(const Mtx a, const Mtx b, Mtx ab);
s32 LoadSpecular__23TFHSubstNodeObjectLightFP21TFHSubstNodeTransformfUlPC3Vec(void);
void fn_800389A0(s32 arg0, s8 arg1, u8 arg2);
void fn_800397FC(int arg0);
void fn_800398CC(f32 farg0);
// Sets the renderer up: the module table, the lists, the work buffers, the
// view matrix, the colours and the two textures.
void fn_80036870() {
    lbl_80461DC8.Init(lbl_80460C28, 8, 500, (int)lbl_80170380);
    lbl_80461DEC.Clear();
    lbl_80464CDC.Clear();
    lbl_80467BCC.Clear();
    lbl_8046934C.Clear();
    for (u32 i = 0; i < 3; i++) {
        lbl_80486680[i] = fn_800182A8(2, lbl_801703D0[i] * 4);
        if (lbl_80486680[i] == 0) {
            while (true) {
            }
        }
    }
    gTFHCamera = 0;
    PSMTXIdentity(gTFHViewMtx);
    GXColor c = {0x40, 0x40, 0x40, 0xFF};
    lbl_804D820C = c;
    lbl_804D8210 = c;
    lbl_804D8234 = GXGetTexBufferSize(180, 180, 1, 0, 0);
    lbl_804D8230 = fn_800182A8(2, lbl_804D8234);
    if (lbl_804D8230 == 0) {
        while (true) {
        }
    }
    GXInitTexObj(&gTFHEnvTexObj, lbl_804D8230, 180, 180, 1, 0, 0, 0);
    GXInitTexObjLOD(&gTFHEnvTexObj, 1, 1, 1.0f, 1.0f, 0.0f, 0, 0, 0);
    GXInitTexObj(&lbl_804869C8, lbl_80170420, 32, 32, 6, 0, 0, 0);
    GXInitTexObjLOD(&lbl_804869C8, 1, 1, 1.0f, 1.0f, 0.0f, 0, 0, 0);
    lbl_804D8238 = 0;
    lbl_804D824C = 0.0f;
    lbl_804D822C = 0;
    fn_80038C58();
}
void fn_80036ACC() {
    fn_80036E58();
    if (lbl_804D8230 != 0) {
        fn_80018378(lbl_804D8230);
        lbl_804D8230 = 0;
    }
    for (u32 i = 0; i < 3; i++) {
        if (lbl_80486680[i] != 0) {
            fn_80018378(lbl_80486680[i]);
            lbl_80486680[i] = 0;
        }
    }
    lbl_80461DC8.Release();
    if (lbl_804D81F8 != 0) {
        lbl_804D81F8 = 0;
    }
}
// Loads a module from a stream (once: a loaded one is returned), into the
// given buffer or a block of heap. Hangs if must and nothing was loaded.
TFHModule* fn_80036B6C(u32 id, DataStream* stream, void* buffer, u32 size, int heap, u8 must) {
    if (stream == 0) {
        while (true) {
        }
    }
    TFHResEntry* e = fn_80036D2C(id);
    if (e != 0) {
        return e->mModule;
    }
    u32 sizes[2];
    sizes[0] = 0x14;
    sizes[1] = 0;
    TFHModule::CalcSize(sizes, stream);
    sizes[0] = (sizes[0] + 0x1F) & ~0x1F;
    stream->Seek(0, 1);
    u32 total = sizes[0] + sizes[1];
    u32 mem[2];
    u8 owned;
    if (buffer == 0) {
        lbl_804D73E1 = 1;
        u8* p = (u8*)fn_800182A8(heap, total);
        mem[0] = (u32)p;
        owned = 1;
        lbl_804D73E1 = 0;
        mem[1] = (u32)(p + sizes[0]);
    } else {
        if (total > size) {
            while (true) {
            }
        }
        mem[0] = (u32)buffer;
        owned = 0;
        mem[1] = (u32)buffer + sizes[0];
    }
    if (mem[0] != 0) {
        e = (TFHResEntry*)lbl_80461DC8.Alloc(8);
        if (e == 0) {
            while (true) {
            }
        }
        e->mModule = new (mem) TFHModule;
        e->mModule->Load(stream, mem);
        e->mModule->mSize = total;
        e->mModule->mId = id;
        e->mOwned = owned;
    }
    if (mem[0] == 0) {
        if (must) {
            while (true) {
            }
        }
        return 0;
    }
    return e->mModule;
}
// The loaded module with this id (the 0x40000000 bit ignored).
TFHResEntry* fn_80036D2C(u32 id) {
    CellArray::Iterator it(&lbl_80461DC8);
    id &= ~0x40000000;
    while (!it.IsEnd()) {
        TFHResEntry* e = (TFHResEntry*)it.Get();
        if (id == (e->mModule->mId & ~0x40000000)) {
            return e;
        }
        it.Next();
    }
    return 0;
}
void fn_80036DA8(u32 id) {
    TFHResEntry* e = fn_80036D2C(id);
    if (e != 0) {
        fn_80036DD4(e);
    }
}
// Unloads a module (freeing its block if it owns it).
void fn_80036DD4(TFHResEntry* e) {
    if (e != 0) {
        e->mModule->~TFHModule();
        if (e->mOwned) {
            fn_80018378(e->mModule);
        }
        ((CellArray*)&lbl_80461DC8)->Free(lbl_80461DC8.IndexOf(e));
    }
}
void fn_80036E58() {
    CellArrayIterator3 it(&lbl_80461DC8);
    while (!it.IsEnd()) {
        fn_80036DD4((TFHResEntry*)it.Get());
        it.Next();
    }
}
// Unloads the modules in a heap.
#pragma push
#pragma opt_loop_invariants off
void fn_80036EAC(int heap) {
    CellArray::Iterator it(&lbl_80461DC8);
    while (!it.IsEnd()) {
        TFHResEntry* e = (TFHResEntry*)it.Get();
        if (fn_80018224(e->mModule, heap)) {
            fn_80036DD4(e);
        }
        it.Next();
    }
}
#pragma pop
// Unloads the modules except ids 0x70000005-0x7000000A (the field's).
void fn_80036F30() {
    CellArray::Iterator it(&lbl_80461DC8);
    while (!it.IsEnd()) {
        TFHResEntry* e = (TFHResEntry*)it.Get();
        u32 id = e->mModule->mId;
        if (id < 0x70000005 || id >= 0x7000000B) {
            fn_80036DD4(e);
        }
        it.Next();
    }
}
// Makes an instance of a loaded module (in the buffer or a block of heap).
TFHModelSubstance* fn_80036FB8(u32 id, void* buffer, u32 size, int heap) {
    TFHResEntry* e = fn_80036D2C(id);
    TFHModule* m = e != 0 ? e->mModule : 0;
    if (m == 0) {
        return 0;
    }
    u32 sizes[2];
    u32 total = fn_800371E8(m, sizes);
    u32 mem[2];
    if (buffer == 0) {
        mem[0] = (u32)fn_800182A8(heap, total);
    } else {
        if (total > size) {
            while (true) {
            }
        }
        mem[0] = (u32)buffer;
    }
    mem[1] = mem[0] + sizes[0];
    TFHModelSubstance* s;
    if (mem[0] != 0) {
        s = new (mem) TFHModelSubstance(m, mem);
        if (s != 0) {
            *(u32*)s->_10 = total;
            if (buffer == 0) {
                s->m14 = 1;
            } else {
                s->m14 = 0;
            }
            if (s->mModule == 0) {
                fn_800370C8(s);
                return 0;
            }
        }
    } else {
        s = 0;
    }
    return s;
}
// Destroys an instance (freeing its block if it owns it).
void fn_800370C8(TFHModelSubstance* s) {
    u8 owned = (s8)s->m14 != 0;
    s->~TFHModelSubstance();
    if (owned) {
        fn_80018378(s);
    }
}
// Adds an instance to the draw list (0, or -1 when the list is full).
// Adds an instance to the draw list (0, or -1 when the list is full).
int fn_80037130(void* item) {
    return lbl_80461DEC.PushBack((TFHModelSubstance*)item) ? 0 : -1;
}
// The bytes an instance of the module needs (sizes: the object's, its data's).
u32 fn_800371E8(TFHModule* m, u32* sizes) {
    u32 local[2];
    if (sizes == 0) {
        sizes = local;
    }
    sizes[0] = 0x24;
    sizes[1] = 0;
    fn_8003AA7C(sizes, m);
    sizes[0] = (sizes[0] + 0x1F) & ~0x1F;
    return sizes[0] + sizes[1];
}
// Makes an animation group of a loaded module (in the buffer or heap).
TFHAnimGroup* fn_80037250(u32 id, void* buffer, u32 size, int heap) {
    TFHResEntry* e = fn_80036D2C(id);
    TFHModule* m = e != 0 ? e->mModule : 0;
    if (m == 0) {
        return 0;
    }
    u32 sizes[2];
    u32 total = fn_8003758C(m, sizes);
    u32 mem[2];
    if (buffer == 0) {
        mem[0] = (u32)fn_800182A8(heap, total);
    } else {
        if (total > size) {
            while (true) {
            }
        }
        mem[0] = (u32)buffer;
    }
    mem[1] = mem[0] + sizes[0];
    TFHAnimGroup* g;
    if (mem[0] != 0) {
        g = (TFHAnimGroup*)mem[0];
        mem[0] += 0x64;
        if (g != 0) {
            g = fn_800321D4(g, m, mem);
        }
        if (g != 0) {
            g->mSize = total;
            if (buffer == 0) {
                g->mOwned = 1;
            } else {
                g->mOwned = 0;
            }
            if (g->mModule == 0) {
                fn_80037360(g);
                return 0;
            }
        }
    } else {
        g = 0;
    }
    return g;
}
// Destroys an animation group (freeing its block if it owns it).
void fn_80037360(TFHAnimGroup* g) {
    u8 owned = g->mOwned != 0;
    fn_80032258(g, -1);
    if (owned) {
        fn_80018378(g);
    }
}
// Starts an animation group (0, or -1 when the list is full).
// Starts an animation group (0, or -1 when the list is full).
int fn_800373BC(TFHAnimGroup* g) {
    if (!lbl_80464CDC.PushBack(g)) {
        return -1;
    }
    fn_8003246C(g);
    return 0;
}
// Stops an animation group (whether it was running).
bool fn_80037494(TFHAnimGroup* g) {
    const TFHAnimList::It& it = lbl_80464CDC.Find(g);
    bool ok = lbl_80464CDC.Remove(it);
    if (ok) {
        fn_800324D0(g);
    }
    return ok;
}
// The bytes an animation group of the module needs.
u32 fn_8003758C(TFHModule* m, u32* sizes) {
    u32 local[2];
    if (sizes == 0) {
        sizes = local;
    }
    sizes[0] = 0x64;
    sizes[1] = 0;
    fn_80032930(sizes, m);
    sizes[0] = (sizes[0] + 0x1F) & ~0x1F;
    return sizes[0] + sizes[1];
}
// Updates the running animation groups (destroying the finished auto ones).
void fn_800375F4() {
    TFHIter<TFHAnimList> it(lbl_80464CDC.mHead);
    while (!it.IsEnd()) {
        TFHAnimGroup* g = it.Get()->mItem;
        it.Next();
        if (g->mAutoFree) {
            u8 done = 0;
            TFHAnimState* a = g->mState;
            if (a->m18 == 0 && a->mTime >= a->mAnim->mLength) {
                done = 1;
            }
            if (done) {
                fn_80037360(g);
            }
        }
    }
    TFHIter<TFHAnimList> it2(lbl_80464CDC.mHead);
    while (!it2.IsEnd()) {
        fn_80032794(it2.Get()->mItem);
        it2.Next();
    }
}
// Prepares the frame's drawing: updates the models, then lets them submit
// their polygons and lights (models added while submitting go round again).
// Prepares the frame's drawing: updates the models, then lets them submit
// their polygons and lights (nodes queued while submitting go round again).
void fn_800376C0() {
    if (gTFHCamera == 0) {
        return;
    }
    lbl_804D8208 = 0;
    lbl_804D81FC = 0;
    TFHIter<TFHModelList> it(lbl_80461DEC.mHead);
    while (!it.IsEnd()) {
        fn_8003A458(it.Get()->mItem);
        it.Next();
    }
    lbl_80467BCC.Clear();
    lbl_8046934C.Clear();
    TFHIter<TFHModelList> it2(lbl_80461DEC.mHead);
    while (!it2.IsEnd()) {
        fn_8003A4B4(it2.Get()->mItem);
        fn_80037B40();
        it2.Next();
    }
    u32 n;
    while ((n = lbl_8046934C.Count()) != 0) {
        for (u32 i = 0; i < n; i++) {
            lbl_80467BCC.Insert(lbl_80467BCC.End(), *lbl_8046934C.Begin());
            lbl_8046934C.Erase(lbl_8046934C.Begin());
        }
        fn_80037B40();
    }
}
// Queues a node to update (0: first, 1: last), unless it is hidden.
void fn_80037900(TFHSubstNode* node, int where) {
    if (!(((u8*)node)[4] & 2)) {
        TFHNodeList* r = 0;
        switch (where) {
        case 0:
            r = lbl_80467BCC.Insert(lbl_80467BCC.Begin(), node);
            break;
        case 1:
            r = lbl_80467BCC.Insert(lbl_80467BCC.End(), node);
            break;
        }
        if (r == 0) {
            while (true) {
            }
        }
    }
}
// Queues a node to submit again (false when the queue is full).
// Queues a node to submit again (false when the queue is full).
bool fn_80037A88(TFHSubstNode* node) {
    return lbl_8046934C.PushBack(node);
}
// Updates the queued nodes, emptying the queue.
// Updates the queued nodes, emptying the queue.
void fn_80037B40() {
    TFHNodeList::It b;
    while ((b = lbl_80467BCC.Begin()).mNode != 0) {
        lbl_80467BCC.Erase(b);
        (*b)->Update();
    }
}
// Queues a node to update (0: first, 1: last).
void fn_80037C14(TFHSubstNode* node, int where) {
    TFHNodeList* r = 0;
    switch (where) {
    case 0:
        r = lbl_80467BCC.Insert(lbl_80467BCC.Begin(), node);
        break;
    case 1:
        r = lbl_80467BCC.Insert(lbl_80467BCC.End(), node);
        break;
    }
    if (r == 0) {
        while (true) {
        }
    }
}
// Calls a method on each queued node, emptying the queue.
// Calls a method on each queued node, emptying the queue.
void fn_80037D90(void (TFHSubstNode::*f)()) {
    TFHNodeList::It b;
    while ((b = lbl_80467BCC.Begin()).mNode != 0) {
        lbl_80467BCC.Erase(b);
        ((*b)->*f)();
    }
}
// The distance of b from the plane through a with normal n (as a - b).
static inline f32 TFHPlaneDist(const Vec& n, const Vec& a, const Vec& b) {
    return n.x * (a.x - b.x) + n.y * (a.y - b.y) + n.z * (a.z - b.z);
}
// Draws the frame: applies the camera, builds the view frustum's side
// planes, culls the submitted polygons against the frustum (sphere of the
// polygon's radius around its origin), sorts each pass's survivors, loads
// the submitted lights and draws the three passes, then the fade.
// Flips t (t = 1 - t) for the texture matrix (lbl_800F4DE0, the first
// object in the unit's .rodata).
static const Mtx sFlipMtx = {
    {1.0f, 0.0f, 0.0f, 0.0f},
    {0.0f, -1.0f, 0.0f, 1.0f},
    {0.0f, 0.0f, 1.0f, 0.0f},
};
#pragma push
#pragma opt_loop_invariants off
void fn_80037E6C() {
    if (gTFHCamera == 0) {
        return;
    }
    TFHSubstNodeObjectCamera* cam;
    gTFHMaterial = 0;
    for (u32 i = 0; i < 3; i++) {
        lbl_8048668C[i] = 0;
    }
    GXLoadTexMtxImm(sFlipMtx, 0x39, GX_MTX3x4);
    ((TFHSubstNodeObjectCamera*)gTFHCamera)->Apply();
    cam = (TFHSubstNodeObjectCamera*)gTFHCamera;
    f32 aspect = (f32)lbl_801ACACC.mFbWidth / (f32)lbl_801ACACC.mEfbHeight;
    f32 nearZ = -cam->mNode->mNear;
    f32 halfH = ((TFHSubstNodeObjectCamera*)gTFHCamera)->mNode->mNear * (f32)tan(cam->mFov / 2.0f);
    f32 halfW = halfH * aspect;
    Vec a;
    Vec b;
    b.y = 0.0f;
    b.z = 0.0f;
    a.z = nearZ;
    a.y = halfH;
    a.x = -halfW;
    b.x = -halfW - halfW;
    PSVECCrossProduct(&a, &b, &lbl_80486978);
    a.x = halfW;
    a.y = halfH;
    a.z = nearZ;
    b.x = 0.0f;
    b.y = halfH + halfH;
    b.z = 0.0f;
    PSVECCrossProduct(&a, &b, &lbl_80486990);
    lbl_80486984.x = lbl_80486978.x;
    lbl_80486984.y = -lbl_80486978.y;
    lbl_80486984.z = lbl_80486978.z;
    lbl_8048699C.x = -lbl_80486990.x;
    lbl_8048699C.y = lbl_80486990.y;
    lbl_8048699C.z = lbl_80486990.z;
    TFHPolyEntry* e = lbl_8046AAC0;
    for (u32 i = 0; i < lbl_804D81FC; i++, e++) {
        MtxPtr m = e->mTransform->CalcViewMatrices();
        u8 culled = 1;
        Mtx t;
        PSMTXTranspose(m, t);
        f32 r = *(f32*)((u8*)e->mPolygon->mNode + 0x50);
        Vec c = {0.0f, 0.0f, 0.0f};
        Vec axis = {0.0f, 0.0f, 1.0f};
        PSMTXMultVecSR(t, &axis, &axis);
        Vec np = {0.0f, 0.0f, 0.0f};
        np.z = -((TFHSubstNodeObjectCamera*)gTFHCamera)->mNode->mNear;
        MtxPtr inv = (MtxPtr)((u8*)m + 0x30);
        PSMTXMultVec(inv, &np, &np);
        if (PSVECMag(&axis) != 0.0f) {
            Vec n;
            PSVECNormalize(&axis, &n);
            if (TFHPlaneDist(n, c, np) < r) {
                Vec fp = {0.0f, 0.0f, 0.0f};
                fp.z = -((TFHSubstNodeObjectCamera*)gTFHCamera)->mNode->mFar;
                PSMTXMultVec(inv, &fp, &fp);
                Vec n2;
                PSVECNormalize(&axis, &n2);
                if (TFHPlaneDist(n2, c, fp) > -r) {
                    if (gTFHProjection == 1) {
                        culled = 0;
                    } else {
                        Vec cv;
                        Vec pn;
                        PSMTXMultVec(inv, &c, &cv);
                        PSMTXMultVecSR(t, &lbl_80486990, &pn);
                        if (PSVECMag(&pn) != 0.0f) {
                            Vec n3;
                            PSVECNormalize(&pn, &n3);
                            if (TFHPlaneDist(n3, c, cv) < r) {
                                PSMTXMultVecSR(t, &lbl_8048699C, &pn);
                                if (PSVECMag(&pn) != 0.0f) {
                                    Vec n4;
                                    PSVECNormalize(&pn, &n4);
                                    if (TFHPlaneDist(n4, c, cv) < r) {
                                        PSMTXMultVecSR(t, &lbl_80486978, &pn);
                                        if (PSVECMag(&pn) != 0.0f) {
                                            Vec n5;
                                            PSVECNormalize(&pn, &n5);
                                            if (TFHPlaneDist(n5, c, cv) < r) {
                                                PSMTXMultVecSR(t, &lbl_80486984, &pn);
                                                if (PSVECMag(&pn) != 0.0f) {
                                                    Vec n6;
                                                    PSVECNormalize(&pn, &n6);
                                                    if (TFHPlaneDist(n6, c, cv) < r) {
                                                        culled = 0;
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        if (!culled) {
            e->m0 = (u32)m;
            e->mDepth = ((MtxPtr)e->m0)[2][3];
            for (u32 pass = 0; pass < 3; pass++) {
                if (e->mPolygon->IsInPass(pass)) {
                    u32 n = lbl_8048668C[pass];
                    if (n < lbl_801703D0[pass]) {
                        ((TFHPolyEntry**)lbl_80486680[pass])[n] = e;
                        lbl_8048668C[pass]++;
                    }
                }
            }
        }
    }
    qsort(lbl_80486680[0], lbl_8048668C[0], 4, (int (*)(const void*, const void*))fn_80039CA0);
    qsort(lbl_80486680[1], lbl_8048668C[1], 4, (int (*)(const void*, const void*))fn_80039CDC);
    qsort(lbl_80486680[2], lbl_8048668C[2], 4, (int (*)(const void*, const void*))fn_80039CDC);
    GXSetProjection((const f32(*)[4])gTFHProjMtx, gTFHProjection);
    for (u32 i = 0; i < lbl_804D8208; i++) {
        TFHLightEntry* l = &lbl_80486698[i];
        l->mLight->InitLightObj(&lbl_804866D8[i], l->mTransform);
    }
    DCStoreRange(lbl_804866D8, 0x200);
    GXSetArray(0x18, lbl_804866D8, 0x40);
    lbl_804D8214 = 0;
    lbl_804D8218 = 0;
    lbl_804D8248 = 0;
    GXSetFog(GX_FOG_NONE, 0.0f, 1.0f, 0.1f, 1.0f, lbl_804D8244);
    fn_800389A0(0, 1, 1);
    for (u32 pass = 0; pass < 3; pass++) {
        if (pass == 2 && lbl_8048668C[pass] != 0) {
            fn_8002FF78();
            fn_800300A0();
            GXSetProjection((const f32(*)[4])gTFHProjMtx, gTFHProjection);
            fn_800389A0(0, 1, 1);
        }
        for (u32 i = 0; i < lbl_8048668C[pass]; i++) {
            TFHPolyEntry* p = ((TFHPolyEntry**)lbl_80486680[pass])[i];
            lbl_804D8200 = (u32)(p - lbl_8046AAC0);
            GXSetCurrentMtx(0);
            GXLoadPosMtxImm((MtxPtr)p->m0, 0);
            GXLoadNrmMtxImm((MtxPtr)((u8*)p->m0 + 0x60), 0);
            p->mPolygon->Draw(pass);
        }
    }
    fn_80039820(0);
    fn_800398FC();
    fn_800389A0(1, 0, 1);
}
#pragma pop
// Submits a polygon to draw this frame (-1 when full).
#pragma push
#pragma opt_common_subs off
int fn_8003870C(TFHSubstNodeTransform* transform, TFHSubstNodeObjectPolygon* polygon) {
    if (lbl_804D81FC >= 7100) {
        return -1;
    }
    u32 n = lbl_804D81FC;
    lbl_804D81FC = n + 1;
    lbl_8046AAC0[n].mTransform = transform;
    lbl_8046AAC0[n].mPolygon = polygon;
    return 0;
}
#pragma pop
// Submits a light for this frame (-1 when full).
int fn_80038748(TFHSubstNodeTransform* transform, TFHSubstNodeObjectLight* light) {
    if (lbl_804D8208 >= 8) {
        return -1;
    }
    u32 n = lbl_804D8208;
    lbl_804D8208 = n + 1;
    lbl_80486698[n].mTransform = transform;
    lbl_80486698[n].mLight = light;
    return 0;
}
// The ambient colour of a light mask (bit 0 or 1; else none).
GXColor* fn_80038784(u8 mask) {
    if (mask & 1) {
        return &lbl_804D820C;
    }
    if (!(mask & 2)) {
        return &lbl_804D81F4;
    }
    return &lbl_804D8210;
}
// Sets the ambient colour of light mask bits 0 and 1.
void fn_800387AC(const GXColor* color, u8 mask) {
    if (mask & 1) {
        lbl_804D820C = *color;
    }
    if (mask & 2) {
        lbl_804D8210 = *color;
    }
}
// Loads the lights of a mask into GX (at most four); the GX lights used.
u32 fn_8003880C(u8 mask) {
    if (lbl_804D8214 != mask) {
        lbl_804D8214 = mask;
        u32 bit = 1;
        lbl_804D8218 = 0;
        lbl_804D821C = 0;
        for (u32 i = 0; i < lbl_804D8208; i++) {
            if (lbl_80486698[i].mLight->mKind & lbl_804D8214) {
                GXLoadLightObjIndx(i, bit);
                lbl_804D8218 |= bit;
                lbl_804D821C++;
                if (lbl_804D821C >= 4) {
                    break;
                }
                bit <<= 1;
            }
        }
    }
    return lbl_804D8218;
}
// Loads the specular lights of a mask after the diffuse ones; the GX lights used.
u32 fn_800388C8(u8 mask, const Vec* eye, f32 shininess) {
    u32 used = 0;
    u32 n = 0;
    u32 bit = 1 << lbl_804D821C;
    for (u32 i = 0; i < lbl_804D8208; i++) {
        TFHLightEntry* e = &lbl_80486698[i];
        if (mask & e->mLight->mKind) {
            if (e->mLight->LoadSpecular(e->mTransform, shininess, bit, eye) >= 0) {
                n++;
                used |= bit;
                if (n >= 4) {
                    break;
                }
                bit <<= 1;
            }
        }
    }
    return used;
}
s32 LoadSpecular__23TFHSubstNodeObjectLightFP21TFHSubstNodeTransformfUlPC3Vec(void) {
    return -1;
}
void fn_800389A0(s32 arg0, s8 arg1, u8 arg2) {
    s8 var_r31;

    var_r31 = arg1;
    if ((arg2 != 0) || ((s32) lbl_804D8228 != arg0)) {
        lbl_804D8228 = arg0;
        if ((u32) arg0 <= 7U) {
            switch (arg0) {
            case 0:
                GXSetBlendMode(GX_BM_NONE, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
                GXSetZCompLoc(1U);
                GXSetZMode(1U, GX_LEQUAL, 1U);
                GXSetAlphaCompare(GX_ALWAYS, 0U, GX_AOP_AND, GX_ALWAYS, 0U);
                break;
            case 1:
                GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
                GXSetZCompLoc(1U);
                GXSetZMode(1U, GX_LEQUAL, 0U);
                GXSetAlphaCompare(GX_ALWAYS, 0U, GX_AOP_AND, GX_ALWAYS, 0U);
                break;
            case 2:
                GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ONE, GX_LO_CLEAR);
                GXSetZCompLoc(1U);
                GXSetZMode(1U, GX_LEQUAL, 0U);
                GXSetAlphaCompare(GX_ALWAYS, 0U, GX_AOP_AND, GX_ALWAYS, 0U);
                var_r31 = 0;
                break;
            case 3:
                GXSetBlendMode(GX_BM_SUBTRACT, GX_BL_ONE, GX_BL_ONE, GX_LO_CLEAR);
                GXSetZCompLoc(1U);
                GXSetZMode(1U, GX_LEQUAL, 0U);
                GXSetAlphaCompare(GX_ALWAYS, 0U, GX_AOP_AND, GX_ALWAYS, 0U);
                var_r31 = 0;
                break;
            case 4:
                GXSetBlendMode(GX_BM_NONE, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
                GXSetZCompLoc(0U);
                GXSetZMode(1U, GX_LEQUAL, 1U);
                GXSetAlphaCompare(GX_GEQUAL, 0x80U, GX_AOP_AND, GX_ALWAYS, 0U);
                break;
            case 5:
                GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
                GXSetZCompLoc(1U);
                GXSetZMode(1U, GX_ALWAYS, 1U);
                GXSetAlphaCompare(GX_ALWAYS, 0U, GX_AOP_AND, GX_ALWAYS, 0U);
                var_r31 = 0;
                break;
            case 6:
                GXSetBlendMode(GX_BM_BLEND, GX_BL_INVDSTCLR, GX_BL_INVDSTCLR, GX_LO_CLEAR);
                GXSetZCompLoc(1U);
                GXSetZMode(1U, GX_LEQUAL, 0U);
                GXSetAlphaCompare(GX_ALWAYS, 0U, GX_AOP_AND, GX_ALWAYS, 0U);
                var_r31 = 0;
                break;
            case 7:
                GXSetBlendMode(GX_BM_LOGIC, GX_BL_ZERO, GX_BL_ZERO, lbl_804D822C);
                GXSetZCompLoc(1U);
                GXSetZMode(1U, GX_LEQUAL, 0U);
                GXSetAlphaCompare(GX_ALWAYS, 0U, GX_AOP_AND, GX_ALWAYS, 0U);
                var_r31 = 0;
                break;
            }
        }
        fn_80039820(var_r31);
    }
}
// Loads the six field modules (0x70000005-0x7000000A) from the disc.
void fn_80038C58() {
    for (u32 i = 0; i < 6; i++) {
        u32 id = 0x70000005 + i;
        SerLoader* s = fn_80038F68(&lbl_8016D418[i], id);
        fn_80036B6C(id, (DataStream*)s, 0, 0, 2, 1);
        if (s != 0) {
            delete s;
        }
    }
}
// Loads a module from a file read into memory (frees the file's block).
TFHModule* fn_80038CFC(int file, int b, void* data, int heap, u8 must) {
    SerLoaderLinear loader(data, fn_80023394(file));
    u32 id;
    SerLoader& l = loader;
    l.Read(&id, 4);
    loader.Seek(0, 1);
    TFHModule* m = fn_80036B6C(id, (DataStream*)&loader, 0, 0, heap, must);
    fn_80018378(data);
    return m;
}
// Loads every module of a pack read into memory (a count, then each
// module's offset; a module starts with its big-endian id). Frees the pack.
void fn_80038E44(int file, int b, u32* pack, int heap, u8 must) {
    u32 count = pack[0];
    u32* offsets = pack + 1;
    for (u32 i = 0; i < count; i++) {
        u32 off = offsets[i];
        u8* p = (u8*)pack + off;
        u32 id = (p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3];
        SerLoaderLinear loader(p, offsets[i + 1] - off);
        fn_80036B6C(id, (DataStream*)&loader, 0, 0, heap, must);
    }
    fn_80018378(pack);
}
// Loads a module from a file read into memory (heap 2; it must load).
void fn_80038F34(int file, int b, void* data) {
    if (fn_80038CFC(file, b, data, 2, 1) == 0) {
        while (true) {
        }
    }
}
// A loader over a module's source: memory segments (0), a disc file (1) or
// an entry of a TFH pack file (2). Allocated from the tail of heap 4.
#pragma push
#pragma opt_dead_assignments off
SerLoader* fn_80038F68(TFHSource* src, u32 id) {
    SerLoader* s;
    switch (src->mKind) {
    case 0:
        s = new (TailAlloc(0x18)) SerLoaderMem((SerMemSegment*)src->mArg);
        break;
    case 1:
        s = new (TailAlloc(0x18)) SerLoaderDisk(src->mArg, 0, 4);
        break;
    case 2:
        s = new (TailAlloc(0x1C)) SerLoaderPackTfhFile(src->mArg, id, 0);
        break;
    default:
        while (true) {
        }
    }
    if (s == 0) {
        while (true) {
        }
    }
    return s;
}
#pragma pop
// Renders the shadow texture: clears a 360x360 area, then draws each drawn
// model's blob shadow (a textured quad at its shadow joint, scaled by the
// joint's axes and the model's shadow size, faded by its alpha) seen from
// the light (lbl_801703DC) and copies it into the environment texture.
#pragma push
#pragma peephole off
void fn_800390B0() {
    if (gTFHCamera == 0) {
        return;
    }
    Mtx44 proj;
    Mtx view;
    GXSetScissor(0, 0, 360, 360);
    GXSetViewport(0.0f, 0.0f, 360.0f, 360.0f, 0.0f, 1.0f);
    C_MTXOrtho(proj, 180.0f, -180.0f, -180.0f, 180.0f, 10.0f, 1000.0f);
    C_MTXLookAt(view, &lbl_801703AC[0], &lbl_801703AC[1], &lbl_801703AC[2]);
    GXSetProjection(proj, 1);
    GXLoadPosMtxImm(view, 0);
    GXSetCurrentMtx(0);
    GXSetBlendMode(0, 4, 5, 0);
    GXSetZCompLoc(1);
    GXSetZMode(0, 3, 1);
    GXSetAlphaCompare(7, 0, 0, 7, 0);
    GXSetCullMode(0);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxAttrFmt(0, 9, 0, 4, 0);
    GXSetNumChans(1);
    GXSetNumTevStages(1);
    GXSetNumTexGens(0);
    GXSetTevOrder(0, 0xFF, 0xFF, 4);
    GXSetTevOp(0, 4);
    GXSetChanCtrl(4, 0, 0, 0, 0, 0, 2);
    GXSetChanMatColor(4, lbl_804D6238);
    GXBegin(0x80, 0, 4);
    FIFO_F32 = 0.0f;
    FIFO_F32 = 0.0f;
    FIFO_F32 = 360.0f;
    FIFO_F32 = 0.0f;
    FIFO_F32 = 360.0f;
    FIFO_F32 = 360.0f;
    FIFO_F32 = 0.0f;
    FIFO_F32 = 360.0f;
    GXSetScissor(4, 4, 352, 352);
    f32 depth = 2.0f * (f32)__fabs(-1000.0);
    Mtx light;
    PSMTXRotRad(light, 'x', 1.5707964f);
    light[0][3] = -lbl_801703DC.x;
    light[1][3] = lbl_801703DC.z;
    light[2][3] = -lbl_801703DC.y - depth;
    f32 k = ((TFHSubstNodeObjectCamera*)gTFHCamera)->mDistance / 160.0f;
    f32 t = 30.0f * k;
    f32 r = 50.0f * k;
    f32 b = -t;
    Mtx44 lproj;
    C_MTXOrtho(lproj, r, b, b, t, -1000.0f + depth, 1000.0f + depth);
    C_MTXLightOrtho((MtxPtr)gTFHEnvTexMtx, r, b, b, t, 0.5f, -0.5f, 0.5f, 0.5f);
    PSMTXConcat((MtxPtr)gTFHEnvTexMtx, light, (MtxPtr)gTFHEnvTexMtx);
    GXSetProjection(lproj, 1);
    GXSetCurrentMtx(0);
    GXSetBlendMode(1, 4, 5, 0);
    GXSetNumChans(1);
    GXSetNumTevStages(1);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(0, 1, 4, 0x3C, 0, 0x7D);
    GXLoadTexObj(&lbl_804869C8, 0);
    GXSetTevOrder(0, 0, 0, 4);
    GXSetChanCtrl(4, 0, 0, 0, 0, 0, 2);
    GXSetTevColorOp(0, 0, 0, 0, 1, 0);
    GXSetTevAlphaOp(0, 0, 0, 0, 1, 0);
    GXSetTevColorIn(0, 0xF, 8, 0xA, 0xF);
    GXSetTevAlphaIn(0, 7, 4, 5, 7);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(0xD, 1);
    GXSetVtxAttrFmt(0, 9, 1, 1, 0);
    GXSetVtxAttrFmt(0, 0xD, 1, 1, 0);
    TFHIter<TFHModelList> it(lbl_80461DEC.mHead);
    while (!it.IsEnd()) {
        TFHModelSubstance* s = it.Get()->mItem;
        u32 joint = s->m18;
        f32 size = s->m1C;
        f32 alpha = s->m20;
        if (joint != 0xFFFFFFFF && alpha > 0.0f && size > 0.0f) {
            TFHSubstNode* root = s->mNodes != 0 ? s->mNodes[0] : 0;
            if (((u8*)root)[0x110]) {
                lbl_804D623C.a = 200.0f * alpha;
                GXSetChanMatColor(4, lbl_804D623C);
                if (joint >= s->mCount) {
                    while (true) {
                    }
                }
                TFHSubstNodeTransform* j = (TFHSubstNodeTransform*)s->mNodes[joint];
                f32 x = j->mMtx[0][3];
                f32 y = j->mMtx[1][3];
                f32 z = j->mMtx[2][3];
                Vec ax = TFH_ZERO_VEC(0x24);
                ax.x = j->mMtx[0][0];
                ax.y = j->mMtx[1][0];
                ax.z = j->mMtx[2][0];
                Vec ay = TFH_ZERO_VEC(0x18);
                ay.x = j->mMtx[0][1];
                ay.y = j->mMtx[1][1];
                ay.z = j->mMtx[2][1];
                Vec az = TFH_ZERO_VEC(0xC);
                az.x = j->mMtx[0][2];
                az.y = j->mMtx[1][2];
                az.z = j->mMtx[2][2];
                f32 sx = PSVECMag(&ax);
                f32 sy = PSVECMag(&ay);
                f32 sz = PSVECMag(&az);
                Mtx tr;
                Mtx sc;
                Mtx m;
                PSMTXTrans(tr, x, y, z);
                PSMTXScale(sc, sx * size, sy, sz * size);
                PSMTXConcat(tr, sc, tr);
                PSMTXConcat(light, tr, m);
                GXLoadPosMtxImm(m, 0);
                GXCallDisplayList(lbl_80170400, 0x20);
            }
        }
        it.Next();
    }
    GXSetTexCopySrc(0, 0, 360, 360);
    GXSetTexCopyDst(180, 180, 0x28, 1);
    GXCopyTex(lbl_804D8230, 1);
    GXPixModeSync();
    GXInvalidateTexAll();
    DCInvalidateRange(lbl_804D8230, lbl_804D8234);
    GXSetViewport(0.0f, 0.0f, lbl_801ACACC.mFbWidth, lbl_801ACACC.mEfbHeight, 0.0f, 1.0f);
    GXSetScissor(0, 0, lbl_801ACACC.mFbWidth, lbl_801ACACC.mEfbHeight);
}
#pragma pop
void fn_800397FC(int arg0) {
    if ((arg0 != GX_FOG_NONE) && ((arg0 < 2) || (arg0 > 7))) {
loop_3:
        goto loop_3;
    }
    lbl_804D8238 = arg0;
}
// Turns the fog on (with the camera's near and far) or off.
void fn_80039820(s8 on) {
    if (lbl_804D8238 != 0 && lbl_804D8248 != on) {
        lbl_804D8248 = on;
        if (on) {
            TFHCameraView* cam = (TFHCameraView*)gTFHCamera;
            int type = lbl_804D8238;
            if (cam->mOrtho == 1) {
                type += 8;
            }
            GXSetFog(type, lbl_804D823C, lbl_804D8240, cam->mLens->mNear, cam->mLens->mFar, lbl_804D8244);
        } else {
            GXSetFog(0, 0.0f, 1.0f, 0.1f, 1.0f, lbl_804D8244);
        }
    }
}
// Sets the screen fade (clamped to 0-1).
void fn_800398CC(f32 fade) {
    fade = fade < 1.0f ? fade : 1.0f;
    fade = fade > 0.0f ? fade : 0.0f;
    lbl_804D824C = fade;
}
// Draws the screen fade: the screen inverted toward white by the fade,
// then darkened (two full-screen quads).
void fn_800398FC() {
    if (!(lbl_804D824C <= 0.0f)) {
        fn_8002FF78();
        GXColor white = {0, 0, 0, 0};
        u8 v = 255.0f * lbl_804D824C;
        white.r = v;
        white.g = v;
        white.b = v;
        GXSetBlendMode(GX_BM_BLEND, GX_BL_INVDSTCLR, GX_BL_INVDSTCLR, GX_LO_CLEAR);
        GXSetZCompLoc(1);
        GXSetZMode(1, GX_ALWAYS, 0);
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
        GXSetCullMode(GX_CULL_NONE);
        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetNumChans(1);
        GXSetChanMatColor(GX_COLOR0A0, white);
        GXSetChanCtrl(GX_COLOR0A0, 0, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_NONE, GX_AF_NONE);
        GXSetNumTevStages(1);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
        GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        FIFO_F32 = 0.0f;
        FIFO_F32 = 0.0f;
        FIFO_F32 = 900.0f;
        FIFO_F32 = 640.0f;
        FIFO_F32 = 0.0f;
        FIFO_F32 = 900.0f;
        FIFO_F32 = 640.0f;
        FIFO_F32 = 480.0f;
        FIFO_F32 = 900.0f;
        FIFO_F32 = 0.0f;
        FIFO_F32 = 480.0f;
        FIFO_F32 = 900.0f;
        GXColor black = {0, 0, 0, 0};
        black.a = (u8)(120.0f * lbl_804D824C);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
        GXSetChanMatColor(GX_COLOR0A0, black);
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        FIFO_F32 = 0.0f;
        FIFO_F32 = 0.0f;
        FIFO_F32 = 900.0f;
        FIFO_F32 = 640.0f;
        FIFO_F32 = 0.0f;
        FIFO_F32 = 900.0f;
        FIFO_F32 = 640.0f;
        FIFO_F32 = 480.0f;
        FIFO_F32 = 900.0f;
        FIFO_F32 = 0.0f;
        FIFO_F32 = 480.0f;
        FIFO_F32 = 900.0f;
    }
}
// Projects a world point to the screen (in place).
Vec* fn_80039B68(Vec* p) {
    Vec origin = {0.0f, 0.0f, 0.0f};
    origin.x = (int)(lbl_801ACACC.mViXOrigin - 40);
    origin.y = (int)lbl_801ACACC.mViYOrigin;
    PSMTXMultVec(gTFHViewMtx, p, p);
    PSMTX44MultVec((Mtx44Ptr)gTFHProjMtx, p, p);
    p->x = origin.x + (0.5f + 0.5f * p->x) * lbl_801ACACC.mFbWidth;
    p->y = origin.y + (0.5f + -0.5f * p->y) * lbl_801ACACC.mEfbHeight;
    return p;
}
// Sorts polygons back to front.
int fn_80039CA0(TFHPolyEntry** a, TFHPolyEntry** b) {
    f32 d = (*b)->mDepth - (*a)->mDepth;
    if (d > 0.0f) {
        return 1;
    }
    if (d < 0.0f) {
        return -1;
    }
    return 0;
}
// Sorts polygons by their transform's layer, then front to back.
int fn_80039CDC(TFHPolyEntry** a, TFHPolyEntry** b) {
    TFHPolyEntry* pa = *a;
    TFHPolyEntry* pb = *b;
    int lb = *(int*)((u8*)pb->mTransform + 0x10C);
    int la = *(int*)((u8*)pa->mTransform + 0x10C);
    if (la < lb) {
        return -1;
    }
    if (la > lb) {
        return 1;
    }
    f32 d = pb->mDepth - pa->mDepth;
    if (d > 0.0f) {
        return -1;
    }
    return d < 0.0f;
}
}

// (Defined after the code, which addresses them by symbol; the static
// initializer addresses them from the section base.) The zero Vecs follow
// VEC3_ZERO; the module cells are 500 of 8 bytes plus a byte each.
u8 lbl_80460C28[500 * 9];
TCellArray<TFHResEntry> lbl_80461DC8;
TFHModelList lbl_80461DEC;
TFHAnimList lbl_80464CDC;
TFHNodeList lbl_80467BCC;
TFHNodeList lbl_8046934C;

// Link-all (docs/full_source_build.md): the unit's zero-initialized objects,
// defined after the functions so the code is unchanged; the initialized ones
// are in src/linkall/unk_80036870_data.c.
#ifdef LINK_ALL
TFHPolyEntry lbl_8046AAC0[7100] __attribute__((aligned(32))); // 32-aligned in the original, by placement
#else
TFHPolyEntry lbl_8046AAC0[7100];
#endif
void* lbl_80486680[3];
u32 lbl_8048668C[3];
TFHLightEntry lbl_80486698[8];
GXLightObj lbl_804866D8[8];
f32 gTFHProjMtx[0x10];
Mtx gTFHViewMtx;
f32 gTFHEnvTexMtx[0xC];
Point3d lbl_80486978;
Point3d lbl_80486984;
Point3d lbl_80486990;
Point3d lbl_8048699C;
GXTexObj gTFHEnvTexObj;
GXTexObj lbl_804869C8;
GXColor lbl_804D81F4;
void* lbl_804D81F8;
u32 lbl_804D81FC;
u32 lbl_804D8200;
s32 gTFHMaterial;
u32 lbl_804D8208;
GXColor lbl_804D820C;
GXColor lbl_804D8210;
u8 lbl_804D8214;
u32 lbl_804D8218;
u32 lbl_804D821C;
void* gTFHCamera;
int gTFHProjection;
s32 lbl_804D8228;
int lbl_804D822C;
void* lbl_804D8230;
u32 lbl_804D8234;
int lbl_804D8238;
f32 lbl_804D823C;
f32 lbl_804D8240;
GXColor lbl_804D8244;
s8 lbl_804D8248;
f32 lbl_804D824C;
