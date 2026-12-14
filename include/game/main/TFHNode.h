#ifndef GAME_MAIN_TFHNODE_H
#define GAME_MAIN_TFHNODE_H

#include "game/main/TFHFCurve.h"
#include "game/main/TFHGX.h"


// A plain RGBA color (like GXColor). Unlike Color it has no constructors,
// so mwcc copies it as one word.
struct TFHColor {
    u8 r, g, b, a;
};

// TFH scene-graph nodes. Class names come from their RTTI; method and member
// names are guesses. TFHNode's key function is Load (TFHNode.cpp), which
// therefore owns its vtable.
class TFHNode : public TFHBase {
public:
    static void operator delete(void*) {
        while (true) {}
    }

    TFHNode() : mId(0xFFFFFFFF), mType(9) {}
    virtual ~TFHNode() {}
    virtual void Load(DataStream* stream, u32* heap);
    virtual void CalcInstanceSize(u32* heap) = 0;
    // Builds the node's TFHSubstNode in the instance heap (0 on failure).
    virtual void* CreateInstance(u32* heap, TFHModelSubstance* owner) = 0;

    static void CalcSize(u32* size, DataStream* stream);

    /* 0x4 */ u32 mId;
    /* 0x8 */ u8 mType;
};

// A node holding the f-curves that animate one object.
class TFHNodeAnimation : public TFHNode {
public:
    TFHNodeAnimation();
    virtual ~TFHNodeAnimation();
    virtual void Load(DataStream* stream, u32* heap);
    virtual void CalcInstanceSize(u32* heap);
    virtual void* CreateInstance(u32* heap, TFHModelSubstance* owner);

    static void CalcSize(u32* size, DataStream* stream);

    /* 0x0C */ u32 mCurveCount;
    /* 0x10 */ TFHFCurve** mCurves;
    /* 0x14 */ f32 mEndTime; // the latest end time of the curves
};

// Constraint nodes: a TFHNode type 1 whose subclasses reference the object
// they constrain to. It has no key function; the kept copies of its weak
// vtable and Load are in TFHModule.cpp.
class TFHNodeConstraint : public TFHNode {
public:
    TFHNodeConstraint() {
        mType = 1;
    }
    virtual void Load(DataStream* stream, u32* heap) {
        TFHNode::Load(stream, heap);
    }
};

#define TFH_NODE_CONSTRAINT(name)                                         \
    class name : public TFHNodeConstraint {                               \
    public:                                                               \
        virtual void Load(DataStream* stream, u32* heap);                 \
        virtual void CalcInstanceSize(u32* heap);                         \
        virtual void* CreateInstance(u32* heap, TFHModelSubstance* owner); \
        static void CalcSize(u32* size, DataStream* stream);              \
                                                                          \
        /* 0x0C */ TFHReference mTarget;                                  \
    };

TFH_NODE_CONSTRAINT(TFHNodeConstraintChild)
TFH_NODE_CONSTRAINT(TFHNodeConstraintOrient)
TFH_NODE_CONSTRAINT(TFHNodeConstraintPoint)
TFH_NODE_CONSTRAINT(TFHNodeConstraintScale)

// The aim constraint also stores the two axes it aligns (0-2: x, y, z;
// 3-5: their negations).
class TFHNodeConstraintAim : public TFHNodeConstraint {
public:
    virtual void Load(DataStream* stream, u32* heap);
    virtual void CalcInstanceSize(u32* heap);
    virtual void* CreateInstance(u32* heap, TFHModelSubstance* owner);
    static void CalcSize(u32* size, DataStream* stream);

    /* 0x0C */ TFHReference mTarget;
    /* 0x18 */ int mAimAxis;
    /* 0x1C */ int mUpAxis;
};

// Material nodes: TFHNode type 5 with a word and a color (white on load).
class TFHNodeMaterial : public TFHNode {
public:
    TFHNodeMaterial() {
        mType = 5;
    }
    virtual void Load(DataStream* stream, u32* heap);

    static void CalcSize(u32* size, DataStream* stream);

    /* 0x0C */ int mBlendMode; // see fn_800389A0 (unk_80036870)
    /* 0x10 */ Color mColor;
};

// Placeholder layouts below: only the sizes (which TFHModule::Load and
// CalcSize allocate) and the constructors are known so far.
#define TFH_NODE_METHODS                                                  \
    virtual void Load(DataStream* stream, u32* heap);                     \
    virtual void CalcInstanceSize(u32* heap);                             \
    virtual void* CreateInstance(u32* heap, TFHModelSubstance* owner);    \
    static void CalcSize(u32* size, DataStream* stream);

// A texture reference with one word (8 bytes).
struct TFHTexRef {
    /* 0x0 */ TFHReference* mRef;
    /* 0x4 */ u32 m4;
};

// A texture's UV transform (0x18 bytes; 0x15 bytes in the file).
struct TFHTexXform {
    /* 0x00 */ u8 mTexCoord;
    /* 0x04 */ Vec2 mTiling;
    /* 0x0C */ Vec2 mOffset;
    /* 0x14 */ f32 mRotation;
};

// A texture with its transform.
struct TFHTexLayer {
    /* 0x00 */ TFHTexRef mTex;
    /* 0x08 */ TFHTexXform mXform;
};

// One texture slot of a standard material.
struct TFHTexSlot {
    /* 0x00 */ TFHTexRef mTex;
    /* 0x08 */ u32 mBlend; // TEV mode, via gTFHBlendModes (unk_80036870)
    /* 0x0C */ TFHTexXform mXform;
};

class TFHNodeMaterialStandard : public TFHNodeMaterial {
public:
    TFHNodeMaterialStandard();
    virtual ~TFHNodeMaterialStandard();
    TFH_NODE_METHODS

    /* 0x14 */ Color mTevColor;
    /* 0x18 */ Color mDiffuse;
    /* 0x1C */ u32 mAmbCount;  // ambient colors (one per variant)
    /* 0x20 */ Color* mAmbColors;
    /* 0x24 */ Color mSpecular;
    /* 0x28 */ f32 mSpecRange;
    /* 0x2C */ s8 mHasLayerA;
    /* 0x2D */ s8 mHasLayerC;
    /* 0x2E */ s8 mLit;
    /* 0x2F */ s8 mVertexColor;
    /* 0x30 */ u8 mHasTexB; // also the environment map's strength
    /* 0x31 */ u8 mSlotCount;
    /* 0x34 */ u8* mBlock; // slots and layers, carved from the load heap
    /* 0x38 */ TFHTexSlot* mSlots;
    /* 0x3C */ TFHTexLayer* mLayerA;
    /* 0x40 */ TFHTexRef* mTexB;
    /* 0x44 */ TFHTexLayer* mLayerC;
};

// The three record arrays of an extended material (TFHNodeMaterialEx.cpp): its
// lighting channels, TEV stages and textures, in GX terms (TFHSubstNodeMaterialEx.cpp).
struct TFHMatExA {
    /* 0x00 */ int mLighting;  // 0 lit, 1 lit by nearby lights, 2 fixed, 3 off
    /* 0x04 */ Color mMatColor;
    /* 0x08 */ u32 mAmbCount;  // ambient colors (one per variant)
    /* 0x0C */ Color* mAmbColors; // carved from the load heap
    /* 0x10 */ s8 mSceneAmbient; // modulate by the scene's ambient color
    /* 0x14 */ u32 mMatSrc;
    /* 0x18 */ u32 mAmbSrc;
    /* 0x1C */ f32 mRange;     // of mLighting 1
};

struct TFHMatExB {
    /* 0x00 */ u32 m00;
    /* 0x04 */ u32 m04;
    /* 0x08 */ u32 m08;
    /* 0x0C */ u32 m0C;
    /* 0x10 */ u32 m10;
    /* 0x14 */ u32 m14;
    /* 0x18 */ u32 m18;
    /* 0x1C */ s8 m1C;
    /* 0x20 */ u32 m20;
    /* 0x24 */ u32 m24;
    /* 0x28 */ u32 m28;
    /* 0x2C */ u32 m2C;
    /* 0x30 */ u32 m30;
    /* 0x34 */ u32 m34;
    /* 0x38 */ u32 m38;
    /* 0x3C */ u32 m3C;
    /* 0x40 */ s8 m40;
    /* 0x44 */ u32 m44;
    /* 0x48 */ u32 m48;
    /* 0x4C */ int m4C;
}; // 0x4A bytes in the file

// A texture reference with its parameters.
struct TFHMatExTex {
    /* 0x00 */ TFHReference* mRef; // built in the load heap
    /* 0x04 */ u32 mImage;
    /* 0x08 */ int mTexGen; // 0-3: texcoord n, 4: environment, 5/6: color 0/1
    /* 0x0C */ Vec2 mTiling;
    /* 0x14 */ Vec2 mOffset;
    /* 0x1C */ f32 mRotation;
};

class TFHNodeMaterialEx : public TFHNodeMaterial {
public:
    TFH_NODE_METHODS

    /* 0x14 */ u32 mCountA;
    /* 0x18 */ TFHMatExA* mA;
    /* 0x1C */ u32 mCountB;
    /* 0x20 */ Color mTevColor0;
    /* 0x24 */ Color mTevColor1;
    /* 0x28 */ TFHMatExB* mB;
    /* 0x2C */ u32 mTexCount;
    /* 0x30 */ TFHMatExTex* mTexs;
};

// Object nodes (camera, lights, polygon meshes); Load is in TFHModule.cpp.
class TFHNodeObject : public TFHNode {
public:
    virtual void Load(DataStream* stream, u32* heap);
};

class TFHNodeObjectCamera : public TFHNodeObject {
public:
    TFHNodeObjectCamera();
    TFH_NODE_METHODS

    /* 0x0C */ f32 mNear;
    /* 0x10 */ f32 mFar;
    /* 0x14 */ f32 mFov; // vertical, in radians
};

class TFHNodeObjectLight : public TFHNodeObject {
public:
    TFHNodeObjectLight();
    virtual void Load(DataStream* stream, u32* heap);
    static void CalcSize(u32* size, DataStream* stream);

    /* 0x0C */ TFHColor mColor;
};

class TFHNodeObjectLightAmbient : public TFHNodeObjectLight {
public:
    virtual void Load(DataStream* stream, u32* heap) {
        TFHNodeObjectLight::Load(stream, heap);
    }
    virtual void CalcInstanceSize(u32* heap);
    virtual void* CreateInstance(u32* heap, TFHModelSubstance* owner);
};

class TFHNodeObjectLightPoint : public TFHNodeObjectLight {
public:
    TFH_NODE_METHODS

    /* 0x10 */ int mDistFunc;      // GXDistAttnFn; 0: no distance attenuation
    /* 0x14 */ f32 mRefDistance;   // overwritten with 20.0f after loading
    /* 0x18 */ f32 mRefBrightness;
    /* 0x1C */ int mSpotFunc;      // GXSpotFn; 0: not a spot light
    /* 0x20 */ f32 mCutoff;        // spot angle, in radians
};

class TFHNodeObjectPolygon;

// One display list of a polygon mesh (TFHPrimitive.cpp) with the vertex
// attributes it uses.
class TFHPrimitive : public TFHBase {
public:
    static void operator delete(void*) {
        while (true) {}
    }

    TFHPrimitive() : mMtxCount(0), mDListSize(0), mMtxIds(0), mDList(0) {}
    virtual ~TFHPrimitive();
    void Load(DataStream* stream, u32* heap);
    // Fills list (size bytes) with the vertex descriptor; returns its size.
    u32 GetVtxDesc(GXVtxDescList* list, u32 size, TFHNodeObjectPolygon* mesh);
    static void CalcSize(u32* size, DataStream* stream);

    /* 0x04 */ u8 mHasNormals;
    /* 0x05 */ u8 mTexCoordCount;
    /* 0x06 */ u8 mColorCount;
    /* 0x07 */ u8 mMtxCount;
    /* 0x08 */ u32 mDListSize;
    /* 0x0C */ u16* mMtxIds;    // carved from the load heap
    /* 0x10 */ u8 mMaterial;     // index into the mesh's mRefsA (materials)
    /* 0x11 */ u8 mVtxDescIndex; // into the mesh's vertex descriptors
    /* 0x14 */ void* mDList;    // in the second (texture) heap
    /* 0x18 */ s8 mCopyDList;    // copy the display list into the second heap
};

// A morph target of a polygon mesh: replacement positions and normals.
struct TFHMorph {
    /* 0x0 */ f32 mWeight; // initial weight
    /* 0x4 */ TFHVec3* mPositions;
    /* 0x8 */ TFHVec3* mNormals;
};

// A group of weighted joints of a polygon mesh: one skinning matrix.
struct TFHPolyGroupEntry {
    /* 0x0 */ u8 mJoint; // index into the mesh's mRefsB (joints)
    /* 0x4 */ f32 mWeight;
};

struct TFHPolyGroup {
    /* 0x0 */ u8 mCount;
    /* 0x4 */ TFHPolyGroupEntry* mEntries;
};

// One distinct vertex descriptor of a mesh's primitives.
struct TFHVtxDescEntry {
    /* 0x00 */ u32 mSize;
    /* 0x04 */ GXVtxDescList mList[13];
};

// A polygon mesh (type 4, TFHNodeObjectPolygon.cpp): vertex arrays in the second heap,
// morph targets, groups and primitives carved from the load heap.
class TFHNodeObjectPolygon : public TFHNodeObject {
public:
    TFHNodeObjectPolygon();
    virtual ~TFHNodeObjectPolygon();
    TFH_NODE_METHODS
    f32 CalcRadius();

    /* 0x0C */ TFHReference* mRefsA;
    /* 0x10 */ TFHReference* mRefsB;
    /* 0x14 */ TFHVec3* mPositions;
    /* 0x18 */ TFHVec3* mNormals;
    /* 0x1C */ Vec2* mTexCoords;
    /* 0x20 */ TFHColor* mColors;
    /* 0x24 */ TFHPolyGroup* mGroups;
    /* 0x28 */ TFHVtxDescEntry* mVtxDescs; // one per primitive at most
    /* 0x2C */ u32 mVtxDescCount;
    /* 0x30 */ TFHMorph* mMorphs;
    /* 0x34 */ u32 m34;
    /* 0x38 */ u8 mRefCountA;
    /* 0x39 */ u8 mRefCountB;
    /* 0x3A */ u8 mMorphCount;
    /* 0x3C */ u16 mPosCount;
    /* 0x3E */ u16 mNrmCount;
    /* 0x40 */ u16 mTexCoordCount;
    /* 0x42 */ u16 mColorCount;
    /* 0x44 */ u16 mGroupCount;
    /* 0x46 */ u16 mPrimCount;
    /* 0x48 */ TFHPrimitive* mPrims;
    /* 0x4C */ u8 mMaxNormals; // the most any primitive uses
    /* 0x4D */ u8 mMaxTexCoords;
    /* 0x4E */ u8 mMaxColors;
    /* 0x50 */ f32 mRadius; // computed from the positions if 0
    /* 0x54 */ s8 m54;
};

class TFHNodeTexture : public TFHNode {
public:
    TFHNodeTexture();
    virtual ~TFHNodeTexture();
    TFH_NODE_METHODS

    /* 0x0C */ u32 mWrapS;
    /* 0x10 */ u32 mWrapT;
    /* 0x14 */ u32 mMinFilter;
    /* 0x18 */ u32 mMagFilter;
    /* 0x1C */ f32 mLodBias;
    /* 0x20 */ u32 mFormat;
    /* 0x24 */ u32 mPaletteCount;
    /* 0x28 */ u32 mImageCount;
    /* 0x2C */ u32 mImageSize;  // one image, a multiple of 32 bytes
    /* 0x30 */ u8* mImages;     // in the second (texture) heap
    /* 0x34 */ u32 mTlutFormat;
    /* 0x38 */ u32 mPaletteEntries; // 16-bit entries
    /* 0x3C */ u32 mPaletteStride;  // palette size rounded up to 32 bytes
    /* 0x40 */ u8* mPalettes;       // in the second (texture) heap
    /* 0x44 */ u16 mWidth;
    /* 0x46 */ u16 mHeight;
    /* 0x48 */ u8 mEdgeLod; // also the bias clamp
    /* 0x49 */ u8 mMinLod;
    /* 0x4A */ u8 mMaxLod;
};

class TFHNodeTransform : public TFHNode {
public:
    TFHNodeTransform();
    virtual ~TFHNodeTransform();
    TFH_NODE_METHODS

    /* 0x0C */ u32 mRefCountA;
    /* 0x10 */ u32 mRefCountB;
    /* 0x14 */ TFHReference* mRefsA; // carved from the load heap
    /* 0x18 */ TFHReference* mRefsB;
    /* 0x1C */ TFHReference mObject;
    /* 0x28 */ TFHVec3 mPos;
    /* 0x34 */ TFHVec3 mRot;
    /* 0x40 */ TFHVec3 mScale;
    /* 0x4C */ u32 mLayer;
    /* 0x50 */ int mBillboard; // 1: about y, 2: about x, 3: full
};

class TFHNodeTransformJoint : public TFHNodeTransform {
public:
    TFH_NODE_METHODS

    /* 0x54 */ f32 m54[3][4];
    /* 0x84 */ f32 mJointRot[3][4]; // from the joint angles (x, y, z)
};

// A module: the node list of one model file.
class TFHModule : public TFHBase {
public:
    static void operator delete(void*) {
        while (true) {}
    }

    TFHModule() : mId(-1), mCount(0), mNodes(0) {}
    virtual ~TFHModule();
    void Load(DataStream* stream, u32* heap);
    static void CalcSize(u32* size, DataStream* stream);

    /* 0x4 */ u32 mId;
    /* 0x8 */ u32 mCount;
    /* 0xC */ TFHNode** mNodes;
    /* 0x10 */ u32 mSize; // the bytes loaded (set by the loader, unk_80036870)
};

#endif
