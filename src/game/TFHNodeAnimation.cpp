// main.dol 0x8003B87C-0x8003CC18: TFHNodeAnimation, the node that owns the
// f-curves animating one object. Load is the curve factory: each curve's type
// id picks the TFHFCurve leaf class, constructed in place in the load heap.
#include "game/main/TFHSubstNode.h"

TFHNodeAnimation::TFHNodeAnimation() : mCurveCount(0), mCurves(0), mEndTime(0.0f) {
    mType = 7;
}

TFHNodeAnimation::~TFHNodeAnimation() {
    if (mCurves != 0) {
        for (u32 i = 0; i < mCurveCount; i++) {
            if (mCurves[i] != 0) {
                mCurves[i]->~TFHFCurve();
            }
        }
    }
}

#define NEW_CURVE(id, cls)           \
    case id:                         \
        curve = new (heap) cls;      \
        break;

void TFHNodeAnimation::Load(DataStream* stream, u32* heap) {
    TFHNode::Load(stream, heap);
    stream->Read(&mCurveCount, 4);
    mCurves = (TFHFCurve**)*heap;
    *heap += (mCurveCount * sizeof(TFHFCurve*) + 3) & ~3;
    for (u32 i = 0; i < mCurveCount; i++) {
        u32 type;
        TFHFCurve* curve = 0;
        stream->Read(&type, 4);
        switch (type) {
            NEW_CURVE(0, TFHFCurveTransformPosX)
            NEW_CURVE(1, TFHFCurveTransformPosY)
            NEW_CURVE(2, TFHFCurveTransformPosZ)
            NEW_CURVE(3, TFHFCurveTransformRotationX)
            NEW_CURVE(4, TFHFCurveTransformRotationY)
            NEW_CURVE(5, TFHFCurveTransformRotationZ)
            NEW_CURVE(6, TFHFCurveTransformScaleX)
            NEW_CURVE(7, TFHFCurveTransformScaleY)
            NEW_CURVE(8, TFHFCurveTransformScaleZ)
            NEW_CURVE(9, TFHFCurveTransformVisibility)
            NEW_CURVE(10, TFHFCurveObjectLightColR)
            NEW_CURVE(11, TFHFCurveObjectLightColG)
            NEW_CURVE(12, TFHFCurveObjectLightColB)
            NEW_CURVE(13, TFHFCurveObjectLightColA)
            NEW_CURVE(14, TFHFCurveObjectLightPointCutoff)
            NEW_CURVE(15, TFHFCurveObjectPolygonBlendWeight)
            NEW_CURVE(16, TFHFCurveMaterialTextureIndex)
            NEW_CURVE(17, TFHFCurveMaterialTextureTilingU)
            NEW_CURVE(18, TFHFCurveMaterialTextureTilingV)
            NEW_CURVE(19, TFHFCurveMaterialTextureOffsetU)
            NEW_CURVE(20, TFHFCurveMaterialTextureOffsetV)
            NEW_CURVE(21, TFHFCurveMaterialTextureRotation)
            NEW_CURVE(25, TFHFCurveMaterialColorA)
            NEW_CURVE(24, TFHFCurveMaterialColorB)
            NEW_CURVE(23, TFHFCurveMaterialColorG)
            NEW_CURVE(22, TFHFCurveMaterialColorR)
        }
        if (curve == 0) {
            while (true) {}
        }
        mCurves[i] = curve;
        curve->Load(stream, heap);
        f32 end = curve->GetEndTime();
        mEndTime = mEndTime > end ? mEndTime : end;
    }
}

void TFHNodeAnimation::CalcInstanceSize(u32* heap) {
    *heap += sizeof(TFHSubstNodeAnimation);
    TFHSubstNodeAnimation::CalcSize(heap, this);
}

void* TFHNodeAnimation::CreateInstance(u32* heap, TFHModelSubstance* owner) {
    TFHSubstNodeAnimation* inst = new (heap) TFHSubstNodeAnimation(this, heap);
    if (inst != 0 && !(inst->mFlags & 1)) {
        inst->~TFHSubstNodeAnimation();
        inst = 0;
    }
    return inst;
}

#define CURVE_SIZE(id, cls)                \
    case id:                               \
        *size += sizeof(cls);              \
        cls::CalcSize(size, stream);       \
        break;

void TFHNodeAnimation::CalcSize(u32* size, DataStream* stream) {
    TFHNode::CalcSize(size, stream);
    u32 count;
    stream->Read(&count, 4);
    *size += (count * sizeof(TFHFCurve*) + 3) & ~3;
    for (u32 i = 0; i < count; i++) {
        u32 type;
        stream->Read(&type, 4);
        switch (type) {
            CURVE_SIZE(0, TFHFCurveTransformPosX)
            CURVE_SIZE(1, TFHFCurveTransformPosY)
            CURVE_SIZE(2, TFHFCurveTransformPosZ)
            CURVE_SIZE(3, TFHFCurveTransformRotationX)
            CURVE_SIZE(4, TFHFCurveTransformRotationY)
            CURVE_SIZE(5, TFHFCurveTransformRotationZ)
            CURVE_SIZE(6, TFHFCurveTransformScaleX)
            CURVE_SIZE(7, TFHFCurveTransformScaleY)
            CURVE_SIZE(8, TFHFCurveTransformScaleZ)
            CURVE_SIZE(9, TFHFCurveTransformVisibility)
            CURVE_SIZE(10, TFHFCurveObjectLightColR)
            CURVE_SIZE(11, TFHFCurveObjectLightColG)
            CURVE_SIZE(12, TFHFCurveObjectLightColB)
            CURVE_SIZE(13, TFHFCurveObjectLightColA)
            CURVE_SIZE(14, TFHFCurveObjectLightPointCutoff)
            CURVE_SIZE(15, TFHFCurveObjectPolygonBlendWeight)
            CURVE_SIZE(16, TFHFCurveMaterialTextureIndex)
            CURVE_SIZE(17, TFHFCurveMaterialTextureTilingU)
            CURVE_SIZE(18, TFHFCurveMaterialTextureTilingV)
            CURVE_SIZE(19, TFHFCurveMaterialTextureOffsetU)
            CURVE_SIZE(20, TFHFCurveMaterialTextureOffsetV)
            CURVE_SIZE(21, TFHFCurveMaterialTextureRotation)
            CURVE_SIZE(25, TFHFCurveMaterialColorA)
            CURVE_SIZE(24, TFHFCurveMaterialColorB)
            CURVE_SIZE(23, TFHFCurveMaterialColorG)
            CURVE_SIZE(22, TFHFCurveMaterialColorR)
        }
    }
}
