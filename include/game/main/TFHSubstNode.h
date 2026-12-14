#ifndef GAME_MAIN_TFHSUBSTNODE_H
#define GAME_MAIN_TFHSUBSTNODE_H

#include "game/main/TFHNode.h"

// From dolphin/mtx.h (which drags in the SDK's libc headers).
typedef f32 Mtx[3][4];
typedef f32 (*MtxPtr)[4];
typedef struct {
    f32 x, y, z;
} Vec;
extern "C" {
void PSMTXIdentity(Mtx m);
void PSMTXCopy(const Mtx src, Mtx dst);
void PSMTXConcat(const Mtx a, const Mtx b, Mtx ab);
u32 PSMTXInverse(const Mtx src, Mtx inv);
void PSVECScale(const Vec* src, Vec* dst, f32 scale);
void PSVECNormalize(const Vec* src, Vec* dst);
f32 PSVECMag(const Vec* v);
void PSVECCrossProduct(const Vec* a, const Vec* b, Vec* axb);
}

// TFH "substance" nodes: the per-instance objects a TFHNode creates with
// CreateInstance. Class names come from their RTTI; method and member names
// are guesses. TFHSubstNode has no key function: its vtable and inline
// virtuals are weak, and the kept copies are the first ones (TFHModelSubstance.cpp).
// An explicit binding: the node (id, index) to bind to target (index
// 0xFFFFFFFF: any).
struct TFHSubstLink {
    /* 0x0 */ u32 mId;
    /* 0x4 */ u32 mIndex;
    /* 0x8 */ TFHSubstNode* mTarget;
};

// Whether ref names link's node.
inline bool TFHLinkMatches(const TFHReference& ref, const TFHSubstLink* link) {
    return ref.mId == link->mId && (link->mIndex == 0xFFFFFFFF || ref.mIndex == link->mIndex);
}

class TFHSubstNode;

inline bool TFHLinkMatches(const TFHReference& ref, u32 id, u32 index) {
    return ref.mId == id && (index == 0xFFFFFFFF || ref.mIndex == index);
}

// Binds the nodes refs name to link's target.
template <class T>
inline void TFHBindLinks(T** nodes, TFHReference* refs, u32 count, u32 id, u32 index, TFHSubstNode* target) {
    for (u32 i = 0; i < count; i++) {
        if (TFHLinkMatches(refs[i], id, index)) {
            nodes[i] = (T*)target;
        }
    }
}

// Resolves the nodes refs name in model.
template <class T>
inline void TFHResolveRefs(T** nodes, TFHReference* refs, u32 count, TFHModelSubstance* model, u32 id) {
    for (u32 i = 0; i < count; i++, refs++) {
        TFHSubstNode* target = refs->Resolve(model, id);
        if (target != 0) {
            nodes[i] = (T*)target;
        }
    }
}

class TFHSubstNode : public TFHBase {
public:
    static void operator delete(void*) {
        while (true) {}
    }

    TFHSubstNode() : mFlags(0), mType(9) {}
    virtual ~TFHSubstNode() {}
    virtual u32 GetId() = 0;
    virtual void Update() = 0;
    // Resolve references to nodes of the same model / to an explicit
    // target / to nodes of another model with the given id.
    virtual void Vfunc14(TFHModelSubstance* model) {}
    virtual void Vfunc18(TFHSubstLink* link) {}
    virtual void Vfunc1C(TFHModelSubstance* model, u32 id) {}
    virtual void Vfunc20() {
        Vfunc24();
        mFlags &= ~2;
    }
    virtual void Vfunc24() {}

    // Sets the "set up successfully" flag; defined in TFHSubstNodeReady.h.
    inline void SetReady();
    // Sets the "updated" flag; defined in TFHSubstNodeUpdated.h.
    inline void SetUpdated();

    /* 0x4 */ u8 mFlags; // bit 0: set up successfully
    /* 0x5 */ u8 mType;  // the source node's type
};

// One f-curve bound to the object it animates, with its playback state
// (TFHSubstFCurve.cpp).
class TFHSubstFCurve : public TFHBase {
public:
    static void operator delete(void*) {
        while (true) {}
    }

    TFHSubstFCurve(TFHFCurve* curve, u32* heap);
    virtual ~TFHSubstFCurve();

    static void CalcSize(u32* size, TFHFCurve* curve);
    int Bind(TFHModelSubstance* model, u32 id);
    int CollectUnbound(u32* count, u32* ids, u32 max);

    void Apply(f32 time) {
        if (mTarget != 0) {
            mCurve->Apply(mTarget, mState, time);
        }
    }

    /* 0x4 */ TFHFCurve* mCurve;
    /* 0x8 */ void* mTarget; // resolved from mCurve->mRef
    /* 0xC */ TFHFCurveState* mState;
};

// Playback of a TFHNodeAnimation (TFHSubstNodeAnimation.cpp): one TFHSubstFCurve per
// curve of the node, and a clock that stops or loops at the node's end time.
class TFHSubstNodeAnimation : public TFHSubstNode {
public:
    TFHSubstNodeAnimation(TFHNodeAnimation* node, u32* heap);
    virtual ~TFHSubstNodeAnimation();
    virtual u32 GetId();
    virtual void Update();

    void WrapTime();
    int Bind(TFHModelSubstance* model, u32 id);
    int CollectUnbound(u32* count, u32* ids, u32 max);
    static void CalcSize(u32* size, TFHNodeAnimation* node);

    /* 0x08 */ TFHNodeAnimation* mNode;
    /* 0x0C */ TFHSubstFCurve** mCurves;
    /* 0x10 */ f32 mTime;
    /* 0x14 */ f32 mSpeed;
    /* 0x18 */ bool mLoop;
};

// Substances of the model's scene nodes; mOwner is the model instance.
class TFHSubstNodeModel : public TFHSubstNode {
public:
    TFHSubstNodeModel(TFHModelSubstance* owner) : mOwner(owner) {}
    virtual ~TFHSubstNodeModel() {}

    /* 0x8 */ TFHModelSubstance* mOwner;
};

class TFHSubstNodeConstraint;
class TFHSubstNodeObject;

// The substance of a transform node (TFHSubstNodeTransform.cpp): its children, the
// constraints on it and the object it carries, the animatable pose and the
// matrices built from them.
class TFHSubstNodeTransform : public TFHSubstNodeModel {
public:
    TFHSubstNodeTransform(TFHNodeTransform* node, u32* heap, TFHModelSubstance* owner);
    virtual ~TFHSubstNodeTransform();
    virtual u32 GetId();
    virtual void Update();
    virtual void Vfunc14(TFHModelSubstance* model);
    virtual void Vfunc18(TFHSubstLink* link);
    virtual void Vfunc1C(TFHModelSubstance* model, u32 id);
    virtual void Vfunc20();
    virtual void Vfunc24();
    // The rotation matrix of mRot (x, then y, then z).
    virtual void CalcRotation(MtxPtr out) const;
    static void CalcSize(u32* size, TFHNodeTransform* node);

    // The view, inverse view and normal matrices from mMtx (unk_80036870).
    MtxPtr CalcViewMatrices();
    // mMtx with the parents' world matrices applied.
    void CalcWorldMatrix(MtxPtr out) const;
    // The local (world: with the parents') matrix under the constraints in
    // cons (point, orient/aim, scale, child).
    void CalcMatrix(MtxPtr out, TFHSubstNodeConstraint* const* cons, u8 world) const;
    // Asks the renderer to update this node again later; false after ten
    // tries.
    bool Defer();
    void SetLayer(u32 layer);
    void SetAnimated(s8 animated);
    void ResetPose();

    /* 0x00C */ TFHNodeTransform* mNode;
    /* 0x010 */ TFHSubstNodeTransform* mParent;
    /* 0x014 */ TFHSubstNodeTransform** mChildren;  // from mNode->mRefsA
    /* 0x018 */ TFHSubstNodeConstraint** mConstraints; // from mNode->mRefsB
    /* 0x01C */ TFHSubstNodeObject* mObject;
    /* 0x020 */ TFHVec3 mPos;
    /* 0x02C */ TFHVec3 mRot;
    /* 0x038 */ TFHVec3 mScale;
    /* 0x044 */ u8 _044[4];
    /* 0x048 */ Mtx mMtx;     // local matrix
    /* 0x078 */ Mtx mViewMtx;
    /* 0x0A8 */ Mtx mInvViewMtx;
    /* 0x0D8 */ Mtx mNrmMtx;
    /* 0x108 */ u32 mLayer;
    /* 0x10C */ u32 mLayerSum; // the parents' layers added
    /* 0x110 */ u8 mVisible;
    /* 0x111 */ u8 mDrawn;    // visible, and the parents too
    /* 0x112 */ u8 mRetries;
    /* 0x113 */ s8 mAnimated;
};

class TFHSubstNodeTransformJoint : public TFHSubstNodeTransform {
public:
    TFHSubstNodeTransformJoint(TFHNodeTransformJoint* node, u32* heap, TFHModelSubstance* owner)
        : TFHSubstNodeTransform(node, heap, owner), mSkinValid(0) {}
    virtual void Vfunc20();
    // The rotation of mRot applied to the node's joint orientation.
    virtual void CalcRotation(MtxPtr out) const;

    TFHNodeTransformJoint* GetNode() const {
        return (TFHNodeTransformJoint*)mNode;
    }

    // The skinning matrix, computed on first use each frame (TFHSubstNodeTransformJoint.cpp,
    // which has the class's vtable).
    void CalcSkinMatrix();
    MtxPtr GetSkinMatrix() {
        if (!mSkinValid) {
            CalcSkinMatrix();
            mSkinValid = 1;
        }
        return mSkinMtx;
    }

    /* 0x114 */ u8 mSkinValid;
    /* 0x118 */ Mtx mSkinMtx;
};

class TFHSubstNodeConstraint : public TFHSubstNodeModel {
public:
    TFHSubstNodeConstraint(TFHModelSubstance* owner) : TFHSubstNodeModel(owner) {}
    virtual ~TFHSubstNodeConstraint() {}
    virtual bool Vfunc28() = 0;
    virtual int Vfunc2C() = 0;
    // Applies the constraint to mtx (the target's world matrix if world).
    virtual void Vfunc30(MtxPtr mtx, u8 world) const = 0;
};

// One per TFHNodeConstraint* class (TFHSubstNodeConstraintAim.cpp .. TFHSubstNodeConstraintScale.cpp): the node
// and the transform substance it constrains to.
#define TFH_SUBST_NODE_CONSTRAINT(name, node, v2c, extra)                       \
    class name : public TFHSubstNodeConstraint {                           \
    public:                                                                \
        name(node* n, u32* heap, TFHModelSubstance* owner);                \
        virtual u32 GetId() {                                              \
            return mNode->mId;                                             \
        }                                                                  \
        virtual void Update() {}                                           \
        virtual void Vfunc14(TFHModelSubstance* model);                    \
        virtual void Vfunc18(TFHSubstLink* link);                          \
        virtual void Vfunc1C(TFHModelSubstance* model, u32 id);            \
        virtual bool Vfunc28();                                            \
        virtual int Vfunc2C() {                                            \
            v2c                                                            \
        }                                                                  \
        virtual void Vfunc30(MtxPtr mtx, u8 world) const;                      \
                                                                           \
        TFHSubstNodeTransform* GetTarget() const {                             \
            if (mTarget == 0) {                                            \
                while (true) {}                                            \
            }                                                              \
            return mTarget;                                                \
        }                                                                  \
                                                                           \
        extra                                                              \
                                                                           \
        /* 0x0C */ node* mNode;                                            \
        /* 0x10 */ TFHSubstNodeTransform* mTarget;                         \
    };

// The aim constraint's extra member builds the rotation that points axis
// aimAxis along aim, with axis upAxis towards up (axes 3-5: negated 0-2).
TFH_SUBST_NODE_CONSTRAINT(TFHSubstNodeConstraintAim, TFHNodeConstraintAim, int kind = 0; if (mTarget != 0) kind = 2; return kind;,
    void CalcAimMatrix(MtxPtr out, const Vec& aim, const Vec& up, int aimAxis, int upAxis) const;)
TFH_SUBST_NODE_CONSTRAINT(TFHSubstNodeConstraintChild, TFHNodeConstraintChild, int kind = 0; if (mTarget != 0) kind = 4; return kind;, )
TFH_SUBST_NODE_CONSTRAINT(TFHSubstNodeConstraintOrient, TFHNodeConstraintOrient, int kind = 0; if (mTarget != 0) kind = 2; return kind;, )
TFH_SUBST_NODE_CONSTRAINT(TFHSubstNodeConstraintPoint, TFHNodeConstraintPoint, return mTarget != 0 ? 1 : 0;, )
TFH_SUBST_NODE_CONSTRAINT(TFHSubstNodeConstraintScale, TFHNodeConstraintScale, int kind = 0; if (mTarget != 0) kind = 3; return kind;, )


class TFHSubstNodeTexture : public TFHSubstNodeModel {
public:
    TFHSubstNodeTexture(TFHNodeTexture* node, u32* heap, TFHModelSubstance* owner)
        : TFHSubstNodeModel(owner), mNode(node), mImage(0xFFFFFFFF), mPalette(0xFFFFFFFF) {
        mType = mNode->mType;
        SetReady();
    }
    virtual u32 GetId();
    virtual void Update();

    // Loads image `image` with palette `palette` into texture map `map`
    // (TFHSubstNodeTexture.cpp); the GX objects are rebuilt only when they change.
    void Load(u32 map, u32 image, u32 palette);

    /* 0x0C */ TFHNodeTexture* mNode;
    /* 0x10 */ GXTexObj mTexObj;
    /* 0x30 */ GXTlutObj mTlutObj;
    /* 0x3C */ u32 mImage;
    /* 0x40 */ u32 mPalette;
};

// The texture-stage state a material's SetupTev advances.
struct TFHTevState {
    /* 0x0 */ u32 mTexGen;
    /* 0x4 */ u32 mStage;
};

// A texture's UV transform as the material substances keep it.
struct TFHUVXform {
    /* 0x00 */ Vec2 mTiling;
    /* 0x08 */ Vec2 mOffset;
    /* 0x10 */ f32 mRotation;
};

// Substances of the material nodes; the non-virtual methods are in
// TFHSubstNodeMaterial.cpp. TFHSubstNodeMaterial's vtable is weak; the kept copies of
// it, GetId and the destructor are in TFHNodeMaterialEx.cpp. The virtuals from 0x28
// are the ones the material f-curves call (see TFHMaterialTarget).
class TFHSubstNodeMaterial : public TFHSubstNodeModel {
public:
    TFHSubstNodeMaterial(TFHNodeMaterial* node, u32* heap, TFHModelSubstance* owner);
    // Declared before the destructor: mwcc emits the weak copies in
    // declaration order.
    virtual u32 GetId() {
        return mNode->mId;
    }
    virtual ~TFHSubstNodeMaterial() {}
    virtual void SetTextureIndex(int index, u32 value) = 0;
    virtual void Vfunc2C(u32 value) = 0;
    virtual void Vfunc30(u32 value) = 0;
    virtual void GetTextureTiling(int index, Vec2& out) = 0;
    virtual void SetTextureTiling(int index, const Vec2& value) = 0;
    virtual void GetTextureOffset(int index, Vec2& out) = 0;
    virtual void SetTextureOffset(int index, const Vec2& value) = 0;
    virtual void SetTextureRotation(int index, f32 value) = 0;
    virtual void SetColorA(int index, u8 value) = 0;
    virtual void SetColorR(int index, u8 value) = 0;
    virtual void SetColorG(int index, u8 value) = 0;
    virtual void SetColorB(int index, u8 value) = 0;
    // Whether the material can be drawn (its textures are bound).
    virtual bool IsDrawable() = 0;
    // Sets up the material's texture stages from state.
    virtual void SetupTev(TFHTevState* state) = 0;

    // The draw pass (0: opaque, 1: translucent), cached.
    int GetPass();
    // Sets up GX for drawing with this material.
    void Apply();
    // Texture coordinate generation for a UV transform / an environment map.
    static void SetUVTexGen(u32 texgen, u32 texcoord, const TFHUVXform* xf);
    void SetEnvTexGen(u32 texgen, MtxPtr mtx);
    // One TEV stage: 0 modulates a by b, 1 blends a to b by b's alpha, 3
    // passes b, 4 passes a.
    static void SetTevStage(int stage, int mode, u32 a, u32 b, u32 out);

    /* 0x0C */ TFHNodeMaterial* mNode;
    /* 0x10 */ int mColorMode; // how mColor applies: 0 modulate, 1 blend
    /* 0x14 */ TFHColor mColor;
    /* 0x18 */ u32 m18;
    /* 0x1C */ int mPass; // 4: not computed yet
    /* 0x20 */ s8 mEnvMap;
    /* 0x21 */ u8 m21;
};

// The animatable state of one texture of an extended material.
struct TFHExTexture {
    /* 0x00 */ TFHSubstNodeTexture* mTex;
    /* 0x04 */ u32 mImage;
    /* 0x08 */ TFHUVXform mUV;
};

// The substance of an extended material (TFHSubstNodeMaterialEx.cpp): GX channel, texture
// and TEV setup straight from the node's records.
class TFHSubstNodeMaterialEx : public TFHSubstNodeMaterial {
public:
    TFHSubstNodeMaterialEx(TFHNodeMaterialEx* node, u32* heap, TFHModelSubstance* owner);
    virtual void Update();
    virtual void Vfunc14(TFHModelSubstance* model);
    virtual void Vfunc18(TFHSubstLink* link);
    virtual void Vfunc1C(TFHModelSubstance* model, u32 id);
    virtual void Vfunc24();
    virtual void SetTextureIndex(int index, u32 value);
    virtual void Vfunc2C(u32 value);
    virtual void Vfunc30(u32 value);
    virtual void GetTextureTiling(int index, Vec2& out);
    virtual void SetTextureTiling(int index, const Vec2& value);
    virtual void GetTextureOffset(int index, Vec2& out);
    virtual void SetTextureOffset(int index, const Vec2& value);
    virtual void SetTextureRotation(int index, f32 value);
    virtual void SetColorA(int index, u8 value);
    virtual void SetColorR(int index, u8 value);
    virtual void SetColorG(int index, u8 value);
    virtual void SetColorB(int index, u8 value);
    virtual bool IsDrawable();
    virtual void SetupTev(TFHTevState* state);
    static void CalcSize(u32* size, TFHNodeMaterialEx* node);

    TFHNodeMaterialEx* GetNode() const {
        return (TFHNodeMaterialEx*)mNode;
    }
    // Texture channels are 11-14, color channels 1-4.
    TFHExTexture* GetTexture(int index);
    Color* GetColor(int index);

    /* 0x24 */ Color* mMatColors; // one per lighting channel
    /* 0x28 */ TFHExTexture* mTextures;
    /* 0x2C */ Color mTevColor0;
    /* 0x30 */ Color mTevColor1;
};

// An environment map texture of a standard material.
struct TFHTexBinding {
    /* 0x0 */ TFHSubstNodeTexture* mTex;
    /* 0x4 */ u32 mImage;
};

// The substance of a standard material (TFHSubstNodeMaterialStandard.cpp): up to eight texture
// slots, the rasterized color, an environment map and a specular light,
// built into TEV stages. Texture channels are 0-7 (slots), 8 (specular
// map), 9 (environment map) and 10.
class TFHSubstNodeMaterialStandard : public TFHSubstNodeMaterial {
public:
    TFHSubstNodeMaterialStandard(TFHNodeMaterialStandard* node, u32* heap, TFHModelSubstance* owner);
    virtual ~TFHSubstNodeMaterialStandard();
    virtual void Update();
    virtual void Vfunc14(TFHModelSubstance* model);
    virtual void Vfunc18(TFHSubstLink* link);
    virtual void Vfunc1C(TFHModelSubstance* model, u32 id);
    virtual void Vfunc24();
    virtual void SetTextureIndex(int index, u32 value);
    virtual void Vfunc2C(u32 value);
    virtual void Vfunc30(u32 value);
    virtual void GetTextureTiling(int index, Vec2& out);
    virtual void SetTextureTiling(int index, const Vec2& value);
    virtual void GetTextureOffset(int index, Vec2& out);
    virtual void SetTextureOffset(int index, const Vec2& value);
    virtual void SetTextureRotation(int index, f32 value);
    virtual void SetColorA(int index, u8 value);
    virtual void SetColorR(int index, u8 value);
    virtual void SetColorG(int index, u8 value);
    virtual void SetColorB(int index, u8 value);
    virtual bool IsDrawable();
    virtual void SetupTev(TFHTevState* state);
    static void CalcSize(u32* size, TFHNodeMaterialStandard* node);

    TFHNodeMaterialStandard* GetNode() const {
        return (TFHNodeMaterialStandard*)mNode;
    }
    TFHUVXform* GetUV(int index);
    const TFHUVXform* GetUV(int index) const;
    Color* GetColor(int index);

    /* 0x24 */ Color mDiffuse;
    /* 0x28 */ u8* mBlock; // the textures below, carved from the load heap
    /* 0x2C */ TFHExTexture* mSlots;
    /* 0x30 */ TFHExTexture* mLayerA; // the specular map
    /* 0x34 */ TFHTexBinding* mTexB;  // the environment map
    /* 0x38 */ TFHExTexture* mLayerC;
};

class TFHSubstNodeObject : public TFHSubstNodeModel {
public:
    TFHSubstNodeObject(TFHModelSubstance* owner) : TFHSubstNodeModel(owner) {}
    virtual ~TFHSubstNodeObject() {}
    // The transform node the object hangs from (called by TFHSubstNodeTransform.cpp).
    virtual void SetTransform(TFHSubstNodeTransform* transform) {}
    virtual void ClearTransform() {}
    // Called for each object hanging from a drawn transform node.
    virtual int Submit(TFHSubstNodeTransform* transform) {
        return 0;
    }
};

// The substance of a camera (TFHSubstNodeObjectCamera.cpp): it looks down the -Z axis of
// its transform node, or at mTarget if mHasTarget.
class TFHSubstNodeObjectCamera : public TFHSubstNodeObject {
public:
    TFHSubstNodeObjectCamera(TFHNodeObjectCamera* node, u32* heap, TFHModelSubstance* owner);
    virtual ~TFHSubstNodeObjectCamera();
    virtual u32 GetId();
    virtual void Update();
    virtual void SetTransform(TFHSubstNodeTransform* transform);
    virtual void ClearTransform();

    // Sets the renderer's projection and view matrices.
    void Apply();
    // The (normalized) view direction.
    void GetDirection(Vec* out, u8 world);

    /* 0x0C */ TFHNodeObjectCamera* mNode;
    /* 0x10 */ TFHSubstNodeTransform* mTransform;
    /* 0x14 */ int mProjection; // 1: orthographic
    /* 0x18 */ f32 mDistance;   // orthographic: the view plane's distance
    /* 0x1C */ f32 mFov;        // vertical, in radians
    /* 0x20 */ Vec mTarget;
    /* 0x2C */ u8 mHasTarget;
};

class TFHSubstNodeObjectPolygon;

// The instance of one primitive of a polygon mesh (TFHSubstPrimitive.cpp). Its
// destructor, the key function, is in TFHSubstNodeObjectPolygon.cpp.
class TFHSubstPrimitive : public TFHBase {
public:
    static void operator delete(void*) {
        while (true) {}
    }

    TFHSubstPrimitive(TFHPrimitive* prim, u32* heap);
    virtual ~TFHSubstPrimitive();
    bool IsInPass(int pass, TFHSubstNodeObjectPolygon* mesh);
    void Draw(TFHSubstNodeObjectPolygon* mesh);
    static void CalcSize(u32* size, TFHPrimitive* prim);

    /* 0x4 */ TFHPrimitive* mPrim;
    /* 0x8 */ void* mDList; // a copy in the second heap, if the primitive asks
};

// The substance of a polygon mesh (TFHSubstNodeObjectPolygon.cpp): the bound materials and
// joints, morphed vertex arrays and the skinning matrices.
class TFHSubstNodeObjectPolygon : public TFHSubstNodeObject {
public:
    TFHSubstNodeObjectPolygon(TFHNodeObjectPolygon* node, u32* heap, TFHModelSubstance* owner);
    virtual ~TFHSubstNodeObjectPolygon();
    virtual u32 GetId();
    virtual void Update();
    virtual void Vfunc14(TFHModelSubstance* model);
    virtual void Vfunc18(TFHSubstLink* link);
    virtual void Vfunc1C(TFHModelSubstance* model, u32 id);
    virtual void Vfunc24();
    virtual int Submit(TFHSubstNodeTransform* transform);

    bool IsInPass(int pass);
    void Draw(int pass);
    // Loads the skinning matrices of group into matrix slot `slot`.
    void LoadGroupMtx(u32 slot, u16 group);
    static void CalcSize(u32* size, TFHNodeObjectPolygon* node);

    /* 0x0C */ TFHNodeObjectPolygon* mNode;
    /* 0x10 */ TFHSubstNodeMaterial** mMaterials; // from mNode->mRefsA
    /* 0x14 */ TFHSubstNodeTransformJoint** mJoints; // from mNode->mRefsB
    /* 0x18 */ TFHSubstPrimitive** mPrims;
    /* 0x1C */ f32* mMorphWeights;
    /* 0x20 */ TFHVec3* mPositions; // morphed copies in the second heap
    /* 0x24 */ TFHVec3* mNormals;
    /* 0x28 */ Mtx* mGroupMtx; // per group: position and normal matrix
};

class TFHSubstNodeObjectLight : public TFHSubstNodeObject {
public:
    TFHSubstNodeObjectLight(TFHModelSubstance* owner, TFHColor color, u8 kind)
        : TFHSubstNodeObject(owner), mColor(color), mKind(kind) {}
    virtual ~TFHSubstNodeObjectLight() {}
    // Sets up a GX light at transform's position (in view space).
    virtual void InitLightObj(GXLightObj* obj, TFHSubstNodeTransform* transform) = 0;
    // Loads a specular light towards eye as GX light `light`.
    virtual int LoadSpecular(TFHSubstNodeTransform* transform, f32 shininess, u32 light, const Vec* eye) {
        return -1;
    }

    /* 0x0C */ TFHColor mColor;
    /* 0x10 */ u8 mKind; // 3
};

// Methods in TFHSubstNodeObjectLightAmbient.cpp.
class TFHSubstNodeObjectLightAmbient : public TFHSubstNodeObjectLight {
public:
    TFHSubstNodeObjectLightAmbient(TFHNodeObjectLightAmbient* node, u32* heap, TFHModelSubstance* owner)
        : TFHSubstNodeObjectLight(owner, node->mColor, 3), mNode(node) {
        mType = mNode->mType;
        SetReady();
    }
    virtual u32 GetId();
    virtual void Update();
    virtual int Submit(TFHSubstNodeTransform* transform);
    virtual void InitLightObj(GXLightObj* obj, TFHSubstNodeTransform* transform);

    /* 0x14 */ TFHNodeObjectLightAmbient* mNode;
};

class TFHSubstNodeObjectLightPoint : public TFHSubstNodeObjectLight {
public:
    TFHSubstNodeObjectLightPoint(TFHNodeObjectLightPoint* node, u32* heap, TFHModelSubstance* owner);
    virtual u32 GetId();
    virtual void Update();
    virtual int Submit(TFHSubstNodeTransform* transform);
    virtual void InitLightObj(GXLightObj* obj, TFHSubstNodeTransform* transform);
    virtual int LoadSpecular(TFHSubstNodeTransform* transform, f32 shininess, u32 light, const Vec* eye);

    /* 0x14 */ TFHNodeObjectLightPoint* mNode;
    /* 0x18 */ f32 mCutoff;
};

#endif
