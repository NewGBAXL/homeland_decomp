#ifndef GAME_MAIN_TFHFCURVE_H
#define GAME_MAIN_TFHFCURVE_H

#include "game/main/DataStream.h"

// TFH animation f-curves. The class names come from their RTTI; every curve
// class has its own TU in main.dol, in alphabetical order (TFHFCurve.cpp at
// 0x80032C28 through TFHFCurveTransformVisibility.cpp at 0x800366DC). Method
// and member names are guesses.
//
// Hierarchy: TFHBase <- TFHFCurve <- TFHFCurveStandard <- one leaf class per
// animated property, some through TFHFCurveMaterialColor or
// TFHFCurveMaterialTexture (which add the index of the channel they drive).

// Root of the TFH object classes. Its operator delete (TFHBase.cpp) frees
// to the game heap. Loaded objects are placement-constructed in a load heap
// (a bump pointer) with new (heap) T.
class TFHBase {
public:
    static void* operator new(unsigned long size, u32* heap) {
        void* p = (void*)*heap;
        *heap += size;
        return p;
    }
    static void* operator new(unsigned long size, void* p) {
        return p;
    }
    static void operator delete(void* p);
    virtual ~TFHBase() {}
};

class TFHSubstNode;
class TFHModule;

// The instance of a model (TFHModelSubstance.cpp): the TFHSubstNode built for each
// node of its module, which TFHReferences resolve into.
class TFHModelSubstance : public TFHBase {
public:
    static void operator delete(void*) {
        while (true) {}
    }

    TFHModelSubstance(TFHModule* module, u32* heap);
    virtual ~TFHModelSubstance();

    TFHSubstNode* GetNode(u32 i) const {
        if (!(i < mCount)) {
            while (true) {}
        }
        return mNodes[i];
    }

    /* 0x00 */ // vtable
    /* 0x04 */ TFHModule* mModule;
    /* 0x08 */ TFHSubstNode** mNodes;
    /* 0x0C */ u32 mCount; // the module's nodes but the type-7 ones
    /* 0x10 */ u8 _10[4];
    /* 0x14 */ u8 m14;
    /* 0x15 */ s8 m15; // drawn in the translucent pass only
    /* 0x16 */ u8 mLightMask;
    /* 0x18 */ int m18;
    /* 0x1C */ f32 m1C;
    /* 0x20 */ f32 m20;
};

// Reference to another TFH object by (id, index); see TFHReference.cpp.
class TFHReference : public TFHBase {
public:
    TFHReference() : mId(0xFFFFFFFF), mIndex(0xFFFFFFFF) {}
    static void operator delete(void*) {
        while (true) {}
    }

    bool IsSet() const {
        return mId != 0xFFFFFFFF || mIndex != 0xFFFFFFFF;
    }

    // A node of the same model, by index.
    bool IsLocal() const {
        return mId == 0xFFFFFFFF && mIndex != 0xFFFFFFFF;
    }

    // The substance node this refers to in model (whose id must match).
    TFHSubstNode* Resolve(TFHModelSubstance* model, u32 id);
    void Load(DataStream* stream, u32* heap);
    static void CalcSize(u32* size, DataStream* stream);

    /* 0x4 */ u32 mId;
    /* 0x8 */ u32 mIndex;
};

// One key of a curve (0xC bytes). Frames are tenths of a time unit.
struct TFHFCurveKey {
    /* 0x0 */ f32 mValue;
    /* 0x4 */ u16 mFrame;
    /* 0x6 */ s8 mInAngle;  // spline tangent angles, divided by
    /* 0x7 */ s8 mOutAngle; // TFHFCurveData::mAngleScale to get radians
    /* 0x8 */ s32 mInterp;  // 0: step, 1: linear, 2: spline
};

struct TFHFCurveData {
    /* 0x0 */ u32 mCount;
    /* 0x4 */ f32 mAngleScale;
    /* 0x8 */ TFHFCurveKey* mKeys;

    TFHFCurveKey* GetKeys() {
        if (mKeys == 0) {
            while (true) {}
        }
        return mKeys;
    }
    u32 GetCount() {
        if (mCount == 0) {
            while (true) {}
        }
        return mCount;
    }

    // Binary search for the key at time. Returns true with its index on an
    // exact hit; otherwise *index is the insertion point.
    bool FindKey(u32* index, f32 time) const;
};

// Per-instance playback state (the curve reports 0x34 bytes for it).
struct TFHFCurveState {
    /* 0x00 */ TFHFCurveKey* mKey;
    /* 0x04 */ u32 mIndex;   // index of mKey
    /* 0x08 */ u32 mSegment; // first key of the cached spline segment
    /* 0x0C */ f32 mStart;
    /* 0x10 */ u8 _10[4];
    /* 0x14 */ f32 mA; // spline segment: mA*x^3 + mB*x^2 + mC*x + mD
    /* 0x18 */ f32 mB; // with x = time - mStart
    /* 0x1C */ f32 mC;
    /* 0x20 */ f32 mD;

    void Reset();
    // Hermite segment through (t[0], v[0]) and (t[3], v[3]), with the
    // tangents given by the control points 1 and 2.
    void InitSpline(f32* t, f32* v);
    f32 EvalSpline(f32 time);
};

class TFHFCurve : public TFHBase {
public:
    static void operator delete(void*) {
        while (true) {}
    }

    virtual u32 GetStateSize() const = 0;
    virtual void InitState(TFHFCurveState* state) const = 0;
    virtual void Apply(void* target, TFHFCurveState* state, f32 time) = 0;
    virtual f32 GetEndTime() const = 0;
    virtual void Load(DataStream* stream, u32* heap);

    static void CalcSize(u32* size, DataStream* stream);
    static void CalcDataSize(u32* size, DataStream* stream);
    void LoadData(DataStream* stream, u32* heap, TFHFCurveData* data);
    f32 Evaluate(TFHFCurveData* data, TFHFCurveState* state, f32 time);

    /* 0x4 */ TFHReference mRef;
};

class TFHFCurveStandard : public TFHFCurve {
public:
    TFHFCurveStandard() {
        mData.mCount = 0;
        mData.mKeys = 0;
    }
    virtual ~TFHFCurveStandard();
    virtual u32 GetStateSize() const { return 0x34; }
    virtual void InitState(TFHFCurveState* state) const { state->Reset(); }
    virtual f32 GetEndTime() const {
        if (mData.mCount != 0) {
            return mData.mKeys[mData.mCount - 1].mFrame / 10.0f;
        }
        return 0.0f;
    }
    virtual void Load(DataStream* stream, u32* heap);

    static void CalcSize(u32* size, DataStream* stream);

    /* 0x10 */ TFHFCurveData mData;
};

// Curves that drive one channel (mIndex) of a material.
class TFHFCurveMaterialColor : public TFHFCurveStandard {
public:
    virtual void Load(DataStream* stream, u32* heap);
    static void CalcSize(u32* size, DataStream* stream);

    /* 0x1C */ u32 mIndex;
};

class TFHFCurveMaterialTexture : public TFHFCurveStandard {
public:
    virtual void Load(DataStream* stream, u32* heap);
    static void CalcSize(u32* size, DataStream* stream);

    /* 0x1C */ u32 mIndex;
};

// The object the material curves animate. Placeholder: only the slots the
// curves call are named.
class TFHMaterialTarget {
public:
    virtual void Vfunc08();
    virtual void Vfunc0C();
    virtual void Vfunc10();
    virtual void Vfunc14();
    virtual void Vfunc18();
    virtual void Vfunc1C();
    virtual void Vfunc20();
    virtual void Vfunc24();
    virtual void SetTextureIndex(u32 index, u32 value);     // +0x28
    virtual void Vfunc2C();
    virtual void Vfunc30();
    virtual void GetTextureTiling(u32 index, Vec2& out);    // +0x34
    virtual void SetTextureTiling(u32 index, const Vec2& value);  // +0x38
    virtual void GetTextureOffset(u32 index, Vec2& out);    // +0x3C
    virtual void SetTextureOffset(u32 index, const Vec2& value);  // +0x40
    virtual void SetTextureRotation(u32 index, f32 value);  // +0x44
    virtual void SetColorA(u32 index, int value);           // +0x48
    virtual void SetColorR(u32 index, int value);           // +0x4C
    virtual void SetColorG(u32 index, int value);           // +0x50
    virtual void SetColorB(u32 index, int value);           // +0x54
};

// The light the TFHFCurveObjectLight* curves animate. Placeholder layout.
struct TFHLightTarget {
    /* 0x00 */ u8 _00[0xC];
    /* 0x0C */ Color mColor;
    /* 0x10 */ u8 _10[0x18 - 0x10];
    /* 0x18 */ f32 mCutoff; // spot cutoff angle, kept in (0, pi/2]
};

// The object TFHFCurveObjectPolygonBlendWeight animates: a blend-shape
// weight array, bounds-checked against the shape's count. Placeholder layout.
struct TFHBlendShape {
    /* 0x00 */ u8 _00[0x3A];
    /* 0x3A */ u8 mWeightCount;
};

struct TFHPolygonTarget {
    /* 0x00 */ u8 _00[0xC];
    /* 0x0C */ TFHBlendShape* mShape;
    /* 0x10 */ u8 _10[0x1C - 0x10];
    /* 0x1C */ f32* mWeights;

    void SetWeight(u8 i, f32 w) {
        if (!(i < mShape->mWeightCount)) {
            while (true) {}
        }
        mWeights[i] = w;
    }
};

struct TFHVec3 {
    f32 x, y, z;
};

// The node the TFHFCurveTransform* curves animate. Placeholder layout.
struct TFHTransformTarget {
    /* 0x000 */ u8 _000[0x20];
    /* 0x020 */ TFHVec3 mPos;
    /* 0x02C */ TFHVec3 mRot; // radians, kept in [0, 2pi]
    /* 0x038 */ TFHVec3 mScale;
    /* 0x044 */ u8 _044[0x110 - 0x44];
    /* 0x110 */ bool mVisible;
    /* 0x111 */ u8 _111[2];
    /* 0x113 */ s8 mAnimated;

};

#define TFH_FCURVE_LEAF(name, base)                                       \
    class name : public base {                                            \
    public:                                                               \
        virtual void Apply(void* target, TFHFCurveState* state, f32 time); \
    };

TFH_FCURVE_LEAF(TFHFCurveMaterialColorA, TFHFCurveMaterialColor)
TFH_FCURVE_LEAF(TFHFCurveMaterialColorB, TFHFCurveMaterialColor)
TFH_FCURVE_LEAF(TFHFCurveMaterialColorG, TFHFCurveMaterialColor)
TFH_FCURVE_LEAF(TFHFCurveMaterialColorR, TFHFCurveMaterialColor)
TFH_FCURVE_LEAF(TFHFCurveMaterialTextureIndex, TFHFCurveMaterialTexture)
TFH_FCURVE_LEAF(TFHFCurveMaterialTextureTilingU, TFHFCurveMaterialTexture)
TFH_FCURVE_LEAF(TFHFCurveMaterialTextureTilingV, TFHFCurveMaterialTexture)
TFH_FCURVE_LEAF(TFHFCurveMaterialTextureOffsetU, TFHFCurveMaterialTexture)
TFH_FCURVE_LEAF(TFHFCurveMaterialTextureOffsetV, TFHFCurveMaterialTexture)
TFH_FCURVE_LEAF(TFHFCurveMaterialTextureRotation, TFHFCurveMaterialTexture)
TFH_FCURVE_LEAF(TFHFCurveObjectLightColA, TFHFCurveStandard)
TFH_FCURVE_LEAF(TFHFCurveObjectLightColB, TFHFCurveStandard)
TFH_FCURVE_LEAF(TFHFCurveObjectLightColG, TFHFCurveStandard)
TFH_FCURVE_LEAF(TFHFCurveObjectLightColR, TFHFCurveStandard)
TFH_FCURVE_LEAF(TFHFCurveObjectLightPointCutoff, TFHFCurveStandard)
TFH_FCURVE_LEAF(TFHFCurveTransformPosX, TFHFCurveStandard)
TFH_FCURVE_LEAF(TFHFCurveTransformPosY, TFHFCurveStandard)
TFH_FCURVE_LEAF(TFHFCurveTransformPosZ, TFHFCurveStandard)
TFH_FCURVE_LEAF(TFHFCurveTransformRotationX, TFHFCurveStandard)
TFH_FCURVE_LEAF(TFHFCurveTransformRotationY, TFHFCurveStandard)
TFH_FCURVE_LEAF(TFHFCurveTransformRotationZ, TFHFCurveStandard)
TFH_FCURVE_LEAF(TFHFCurveTransformScaleX, TFHFCurveStandard)
TFH_FCURVE_LEAF(TFHFCurveTransformScaleY, TFHFCurveStandard)
TFH_FCURVE_LEAF(TFHFCurveTransformScaleZ, TFHFCurveStandard)
TFH_FCURVE_LEAF(TFHFCurveTransformVisibility, TFHFCurveStandard)

class TFHFCurveObjectPolygonBlendWeight : public TFHFCurveStandard {
public:
    virtual void Load(DataStream* stream, u32* heap);
    virtual void Apply(void* target, TFHFCurveState* state, f32 time);
    static void CalcSize(u32* size, DataStream* stream);

    /* 0x1C */ u8 mIndex;
};

#endif
