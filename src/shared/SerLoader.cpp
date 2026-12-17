// The zone map (alone/server/client SerLoader.cpp; Camera.h's CameraField):
// a zone's objects, the following camera, the ground mesh (cells of
// triangles on the x/z plane) and the walls, loaded from the zone's files
// by the LoadFile methods, and the ground and wall queries the creatures
// use. Names are placeholders.
// Every function is compiled in every module; the REL linker drops the
// unreferenced ones (so each module's .text has a different subset, but all
// share the same .rodata), as FieldLoadFromMemory in all three.
// NONMATCHING: register allocation in FieldBlocked, LoadFile4-6,
// LoadObjects, IsBlocked and the area pickers; FieldDirOffset's
// last integer register swap (dir vs the pool base).
// Tried 2026-12-14, no gain:
// - RouteAtSpot and RouteCrossesMarker: the original loads the field's array
//   pointer before saving lr (RouteInArea, exact, doesn't). Pointer locals,
//   `base + i`, references, if/return forms and a u32 index all leave it.
// - RouteAreaRandomPoint: the original indexes the triangle list in bytes
//   (i*6 + j*2). `&tris[i * 3]`, pointer arithmetic and a {u16 v[3]} struct
//   all score lower; reusing verts/tris in the second loop gains 0.4.
//   (2026-12-16: the original loads verts/tris afresh before the second
//   loop, as the scoped locals now do; the i*6 + j*2 indexing remains.)
// - IsBlocked: the original loads a wall triangle's three indices before
//   the first store but then indexes with lfsx (index*8 + 4); index locals
//   give the early loads but add+lfs. Inline tri[k], const, f32* views and
//   vertex pointers don't give both. The edge loop's lhzx (i*4 + 2) also
//   remains (u32/u16 counters, 2*i, index locals: no gain).
// Tried 2026-12-16, no gain:
// - FindGround: an int copy of the cached triangle (or pushing it through an
//   int-taking inline) gives the original's extsh and 97.36 -> 97.92, but the
//   registers stay permuted (the original colours t first, like an inline
//   parameter); a shared per-triangle inline restructures it (79%).
// - FieldGround: only the FindGround argument loads are scheduled differently;
//   a verts/count local or moving the *cell store doesn't reorder them.
// - RouteNextGate: n, i and the constant-pool base are coloured differently;
//   int n/i, RouteNodeCount16, an explicit sum and reordering the prologue
//   statements all score the same or lower.
// - IsBlocked: the original indexes edges with byte offsets (lhzx); index
//   locals, Vec3 pointers and reordering the from/to copies score lower.
#include "types.h"
#include "game/common.h"
#include "game/Camera.h"
#include "game/Random.h"
#include "game/Angle.h"
extern "C" double sin(double x);
extern "C" double cos(double x);
#include "game/main/SerLoader.h"
#include "game/main/TFHFCurve.h"
#include "game/main/TFHSubstNode.h"

#define HANG() while (true) {}

// Unreferenced in this unit; kept as in the original (see HostRodata.h).
static const u32 sZoneSizes[8] = {0x6000, 0x6000, 0xC000, 0x4000, 0x10000, 0x4000, 0x14000, 0xC000};

bool InTriangleXZ(const Vec3* p, const Vec3* a, const Vec3* b, const Vec3* c);
f32 PlaneHeight(const Vec3* pos, const Vec3* a, const Vec3* b, const Vec3* c);

extern "C" {
void* fn_800182A8(int heap, u32 size); // heap alloc
TFHModelSubstance* fn_80036FB8(u32 id, void* block, u32 size, int a); // loads a model
int fn_80037130(TFHModelSubstance* model);
void fn_800370C8(TFHModelSubstance* model); // frees a model
void fn_80037360(void* anim);               // frees an animation
void fn_80036DA8(u32 key);
void fn_8002EAC8(int texture);
void fn_80008E84(Vec3* out, const Vec2* in); // (x, 0, y) from a Vec2
}

// The following camera's model release (unk_0172C4.cpp).
#if defined(MODULE_ALONE)
extern "C" void fn_2_18950(CameraFollow* f);
#define FollowFree fn_2_18950
#elif defined(MODULE_CLIENT)
extern "C" void fn_3_17424(CameraFollow* f);
#define FollowFree fn_3_17424
#else
extern "C" void fn_4_12D10(CameraFollow* f);
#define FollowFree fn_4_12D10
#endif

// Names the other units call these by.
#if defined(MODULE_ALONE)
#define FieldCellAttr fn_2_14900
#define FieldGround fn_2_14984
#elif defined(MODULE_CLIENT)
#define FieldCellAttr fn_3_13FC4
#define FieldGround fn_3_14048
#else
#define FieldCellAttr fn_4_FA30
#define FieldGround fn_4_FAB4
#endif

#ifdef MODULE_CLIENT
#define FieldMark fn_3_16A18
extern "C" u8 FieldMark(CameraField* f, u16 node, Vec2* pos);
#define FieldBlocked fn_3_139D4
extern "C" u8 FieldBlocked(CameraField* field, Vec3* pos, s16* cache, int count, f32 radius);
#endif

#if defined(MODULE_ALONE)
#define FieldHideObject fn_2_162B8
#define FieldShowObject fn_2_1641C
#elif defined(MODULE_CLIENT)
#define FieldHideObject fn_3_15764
#define FieldShowObject fn_3_158C8
#else
#define FieldHideObject fn_4_10C6C
#define FieldShowObject fn_4_10DD0
#endif

#if defined(MODULE_ALONE)
#define RouteNodeAt fn_2_17B68
#elif defined(MODULE_CLIENT)
#define RouteNodeAt fn_3_16AB0
#endif
extern "C" u16 RouteNodeAt(CameraField* f, const Vec2* pos);

#if defined(MODULE_ALONE)
#define RouteWalk fn_2_16ECC
#define RouteFirstGate fn_2_16F78
#define RouteNextGate fn_2_16FB4
#elif defined(MODULE_CLIENT)
#define RouteWalk fn_3_162E8
#define RouteFirstGate fn_3_16394
#define RouteNextGate fn_3_163D0
#else
#define RouteWalk fn_4_11730
#define RouteFirstGate fn_4_117DC
#define RouteNextGate fn_4_11818
#endif
struct RouteGates;

extern "C" {
void RouteWalk(CameraField* f, const Vec2* pos, s8 dir, RouteGates* gates, f32 radius, f32 speed);
u16 RouteFirstGate(CameraField* f, const Vec2* from, const Vec2* to, s8 dir, f32* t, RouteGates* gates, f32 radius,
                   f32 speed);
u16 RouteNextGate(CameraField* f, u16 node, const Vec2* from, const Vec2* to, s8 dir, f32* t, RouteGates* gates,
                  f32 radius, f32 speed);
void FieldHideObject(CameraField* f, u16 i);
void FieldShowObject(CameraField* f, u16 i, u8 setTime, int time);
u8 FieldCellAttr(CameraField* field, const Vec2* pos, s16* cache);
f32 FieldGround(CameraField* field, const Vec3* pos, s16* cache, int* cell);
}

CameraField::CameraField() {
    mLoaded = 0;
    mCellCount = 0;
    mVerts = 0;
    mCells = 0;
    mEdges = 0;
    mMeshSize = 0;
    mHead.mObjectCount = 0;
    mObjects = 0;
    CF_M10C = 0;
    CF_MODELS[0] = 0;
    CF_MODELS[1] = 0;
    CF_MODELS[2] = 0;
    CF_MODELS[3] = 0;
    mWallInfo.mWallCount = 0;
    mWallInfo.mWallSize = 0;
    mWalls = 0;
    mRoute.mPointCount = 0;
    mRoute.mMarkerCount = 0;
    mRoute.mAreaCount = 0;
    mRoute.mSpotCount = 0;
    mRoute.mLinkCount = 0;
    mRoute.mPoints = 0;
    mRoute.mMarkers = 0;
    mRoute.mAreas = 0;
    mRoute.mSpots = 0;
    mRoute.mLinks = 0;
    mRoute.mLinkOf = 0;
    mRoute.mNodes = 0;
    mRoute.mRouteSize = 0;
}

CameraField::~CameraField() {
}

// Names the other units call these by.
#if defined(MODULE_ALONE)
#define FieldSetSkyColor0 fn_2_18410
#define FieldSetSkyColor1 fn_2_18450
#define FieldSetSkyColor2 fn_2_18490
#define FieldSetSkyColor3 fn_2_184D0
#define FieldSkyColor0 fn_2_18510
#define FieldSkyColor1 fn_2_18534
#define FieldSkyColor2 fn_2_18558
#define FieldSkyColor3 fn_2_1857C
#define FollowSetup fn_2_185A0
#define FollowSetup2 fn_2_18658
#elif defined(MODULE_CLIENT)
#define FieldSetSkyColor0 fn_3_16EE4
#define FieldSetSkyColor1 fn_3_16F24
#define FieldSetSkyColor2 fn_3_16F64
#define FieldSetSkyColor3 fn_3_16FA4
#define FieldSkyColor0 fn_3_16FE4
#define FieldSkyColor1 fn_3_17008
#define FieldSkyColor2 fn_3_1702C
#define FieldSkyColor3 fn_3_17050
#define FollowSetup fn_3_17074
#define FollowSetup2 fn_3_1712C
#endif
struct SkyColor;
extern "C" {
void FieldSetSkyColor0(CameraField* f, const SkyColor* c);
void FieldSetSkyColor1(CameraField* f, const SkyColor* c);
void FieldSetSkyColor2(CameraField* f, const SkyColor* c);
void FieldSetSkyColor3(CameraField* f, const SkyColor* c);
SkyColor* FieldSkyColor0(CameraField* f);
SkyColor* FieldSkyColor1(CameraField* f);
SkyColor* FieldSkyColor2(CameraField* f);
SkyColor* FieldSkyColor3(CameraField* f);
void FollowSetup(CameraField* f, f32 hour);
void FollowSetup2(CameraField* f);
}

// Loads the sky models (alone and client).
void FieldLoadSky(CameraField* f);

static inline u8* NodeOf(TFHModelSubstance* m, u32 i) {
    return (u8*)m->GetNode(i);
}

void FieldLoadSky(CameraField* f) {
    f->CF_MODELS[0] = fn_80036FB8(0x70000005, 0, 0, 5);
    if (f->CF_MODELS[0] == 0) {
        HANG();
    }
    fn_80037130(f->CF_MODELS[0]);
    FollowSetup(f, 0.0f);
    f->CF_MODELS[1] = fn_80036FB8(0x70000006, 0, 0, 5);
    if (f->CF_MODELS[1] == 0) {
        HANG();
    }
    fn_80037130(f->CF_MODELS[1]);
    NodeOf(f->CF_MODELS[0], 2)[0x10] = 1;
    NodeOf(f->CF_MODELS[1], 1)[0x10] = 1;
    f->CF_MODELS[2] = fn_80036FB8(0x70000005, 0, 0, 5);
    if (f->CF_MODELS[2] == 0) {
        HANG();
    }
    fn_80037130(f->CF_MODELS[2]);
    FollowSetup2(f);
    f->CF_MODELS[3] = fn_80036FB8(0x70000006, 0, 0, 5);
    if (f->CF_MODELS[3] == 0) {
        HANG();
    }
    fn_80037130(f->CF_MODELS[3]);
    NodeOf(f->CF_MODELS[2], 2)[0x10] = 2;
    NodeOf(f->CF_MODELS[3], 1)[0x10] = 2;
}

void FieldFreeTextures() {
    fn_8002EAC8(0xE);
    fn_8002EAC8(0xF);
}

void CameraField::Release() {
    mLoaded = 0;
    if (mVertCount != 0) {
        for (u32 i = 0; i < mCellCount; i++) {
            if (mCells != 0) {
                FieldCell* c = &mCells[i];
                if (c->mTriCount != 0) {
                    fn_80018378(c->mTris);
                    mCells[i].mTris = 0;
                    fn_80018378(mCells[i].mAttrs);
                    mCells[i].mAttrs = 0;
                    mCells[i].mTriCount = 0;
                }
            }
        }
        mCellCount = 0;
        if (mEdges != 0) {
            fn_80018378(mEdges);
        }
        mEdges = 0;
        if (mCells != 0) {
            fn_80018378(mCells);
            mCells = 0;
        }
        if (mVerts != 0) {
            fn_80018378(mVerts);
            mVerts = 0;
        }
    }
    mVertCount = 0;
    if (mObjects != 0) {
        for (u32 i = 0; i < mHead.mObjectCount; i++) {
            if (mObjects[i].mModel != 0) {
                fn_800370C8(mObjects[i].mModel);
                mObjects[i].mModel = 0;
            }
            if (mObjects[i].mAnim != 0) {
                fn_80037360(mObjects[i].mAnim);
                mObjects[i].mAnim = 0;
            }
        }
        for (u32 i = 0; i < mHead.mObjectCount; i++) {
            if (mObjects[i].mModelId != 0xFFFFFFFF) {
                fn_80036DA8(mObjects[i].mModelId);
            }
            if (mObjects[i].mAnimId != 0xFFFFFFFF) {
                fn_80036DA8(mObjects[i].mAnimId);
            }
        }
        fn_80018378(mObjects);
        mObjects = 0;
    }
    mHead.mObjectCount = 0;
    if (CF_MODELS[0] != 0) {
        fn_800370C8(CF_MODELS[0]);
        CF_MODELS[0] = 0;
    }
    if (CF_MODELS[1] != 0) {
        fn_800370C8(CF_MODELS[1]);
        CF_MODELS[1] = 0;
    }
    if (CF_MODELS[2] != 0) {
        fn_800370C8(CF_MODELS[2]);
        CF_MODELS[2] = 0;
    }
    if (CF_MODELS[3] != 0) {
        fn_800370C8(CF_MODELS[3]);
        CF_MODELS[3] = 0;
    }
    CF_MODELS[0] = 0;
    CF_MODELS[1] = 0;
    CF_MODELS[2] = 0;
    CF_MODELS[3] = 0;
    FollowFree(&mHead.mFollow);
    if (mWalls != 0) {
        for (u32 i = 0; i < mWallInfo.mWallCount; i++) {
            fn_80018378(mWalls[i].mVerts);
            mWalls[i].mVerts = 0;
            fn_80018378(mWalls[i].mTris);
            mWalls[i].mTris = 0;
        }
        mWallInfo.mWallCount = 0;
        fn_80018378(mWalls);
        mWalls = 0;
    }
    if (mRoute.mPointCount != 0) {
        fn_80018378(mRoute.mPoints);
        mRoute.mPoints = 0;
        mRoute.mPointCount = 0;
    }
    if (mRoute.mMarkerCount != 0) {
        fn_80018378(mRoute.mMarkers);
        mRoute.mMarkers = 0;
        mRoute.mMarkerCount = 0;
    }
    if (mRoute.mAreaCount != 0) {
        for (int i = 0; i < mRoute.mAreaCount; i++) {
            fn_80018378(mRoute.mAreas[i].mVerts);
            mRoute.mAreas[i].mVerts = 0;
            fn_80018378(mRoute.mAreas[i].mTris);
            mRoute.mAreas[i].mTris = 0;
        }
        fn_80018378(mRoute.mAreas);
        mRoute.mAreas = 0;
        mRoute.mAreaCount = 0;
    }
    if (mRoute.mSpotCount != 0) {
        fn_80018378(mRoute.mSpots);
        mRoute.mSpots = 0;
        mRoute.mSpotCount = 0;
    }
    if (mRoute.mLinkCount != 0) {
        fn_80018378(mRoute.mLinks);
        fn_80018378(mRoute.mLinkOf);
        mRoute.mLinks = 0;
        mRoute.mLinkOf = 0;
        mRoute.mLinkCount = 0;
    }
    if (mRoute.mNodes != 0) {
        fn_80018378(mRoute.mNodes);
        mRoute.mNodes = 0;
    }
}

// Moves a triangle to the front of a four-entry cache of the last hits.
void FieldCachePush(s16 tri, s16* cache) {
    for (int i = 1; i < 4; i++) {
        if (tri == cache[i]) {
            cache[i] = cache[0];
            cache[0] = tri;
            return;
        }
    }
    for (int i = 1; i < 4; i++) {
        cache[i - 1] = cache[i];
    }
    cache[0] = tri;
}

// Unreferenced (as in the original's .rodata).
static const f32 sUnkZero[3] = {0.0f, 0.0f, 0.0f};
// The direction ring's scale and step.
static const f32 sDirScale[1] = {2.0f};
static const f32 sDirStep[1] = {0.0625f};

static inline f32 DirComp(int d) {
    f32 v = sDirScale[0] * sDirStep[0];
    v *= (f32)(d - 16);
    if (v < 0.0f) {
        v = -v;
    }
    v -= 1.0f;
    return v;
}

// A direction's (0..31) unit offsets.
void FieldDirOffset(s16 dir, f32* x, f32* z) {
    int dx = dir;
    if (dx > 0x20) {
        HANG();
    }
    *x = DirComp(dx);
    int dz = dx + 0x18;
    if (dz >= 0x20) {
        dz -= 0x20;
    }
    *z = DirComp(dz);
}

// sqrtf's constants (unreferenced here).
static const f64 sSqrtConsts[2] = {0.5, 3.0};

u8 FieldTriAttr(const u8* attrs, s16 tri);

static inline f32 Min3(f32 a, f32 b, f32 c) {
    f32 m = a < b ? a : b;
    return m < c ? m : c;
}

static inline f32 Max3(f32 a, f32 b, f32 c) {
    f32 m = a > b ? a : b;
    return m > c ? m : c;
}

// Whether a circle (pos, radius; tested at count points around it: 1-4, or
// 32) stands on walkable ground clear of the walls.
u8 FieldBlocked(CameraField* field, Vec3* pos, s16* cache, int count, f32 radius) {
    f32 dx, dz;
    int cell;
    Vec3 v[3];
    Vec3 pts[32];
    if ((s8)count > 0x20) {
        HANG();
    }
    Vec3 c = *pos;
    pts[0] = c;
    pts[1] = c;
    pts[2] = c;
    pts[3] = c;
    pts[0].x = c.x + radius;
    pts[1].z = c.z + radius;
    pts[2].x = c.x - radius;
    pts[3].z = c.z - radius;
    if ((s8)count == 0x20) {
        for (int i = 0; i < (s8)count; i++) {
            FieldDirOffset(i, &dx, &dz);
            pts[i] = c;
            pts[i].x += dx * radius;
            pts[i].z += dz * radius;
        }
    }
    cell = 0;
    FieldGround(field, pos, cache, &cell);
    if (cache[0] == -1) {
        return 0;
    }
    if (FieldTriAttr(field->mCells[cell].mAttrs, cache[0]) == 0x10) {
        return 0;
    }
    if (radius != 0.0f) {
        FieldCell* cells = field->mCells;
        for (int i = 0; i < (s8)count; i++) {
            FieldGround(field, &pts[i], cache, &cell);
            if (cache[0] == -1) {
                return 0;
            }
            if (FieldTriAttr(cells[cell].mAttrs, cache[0]) == 0x10) {
                return 0;
            }
        }
    }
    FieldWall* walls = field->mWalls;
    if (walls == 0) {
        return 1;
    }
    f32 minZ = pos->z - radius;
    FieldObject* objs = field->mObjects;
    f32 minX = pos->x - radius;
    u32 objCount = field->mHead.mObjectCount;
    f32 maxZ = pos->z + radius;
    u32 wallCount = field->mWallInfo.mWallCount;
    f32 maxX = pos->x + radius;
    for (u32 i = 0; i < wallCount; i++) {
        FieldWall* w = &walls[i];
        u16 o = w->mObject;
        if (objs == 0) {
            HANG();
        }
        if (o >= objCount) {
            HANG();
        }
        if (!objs[o].HasWalls()) {
            continue;
        }
        if (maxZ < w->mMinZ || minZ > w->mMaxZ || maxX < w->mMinX || minX > w->mMaxX) {
            continue;
        }
        v[0].y = 0.0f;
        v[1].y = 0.0f;
        v[2].y = 0.0f;
        for (int t = 0; t < w->mTriCount; t++) {
            u16* tri = &w->mTris[t * 3];
            Vec2* verts = w->mVerts;
            Vec2* p0 = &verts[tri[0]];
            Vec2* p1 = &verts[tri[1]];
            Vec2* p2 = &verts[tri[2]];
            v[0].x = p0->x;
            v[0].z = p0->y;
            v[1].x = p1->x;
            v[1].z = p1->y;
            v[2].x = p2->x;
            v[2].z = p2->y;
            if (maxZ < Min3(v[0].z, v[1].z, v[2].z)) {
                continue;
            }
            if (minZ > Max3(v[0].z, v[1].z, v[2].z)) {
                continue;
            }
            if (maxX < Min3(v[0].x, v[1].x, v[2].x)) {
                continue;
            }
            if (minX > Max3(v[0].x, v[1].x, v[2].x)) {
                continue;
            }
            if (InTriangleXZ(pos, &v[0], &v[1], &v[2])) {
                return 0;
            }
            for (int j = 0; j < (s8)count; j++) {
                if (InTriangleXZ(&pts[j], &v[0], &v[1], &v[2])) {
                    return 0;
                }
            }
        }
    }
    return 1;
}

// Whether a point is in any of a mesh's triangles (x/z plane).
u8 FieldInTriangles(const Vec2* p, u16 count, u16 vertCount, const Vec2* verts, const u16* tris) {
    Vec3 pt(p->x, 0.0f, p->y);
    Vec3 v[3];
    v[0].y = 0.0f;
    v[1].y = 0.0f;
    v[2].y = 0.0f;
    for (int i = 0; i < count; i++) {
        const Vec2* b = &verts[tris[i * 3 + 1]];
        const Vec2* a = &verts[tris[i * 3 + 0]];
        const Vec2* c = &verts[tris[i * 3 + 2]];
        v[0].x = a->x;
        v[0].z = a->y;
        v[1].x = b->x;
        v[1].z = b->y;
        v[2].x = c->x;
        v[2].z = c->y;
        if (InTriangleXZ(&pt, &v[0], &v[1], &v[2])) {
            return 1;
        }
    }
    return 0;
}

f32 FindGround(const Vec3* pos, u16 count, const Vec3* verts, const u16* tris, s16* cache);

// The ground attribute under a point (0x11: no ground).
u8 FieldCellAttr(CameraField* field, const Vec2* pos, s16* cache) {
    Vec3 p;
    fn_80008E84(&p, pos);
    int cell = 0;
    FieldGround(field, &p, cache, &cell);
    if (cache[0] == -1) {
        return 0x11;
    }
    return FieldTriAttr(field->mCells[cell].mAttrs, cache[0]);
}

// The ground height under a point; cache[0] is the triangle (-1: none).
f32 FieldGround(CameraField* field, const Vec3* pos, s16* cache, int* cell) {
    FieldCell* cells = field->mCells;
    f32 x = pos->x;
    u32 n = field->mCellCount;
    u32 i;
    for (i = 0; i < n; i++) {
        FieldCell* c = &cells[i];
        if (x >= c->mMinX && x <= c->mMaxX && pos->z >= c->mMinZ && pos->z <= c->mMaxZ) {
            *cell = i;
            f32 y = FindGround(pos, c->mTriCount, field->mVerts, c->mTris, cache);
            if (cache[0] != -1) {
                return y;
            }
        }
    }
    if (i == n) {
        FieldCachePush(-1, cache);
    }
    return 0.0f;
}

f32 CameraField::GroundY(const Vec3* pos, f32 fallback) {
    s16 cache[4];
    for (int i = 0; i < 4; i++) {
        cache[i] = -1;
    }
    int cell = 0;
    f32 y = FieldGround(this, pos, cache, &cell);
    if (cache[0] == -1) {
        return fallback;
    }
    return y;
}

bool CameraField::HasGround(const Vec3* pos) {
    s16 cache[4];
    for (int i = 0; i < 4; i++) {
        cache[i] = -1;
    }
    int cell = 0;
    f32 y = FieldGround(this, pos, cache, &cell);
    if (cache[0] != -1) {
        ((Vec3*)pos)->y = y;
    }
    return cache[0] != -1;
}

// The height of the triangle under a point: the cached ones first.
f32 FindGround(const Vec3* pos, u16 count, const Vec3* verts, const u16* tris, s16* cache) {
    int i;
    for (i = 0; i < 4; i++) {
        s16 t = cache[i];
        if (t >= 0 && t < count) {
            const u16* tri = &tris[t * 3];
            const Vec3* a = &verts[tri[0]];
            const Vec3* b = &verts[tri[1]];
            const Vec3* c = &verts[tri[2]];
            if (InTriangleXZ(pos, a, b, c)) {
                FieldCachePush(t, cache);
                if (a->y == b->y && b->y == c->y) {
                    return a->y;
                }
                return PlaneHeight(pos, a, b, c);
            }
        }
    }
    for (i = 0; i < count; i++) {
        const u16* tri = &tris[i * 3];
        const Vec3* a = &verts[tri[0]];
        const Vec3* b = &verts[tri[1]];
        const Vec3* c = &verts[tri[2]];
        if (InTriangleXZ(pos, a, b, c)) {
            FieldCachePush(i, cache);
            if (a->y == b->y && b->y == c->y) {
                return a->y;
            }
            return PlaneHeight(pos, a, b, c);
        }
    }
    FieldCachePush(-1, cache);
    return 0.0f;
}

u8 FieldTriAttr(const u8* attrs, s16 tri) {
    if (tri < 0) {
        return 0x11;
    }
    return attrs[tri];
}

// Loads one of the zone's files from a block in memory. Unused (the REL
// linker drops it); it is where SerLoader's vtable and weak destructor come
// from.
#ifndef LINK_ALL // dead code: the original's linker drops it, and its vtable comes from nowhere
class FieldMemLoader : public SerLoader {
public:
    FieldMemLoader(void* data, u32 size) : SerLoader(0) {
        mData = (u8*)data;
        mSize = size;
    }
    virtual ~FieldMemLoader();
    virtual void Read(void* dst, u32 size);
    virtual bool IsEnd();
    virtual u32 Tell();
    virtual void Seek(int offset, int whence);

    u8* mData;
    u32 mSize;
};

void FieldLoadFromMemory(CameraField* f, int file, void* data, u32 size, int heap) {
    FieldMemLoader loader(data, size);
    switch (file) {
    case 3:
        f->LoadFile3(&loader, heap);
        break;
    case 4:
        f->LoadFile4(&loader, heap);
        break;
    case 5:
        f->LoadFile5(&loader, heap);
        break;
    case 6:
        f->LoadFile6(&loader, heap);
        break;
    }
}
#endif

static const u32 sObjNoWalls[1] = {0x10};
static const u32 sObjUnkMask[1] = {0xFFFFFFFF};
static const u32 sObjDrawn[1] = {0x80000000};


// The objects (file 3; the host's copy reads no models).
void CameraField::LoadFile3(SerLoader* loader, int heap) {
    if (loader == 0) {
        return;
    }
    loader->Read(&mHead.mObjectCount, 4);
    mObjects = (FieldObject*)fn_800182A8(heap, mHead.mObjectCount * sizeof(FieldObject));
    for (u32 i = 0; i < mHead.mObjectCount; i++) {
        FieldObject* o = &mObjects[i];
        o->mModel = 0;
        o->mAnim = 0;
        o->mModelId = 0xFFFFFFFF;
        o->mAnimId = 0xFFFFFFFF;
        o->mFlags = 0;
        u32 model, anim, time;
        loader->Read(&model, 4);
        loader->Read(&anim, 4);
        loader->Read(&time, 4);
        loader->Read(&o->mPos, 0xC);
        loader->Read(&o->mRot, 0xC);
        loader->Read(&o->mScale, 0xC);
        u32 layer, flags;
        loader->Read(&layer, 4);
        loader->Read(&flags, 4);
        o->mFlags = flags;
    }
    if (mObjects == 0) {
        HANG();
    }
    for (u16 i = 0; i < mHead.mObjectCount; i++) {
        FieldObject* objs = mObjects;
        if (objs == 0) {
            HANG_CF();
        }
        if (i >= mHead.mObjectCount) {
            HANG_CF();
        }
        u32& flags = objs[i].mFlags;
        if (flags & 4) {
            flags |= sObjNoWalls[0];
        } else {
            flags &= ~0x10;
        }
    }
}

// A loaded resource (fn_80036D2C): its data and the data's size.
struct ResData {
    u8 unk0[0x10];
    u32 mSize;
};
struct ResEntry {
    ResData* mData;
};

// An object's animation (fn_80037250).
struct FieldAnim {
    u8 unk0[4];
    TFHSubstNodeAnimation* mNode;
    u8 unk8[0x54];
    u32 mSize;
};

extern "C" {
ResEntry* fn_80036D2C(u32 id);
TFHSubstNode* fn_8003AA38(TFHModelSubstance* m, int type);
void fn_8003A9F4(TFHModelSubstance* m, int a);
FieldAnim* fn_80037250(u32 id, void* buffer, u32 size, int align);
void fn_800373BC(FieldAnim* anim);
void fn_800322AC(FieldAnim* anim, TFHModelSubstance* model);
void fn_80037494(FieldAnim* anim);
f32 fn_8001A9D8(Random* r, int lo, int hi);
}

// The models drawn (TFHModelSubstance.cpp's list).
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
    Iterator Find(const T& value) {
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
    bool Remove(const T& value) { return Erase(Find(value)); }

    Node* mHead;
    Node mNodes[N];
};
extern TFHModelList<TFHModelSubstance*, 1> lbl_80461DEC;

static inline u32 ResSize(u32 id) {
    ResEntry* e = fn_80036D2C(id);
    ResData* d = e != 0 ? e->mData : 0;
    return d->mSize;
}

static inline ResData* ResOf(u32 id) {
    ResEntry* e = fn_80036D2C(id);
    return e != 0 ? e->mData : 0;
}

static inline TFHSubstNodeTransform* RootOf(TFHModelSubstance* m) {
    TFHSubstNode** nodes = m->mNodes;
    return nodes != 0 ? (TFHSubstNodeTransform*)nodes[0] : 0;
}

static inline f32 WrapAngle(f32 a) {
    while (a < 0.0f) {
        a += 6.2831855f;
    }
    while (a > 6.2831855f) {
        a -= 6.2831855f;
    }
    return a;
}

// The objects with their models and animations (file 3 for the client).
void CameraField::LoadObjects(SerLoader* loader, int heap) {
    CameraField* f = this;
    if (loader == 0) {
        return;
    }
    loader->Read(&f->mHead.mObjectCount, 4);
    f->mObjects = (FieldObject*)fn_800182A8(heap, f->mHead.mObjectCount * sizeof(FieldObject));
    u32 total = 0;
    f->CF_M10C = 0;
    for (u32 i = 0; i < f->mHead.mObjectCount; i++) {
        FieldObject* o = &f->mObjects[i];
        o->mModel = 0;
        o->mAnim = 0;
        o->mFlags = 0;
        u32 model, anim;
        f32 time;
        loader->Read(&model, 4);
        loader->Read(&anim, 4);
        loader->Read(&time, 4);
        loader->Read(&o->mPos, 0xC);
        loader->Read(&o->mRot, 0xC);
        loader->Read(&o->mScale, 0xC);
        u32 layer, flags;
        loader->Read(&layer, 4);
        loader->Read(&flags, 4);
        if (flags & 4) {
            flags |= sObjDrawn[0];
        }
        o->mFlags = flags;
        o->m14 = time;
        if (model == 0xFFFFFFFF) {
            HANG();
        }
        o->mModelId = model;
        o->mAnimId = anim;
        o->mModel = fn_80036FB8(model, 0, 0, 5);
        u8 animated = 0;
        if (o->mModel != 0 && fn_8003AA38(o->mModel, 2) != 0) {
            animated = 1;
        }
        bool newModel = o->mModel != 0;
        bool newAnim = anim != 0xFFFFFFFF;
        for (u32 j = 0; j < i; j++) {
            FieldObject* p = &f->mObjects[j];
            if (model == p->mModelId) {
                newModel = 0;
            }
            if (anim == p->mAnimId) {
                newAnim = 0;
            }
        }
        if (newModel) {
            total += ResSize(model);
        }
        if (newAnim && ResOf(anim) != 0) {
            total += ResSize(anim);
        }
        if (o->mModel == 0 || fn_80037130(o->mModel) < 0) {
            continue;
        }
        total += *(u32*)((u8*)o->mModel + 0x10);
        *(Vec3*)&RootOf(o->mModel)->mPos = Vec3(o->mPos.x, o->mPos.y, o->mPos.z);
        Vec3 rot(o->mRot.x, o->mRot.y, o->mRot.z);
        TFHSubstNodeTransform* root = RootOf(o->mModel);
        *(Vec3*)&root->mRot = rot;
        root->mRot.x = WrapAngle(root->mRot.x);
        root->mRot.y = WrapAngle(root->mRot.y);
        root->mRot.z = WrapAngle(root->mRot.z);
        *(Vec3*)&RootOf(o->mModel)->mScale = Vec3(o->mScale.x, o->mScale.y, o->mScale.z);
        o->mModel->mLightMask = 2;
        if (flags & 2) {
            fn_8003A9F4(o->mModel, 1);
        } else {
            fn_8003A9F4(o->mModel, 0);
        }
        layer -= 1000;
        RootOf(o->mModel)->SetLayer(layer);
        if (anim != 0xFFFFFFFF) {
            o->mAnim = fn_80037250(anim, 0, 0, 5);
            FieldAnim* a = (FieldAnim*)o->mAnim;
            if (a != 0) {
                if (newAnim) {
                    total += a->mSize;
                }
                fn_800373BC(a);
                fn_800322AC((FieldAnim*)o->mAnim, o->mModel);
                if (animated) {
                    ((FieldAnim*)o->mAnim)->mNode->mLoop = 0;
                } else {
                    ((FieldAnim*)o->mAnim)->mNode->mLoop = 1;
                }
                if (flags & 1) {
                    f32 t = fn_8001A9D8(&lbl_801ACAA4, 0, (int)(1000.0f * *(f32*)((u8*)((FieldAnim*)o->mAnim)->mNode->mNode + 0x14))) / 1000.0f;
                    TFHSubstNodeAnimation* n = ((FieldAnim*)o->mAnim)->mNode;
                    n->mTime = t;
                    n->WrapTime();
                } else {
                    TFHSubstNodeAnimation* n = ((FieldAnim*)o->mAnim)->mNode;
                    n->mTime = time;
                    n->WrapTime();
                }
            }
        }
        if (flags & 4) {
            if (o->mModel != 0) {
                lbl_80461DEC.Remove(o->mModel);
            }
            if (o->mAnim != 0) {
                fn_80037494((FieldAnim*)o->mAnim);
            }
        }
    }
    f->CF_M10C = total;
    if (f->mObjects == 0) {
        HANG();
    }
    for (u16 i = 0; i < f->mHead.mObjectCount; i++) {
        u32& flags = f->GetObject(i)->mFlags;
        if (flags & 4) {
            flags |= sObjNoWalls[0];
        } else {
            flags &= ~0x10;
        }
    }
}

// The following camera's model list (unk_0172C4.cpp).
#if defined(MODULE_ALONE)
#define FollowAdd fn_2_18B48
#define FollowRemove fn_2_18B90
#elif defined(MODULE_CLIENT)
#define FollowAdd fn_3_1761C
#define FollowRemove fn_3_17664
#else
#define FollowAdd fn_4_12D64
#define FollowRemove fn_4_12DAC
#endif
extern "C" {
void FollowAdd(CameraFollow* f, TFHModelSubstance* model);
void FollowRemove(CameraFollow* f, TFHModelSubstance* model);
}

extern s32 lbl_804D6DA4; // nonzero: two players

static inline u32 RouteNodeCount(CameraField* f) {
    return f->mRoute.mPointCount + f->mRoute.mMarkerCount + f->mRoute.mAreaCount + f->mRoute.mSpotCount;
}

// The same total narrowed to u16 (the route walkers).
static inline u16 RouteNodeCount16(CameraField* f) {
    return f->mRoute.mPointCount + f->mRoute.mMarkerCount + f->mRoute.mAreaCount + f->mRoute.mSpotCount;
}

// The route data (file 6). The file has three variants of each part (both
// modes, one player, two players); those of the other mode are skipped.
void CameraField::LoadFile6(SerLoader* loader, int heap) {
    if (loader == 0) {
        return;
    }
    u8 buf[0x200];
    u16 counts[4][3];
    RouteMarker skip;
    u16 linkCounts[3];
    s8 maskOne[3] = {1, 1, 0};
    s8 maskTwo[3] = {1, 0, 1};
    f32 skipF;
    u16 triCount, vertCount;
    u16 skip0, skip1, skip2;
    s8* mask = maskTwo;
    if (lbl_804D6DA4 == 0) {
        mask = maskOne;
    }
    u32 total = 0x2C;
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 3; j++) {
            loader->Read(&counts[i][j], 2);
        }
    }
    u16* totals[4] = {&mRoute.mPointCount, &mRoute.mMarkerCount, &mRoute.mAreaCount, &mRoute.mSpotCount};
    for (int i = 0; i < 4; i++) {
        *totals[i] = 0;
        for (int j = 0; j < 3; j++) {
            if (mask[j]) {
                *totals[i] += counts[i][j];
            }
        }
    }
    mRoute.mNodes = 0;
    u32 size;
    u16 n = RouteNodeCount(this);
    if (n != 0) {
        size = n * sizeof(RouteNode);
        mRoute.mNodes = (RouteNode*)fn_800182A8(heap, size);
        total += size;
        for (int i = 0; i < n; i++) {
            mRoute.mNodes[i].mUsed = 0;
        }
    }
    mRoute.mPoints = 0;
    if (mRoute.mPointCount != 0) {
        u32 size = (u16)(mRoute.mPointCount * sizeof(Vec2));
        mRoute.mPoints = (Vec2*)fn_800182A8(heap, size);
        total += size;
        if (mRoute.mPoints == 0) {
            HANG();
        }
    }
    int k = 0;
    for (int j = 0; j < 3; j++) {
        for (int i = 0; i < counts[0][j]; i++) {
            if (mask[j]) {
                loader->Read(&mRoute.mPoints[k].x, 4);
                loader->Read(&mRoute.mPoints[k].y, 4);
                k++;
            } else {
                loader->Read(&skipF, 4);
                loader->Read(&skipF, 4);
            }
        }
    }
    if (k != mRoute.mPointCount) {
        HANG();
    }
    mRoute.mMarkers = 0;
    if (mRoute.mMarkerCount != 0) {
        u32 size = (u16)(mRoute.mMarkerCount * sizeof(RouteMarker));
        mRoute.mMarkers = (RouteMarker*)fn_800182A8(heap, size);
        total += size;
        if (mRoute.mMarkers == 0) {
            HANG();
        }
    }
    k = 0;
    for (int j = 0; j < 3; j++) {
        for (int i = 0; i < counts[1][j]; i++) {
            if (mask[j]) {
                loader->Read(&mRoute.mMarkers[k].m00, 4);
                loader->Read(&mRoute.mMarkers[k].m04, 4);
                loader->Read(&mRoute.mMarkers[k].m08, 4);
                loader->Read(&mRoute.mMarkers[k].m0C, 4);
                loader->Read(&mRoute.mMarkers[k].m10, 1);
                k++;
            } else {
                loader->Read(&skip.m00, 4);
                loader->Read(&skip.m04, 4);
                loader->Read(&skip.m08, 4);
                loader->Read(&skip.m0C, 4);
                loader->Read(&skip.m10, 1);
            }
        }
    }
    if (k != mRoute.mMarkerCount) {
        HANG();
    }
    mRoute.mAreas = 0;
    if (mRoute.mAreaCount != 0) {
        u32 size = (u16)(mRoute.mAreaCount * sizeof(RouteArea));
        mRoute.mAreas = (RouteArea*)fn_800182A8(heap, size);
        total += size;
        if (mRoute.mAreas == 0) {
            HANG();
        }
    }
    k = 0;
    for (int j = 0; j < 3; j++) {
        for (int i = 0; i < counts[2][j]; i++) {
            loader->Read(&vertCount, 2);
            loader->Read(&triCount, 2);
            if (mask[j]) {
                mRoute.mAreas[k].mVertCount = vertCount;
                mRoute.mAreas[k].mTriCount = triCount;
                u16 vertSize = vertCount * sizeof(Vec2);
                mRoute.mAreas[k].mVerts = (Vec2*)fn_800182A8(heap, vertSize);
                total += vertSize;
                if (mRoute.mAreas[k].mVerts == 0) {
                    HANG();
                }
                loader->Read(mRoute.mAreas[k].mVerts, vertSize);
                u16 triSize = triCount * 6;
                mRoute.mAreas[k].mTris = (u16*)fn_800182A8(heap, triSize);
                total += triSize;
                if (mRoute.mAreas[k].mTris == 0) {
                    HANG();
                }
                loader->Read(mRoute.mAreas[k].mTris, triSize);
                k++;
            } else {
                u16 len = vertCount * sizeof(Vec2);
                if (len >= sizeof(buf)) {
                    HANG();
                }
                loader->Read(buf, len);
                len = triCount * 6;
                if (len >= sizeof(buf)) {
                    HANG();
                }
                loader->Read(buf, len);
            }
        }
    }
    if (k != mRoute.mAreaCount) {
        HANG();
    }
    mRoute.mSpots = 0;
    if (mRoute.mSpotCount != 0) {
        u32 size = (u16)(mRoute.mSpotCount * sizeof(Vec3));
        mRoute.mSpots = (Vec3*)fn_800182A8(heap, size);
        total += size;
        if (mRoute.mSpots == 0) {
            HANG();
        }
    }
    k = 0;
    for (int j = 0; j < 3; j++) {
        for (int i = 0; i < counts[3][j]; i++) {
            if (mask[j]) {
                loader->Read(&mRoute.mSpots[k], 0xC);
                k++;
            } else {
                loader->Read(buf, 0xC);
            }
        }
    }
    if (k != mRoute.mSpotCount) {
        HANG();
    }
    mRoute.mLinkCount = 0;
    for (int j = 0; j < 3; j++) {
        loader->Read(&linkCounts[j], 2);
        if (mask[j]) {
            mRoute.mLinkCount += linkCounts[j];
        }
    }
    if (mRoute.mLinkCount != 0) {
        u32 size = (u16)(mRoute.mLinkCount * 6);
        mRoute.mLinks = (u16*)fn_800182A8(heap, size);
        total += size;
        if (mRoute.mLinks == 0) {
            HANG();
        }
    }
    k = 0;
    int at = 0;
    for (int j = 0; j < 3; j++) {
        for (int i = 0; i < linkCounts[j]; i++) {
            u8 read = 0;
            if (j == 0 || j == 2) {
                if (lbl_804D6DA4 == 0) {
                    loader->Read(&skip0, 2);
                    loader->Read(&skip1, 2);
                    loader->Read(&skip2, 2);
                } else {
                    loader->Read(&mRoute.mLinks[at], 2);
                    loader->Read(&mRoute.mLinks[at] + 1, 2);
                    loader->Read(&mRoute.mLinks[at] + 2, 2);
                    read = 1;
                }
            }
            if (j == 0 || j == 1) {
                if (lbl_804D6DA4 == 0) {
                    loader->Read(&mRoute.mLinks[at], 2);
                    loader->Read(&mRoute.mLinks[at] + 1, 2);
                    loader->Read(&mRoute.mLinks[at] + 2, 2);
                    read = 1;
                } else {
                    loader->Read(&skip0, 2);
                    loader->Read(&skip1, 2);
                    loader->Read(&skip2, 2);
                }
            }
            if (read) {
                u16 node = mRoute.mLinks[at];
                if (node >= RouteNodeCount(this)) {
                    HANG();
                }
                mRoute.mNodes[node].mUsed = 1;
                k++;
                mRoute.mNodes[mRoute.mLinks[at]].mKind = 2;
                at += 3;
            }
        }
    }
    if (k != mRoute.mLinkCount) {
        HANG();
    }
    if (mRoute.mLinkCount != 0) {
        u32 size = (u16)(RouteNodeCount(this) * 2);
        mRoute.mLinkOf = (u16*)fn_800182A8(heap, size);
        total += size;
        if (mRoute.mLinkOf == 0) {
            HANG();
        }
        for (u32 i = 0; i < RouteNodeCount(this); i++) {
            mRoute.mLinkOf[i] = 0xFFFF;
        }
        for (int i = 0; i < mRoute.mLinkCount; i++) {
            u16 node = mRoute.mLinks[i * 3];
            if (node >= RouteNodeCount(this)) {
                HANG();
            }
            mRoute.mLinkOf[node] = i;
        }
    }
    mRoute.mRouteSize = total;
}

// Hides an object: off the draw list and out of the camera's models.
void FieldHideObject(CameraField* f, u16 i) {
    if (f->mObjects == 0) {
        HANG_CF();
    }
    if (i >= f->mHead.mObjectCount) {
        HANG_CF();
    }
    FieldObject* o = &f->mObjects[i];
    if (o->mFlags & 4) {
        return;
    }
    if (o->mModel != 0) {
        lbl_80461DEC.Remove(o->mModel);
        if (fn_8003AA38(o->mModel, 2) != 0) {
            FollowRemove(&f->mHead.mFollow, o->mModel);
        }
    }
    if (o->mAnim != 0) {
        fn_80037494((FieldAnim*)o->mAnim);
    }
    o->mFlags |= 0x14;
}

// Shows an object again (at the given animation time if setTime).
void FieldShowObject(CameraField* f, u16 i, u8 setTime, int time) {
    FieldObject* o = f->GetObject(i);
    if (!(o->mFlags & 4)) {
        return;
    }
    if (o->mModel != 0) {
        fn_80037130(o->mModel);
        if (fn_8003AA38(o->mModel, 2) != 0) {
            FollowAdd(&f->mHead.mFollow, o->mModel);
        }
    }
    if (o->mAnim != 0) {
        fn_800373BC((FieldAnim*)o->mAnim);
        if (o->mFlags & 1) {
            f32 ms = fn_8001A9D8(&lbl_801ACAA4, 0, (int)(1000.0f * *(f32*)((u8*)((FieldAnim*)o->mAnim)->mNode->mNode + 0x14)));
            TFHSubstNodeAnimation* n = ((FieldAnim*)o->mAnim)->mNode;
            n->mTime = ms / 1000.0f;
            n->WrapTime();
        } else {
            TFHSubstNodeAnimation* n = ((FieldAnim*)o->mAnim)->mNode;
            n->mTime = o->m14;
            n->WrapTime();
        }
        if (setTime) {
            TFHSubstNodeAnimation* n = ((FieldAnim*)o->mAnim)->mNode;
            n->mTime = (f32)time;
            n->WrapTime();
        }
    }
    o->mFlags &= ~0x14;
}

static const u32 sObjHidden[1] = {8};

// Shows or hides all the objects' models.
void FieldSetVisible(CameraField* f, u8 on) {
    FieldObject* objs = f->mObjects;
    if (objs == 0) {
        return;
    }
    u32 n = f->mHead.mObjectCount;
    for (u32 i = 0; i < n; i++) {
        FieldObject* o = &objs[i];
        if (on) {
            if (o->mFlags & 8) {
                if (o->mModel != 0) {
                    RootOf(o->mModel)->mVisible = on;
                }
                o->mFlags &= ~8;
            }
        } else if (!(o->mFlags & 8)) {
            if (o->mModel != 0) {
                RootOf(o->mModel)->mVisible = on;
            }
            o->mFlags |= sObjHidden[0];
        }
    }
}

void FieldSetAnimSpeed(CameraField* f, u16 i, f32 speed) {
    FieldAnim* a = (FieldAnim*)f->GetObject(i)->mAnim;
    if (a != 0) {
        a->mNode->mSpeed = speed;
    }
}

void FieldSetAnimSpeeds(CameraField* f, f32 speed) {
    FieldObject* objs = f->mObjects;
    if (objs == 0) {
        return;
    }
    u32 n = f->mHead.mObjectCount;
    for (u32 i = 0; i < n; i++) {
        FieldAnim* a = (FieldAnim*)objs[i].mAnim;
        if (a != 0) {
            a->mNode->mSpeed = speed;
        }
    }
}

// The ground mesh (file 4).
void CameraField::LoadFile4(SerLoader* loader, int heap) {
    u16 n, tris, m, cells;
    u32 size;
    if (loader == 0) {
        return;
    }
    loader->Read(&n, 2);
    mVertCount = n;
    size = n * sizeof(Vec3);
    mVerts = (Vec3*)fn_800182A8(heap, size);
    loader->Read(mVerts, size);
    u32 total = size;
    loader->Read(&m, 2);
    mEdgeCount = m;
    size = m * 4;
    mEdges = (u16*)fn_800182A8(heap, size);
    loader->Read(mEdges, size);
    total += size;
    loader->Read(&cells, 2);
    mCellCount = cells;
    size = mCellCount * sizeof(FieldCell);
    mCells = (FieldCell*)fn_800182A8(heap, size);
    total += size;
    for (u32 i = 0; i < mCellCount; i++) {
        FieldCell* c = &mCells[i];
        loader->Read(&tris, 2);
        c->mTriCount = tris;
        loader->Read(&c->mMinX, 4);
        loader->Read(&c->mMinZ, 4);
        loader->Read(&c->mMaxX, 4);
        loader->Read(&c->mMaxZ, 4);
        if (tris != 0) {
            size = tris * 6;
            c->mTris = (u16*)fn_800182A8(heap, size);
            loader->Read(c->mTris, size);
            total += size;
            u16 k = tris;
            c->mAttrs = (u8*)fn_800182A8(heap, k);
            loader->Read(c->mAttrs, k);
            total += k;
        }
        if (mMinX > c->mMinX) {
            mMinX = c->mMinX;
        }
        if (mMaxX < c->mMaxX) {
            mMaxX = c->mMaxX;
        }
        if (mMinZ > c->mMinZ) {
            mMinZ = c->mMinZ;
        }
        if (mMaxZ < c->mMaxZ) {
            mMaxZ = c->mMaxZ;
        }
    }
    mLoaded = 1;
    mMeshSize = total;
}

static inline f32 MinOf(f32 a, f32 b) {
    return a < b ? a : b;
}

static inline f32 MaxOf(f32 a, f32 b) {
    return a > b ? a : b;
}


// The walls (file 5).
void CameraField::LoadFile5(SerLoader* loader, int heap) {
    if (loader == 0) {
        return;
    }
    u32 total = 0;
    loader->Read(&mWallInfo.mWallCount, 4);
    if (mWallInfo.mWallCount != 0) {
        u32 size = mWallInfo.mWallCount * sizeof(FieldWall);
        mWalls = (FieldWall*)fn_800182A8(heap, size);
        total = size;
    }
    for (u32 i = 0; i < mWallInfo.mWallCount; i++) {
        FieldWall* w = &mWalls[i];
        loader->Read(&w->mObject, 2);
        loader->Read(&w->mTriCount, 2);
        loader->Read(&w->mVertCount, 2);
        u32 vertSize = w->mVertCount * sizeof(Vec2);
        w->mVerts = (Vec2*)fn_800182A8(heap, vertSize);
        loader->Read(w->mVerts, w->mVertCount * sizeof(Vec2));
        total += vertSize;
        u32 triSize = w->mTriCount * 6;
        w->mTris = (u16*)fn_800182A8(heap, triSize);
        loader->Read(w->mTris, triSize);
        w->mMinZ = 99999.0f;
        total += triSize;
        w->mMinX = 99999.0f;
        w->mMaxZ = -99999.0f;
        w->mMaxX = -99999.0f;
        for (int t = 0; t < w->mTriCount; t++) {
            u16* tri = &w->mTris[t * 3];
            int i0 = tri[0];
            int i1 = tri[1];
            int i2 = tri[2];
            Vec2* b = &w->mVerts[i1];
            Vec2* a = &w->mVerts[i0];
            f32 minX = MinOf(a->x, b->x);
            Vec2* c = &w->mVerts[i2];
            minX = MinOf(c->x, minX);
            f32 maxX = MaxOf(a->x, b->x);
            maxX = MaxOf(c->x, maxX);
            f32 minZ = MinOf(a->y, b->y);
            minZ = MinOf(c->y, minZ);
            f32 maxZ = MaxOf(a->y, b->y);
            maxZ = MaxOf(c->y, maxZ);
            w->mMinX = MinOf(w->mMinX, minX);
            w->mMinZ = MinOf(w->mMinZ, minZ);
            w->mMaxX = MaxOf(w->mMaxX, maxX);
            w->mMaxZ = MaxOf(w->mMaxZ, maxZ);
        }
    }
    mWallInfo.mWallSize = total;
}

// Where a node of the route data is: its kind (0 point, 1 marker, 2 area,
// 3 spot; 5 none) and its index among those.
int RouteNodeKind(CameraField* f, u16 id, u16* index) {
    u16 node = id;
    if (node < f->mRoute.mPointCount) {
        *index = id;
        return 0;
    }
    int base = f->mRoute.mPointCount;
    if (node < base + f->mRoute.mMarkerCount) {
        *index = node - base;
        return 1;
    }
    base += f->mRoute.mMarkerCount;
    if (node < base + f->mRoute.mAreaCount) {
        *index = node - base;
        return 2;
    }
    base += f->mRoute.mAreaCount;
    if (node < base + f->mRoute.mSpotCount) {
        *index = node - base;
        return 3;
    }
    return 5;
}

u8 RoutePoint(CameraField* f, u16 node, Vec2* out) {
    u16 i;
    if (RouteNodeKind(f, node, &i) != 0) {
        return 0;
    }
    Vec2* pts = f->mRoute.mPoints;
    out->x = pts[i].x;
    out->y = pts[i].y;
    return 1;
}

u8 RouteMarkerLine(CameraField* f, u16 node, Vec2* from, Vec2* to) {
    u16 i;
    if (RouteNodeKind(f, node, &i) != 1) {
        return 0;
    }
    RouteMarker* m = f->mRoute.mMarkers;
    from->x = m[i].m00;
    from->y = m[i].m04;
    to->x = m[i].m08;
    to->y = m[i].m0C;
    return 1;
}

u8 RouteSpot(CameraField* f, u16 node, Vec2* pos, f32* y) {
    u16 i;
    if (RouteNodeKind(f, node, &i) != 3) {
        return 0;
    }
    Vec3* spots = f->mRoute.mSpots;
    pos->x = spots[i].x;
    pos->y = spots[i].y;
    *y = spots[i].z;
    return 1;
}

// The gates a walker is inside (up to eight).
struct RouteGates {
    int Find(u16 node) {
        for (int i = 0; i < mCount; i++) {
            if (node == mGates[i]) {
                return i;
            }
        }
        return -1;
    }
    void Add(u16 node) {
        if (Find(node) < 0 && mCount < 8) {
            mGates[mCount++] = node;
        }
    }
    void Remove(u16 node) {
        int i;
        for (i = 0; i < mCount; i++) {
            if (node == mGates[i]) {
                break;
            }
        }
        if (i < mCount) {
            mCount--;
            for (; i < mCount; i++) {
                mGates[i] = mGates[i + 1];
            }
        }
    }

    u16 mGates[8];
    int mCount;
};

u8 RouteCrossesMarker(CameraField* f, u16 marker, const Vec2* from, const Vec2* to, Vec2* hit);
u8 RouteInArea(CameraField* f, u16 area, const Vec2* pos);
u8 RouteAtSpot(CameraField* f, u16 spot, const Vec2* pos);
f32 GetDirAngle(s8 dir);
bool IsAngleNear(f32 a, f32 b, f32 tolerance);
extern "C" {
void fn_8000884C(Vec2* pos, f32 angle, f32 distance);
void fn_800087E0(f32* angle, const Vec2* from, const Vec2* to);
u8 fn_80008A24(const Vec2* a, const Vec2* b, const Vec2* c, const Vec2* d, Vec2* out);
f32 fn_8000874C(const Vec2* from, const Vec2* to);
}

// Walks the gates from pos in direction dir.
void RouteWalk(CameraField* f, const Vec2* pos, s8 dir, RouteGates* gates, f32 radius, f32 speed) {
    f32 t;
    gates->mCount = 0;
    u16 gate = RouteFirstGate(f, pos, pos, dir, &t, gates, radius, speed);
    while (gate != 0xFFFF) {
        gate = RouteNextGate(f, gate, pos, pos, dir, &t, gates, radius, speed);
    }
}

u16 RouteFirstGate(CameraField* f, const Vec2* from, const Vec2* to, s8 dir, f32* t, RouteGates* gates, f32 radius,
                   f32 speed) {
    return RouteNextGate(f, 0xFFFF, from, to, dir, t, gates, radius, speed);
}

// The next gate after node that the step from -> to passes (0xFFFF: none);
// t is how far along a marker it was crossed.
u16 RouteNextGate(CameraField* f, u16 node, const Vec2* from, const Vec2* to, s8 dir, f32* t, RouteGates* gates,
                  f32 radius, f32 speed) {
    Vec2 hit, a, b, ahead;
    Angle facing;
    f32 dirAngle;
    u16 index;
    f32 tol;
    RouteNode* nodes = f->mRoute.mNodes;
    u16 n = RouteNodeCount(f);
    f32 reach = radius + speed;
    *t = 0.5f;
    for (u16 i = node + 1; i < n; i++) {
        if (!nodes[i].mUsed) {
            continue;
        }
        switch (RouteNodeKind(f, i, &index)) {
        case 0:
            break;
        case 1: {
            ahead = *from;
            if (dir != -1) {
                fn_8000884C(&ahead, GetDirAngle(dir), reach);
            }
            if (RouteCrossesMarker(f, index, from, &ahead, &hit)) {
                if (gates->Find(i) < 0) {
                    RouteMarkerLine(f, i, &a, &b);
                    fn_800087E0(&dirAngle, &a, &b);
                    facing.value = dirAngle;
                    facing += 1.5707964f;
                    if (index >= f->mRoute.mMarkerCount) {
                        HANG();
                    }
                    if (f->mRoute.mMarkers[index].m10) {
                        tol = 3.1415927f;
                    } else {
                        tol = 0.5235988f;
                    }
                    if (IsAngleNear(facing.value, GetDirAngle(dir), tol)) {
                        f32 len = fn_8000874C(&a, &b);
                        *t = fn_8000874C(&a, &hit) / len;
                        gates->Add(i);
                        return i;
                    }
                }
            } else {
                gates->Remove(i);
            }
            break;
        }
        case 2:
            if (RouteInArea(f, index, to) && !RouteInArea(f, index, from)) {
                if (gates->Find(i) < 0) {
                    gates->Add(i);
                    return i;
                }
            } else {
                gates->Remove(i);
            }
            break;
        case 3:
            if (RouteAtSpot(f, index, to) && !RouteAtSpot(f, index, from)) {
                if (gates->Find(i) < 0) {
                    gates->Add(i);
                    return i;
                }
            } else {
                gates->Remove(i);
            }
            break;
        }
    }
    return 0xFFFF;
}

u16 RouteNextStep(CameraField* f, u16 node, const Vec2* from, const Vec2* to, RouteGates* gates, Vec2* hit);

u16 RouteFirstStep(CameraField* f, const Vec2* from, const Vec2* to, RouteGates* gates, Vec2* hit) {
    return RouteNextStep(f, 0xFFFF, from, to, gates, hit);
}

// The next node after node that the step from -> to enters (0xFFFF: none),
// and where.
u16 RouteNextStep(CameraField* f, u16 node, const Vec2* from, const Vec2* to, RouteGates* gates, Vec2* hit) {
    u16 index;
    u16 n = RouteNodeCount16(f);
    RouteNode* nodes = f->mRoute.mNodes;
    for (u16 i = node + 1; i < n; i++) {
        if (!nodes[i].mUsed) {
            continue;
        }
        switch (RouteNodeKind(f, i, &index)) {
        case 0:
            break;
        case 1:
            if (RouteCrossesMarker(f, index, from, to, hit)) {
                if (gates->Find(i) < 0) {
                    gates->Add(i);
                    return i;
                }
            } else {
                gates->Remove(i);
            }
            break;
        case 2:
            if (RouteInArea(f, index, to)) {
                if (gates->Find(i) < 0) {
                    *hit = *to;
                    gates->Add(i);
                    return i;
                }
            } else {
                gates->Remove(i);
            }
            break;
        case 3:
            if (RouteAtSpot(f, index, to)) {
                if (gates->Find(i) < 0) {
                    *hit = *to;
                    gates->Add(i);
                    return i;
                }
            } else {
                gates->Remove(i);
            }
            break;
        }
    }
    return 0xFFFF;
}

// The link from a node: the node it leads to and how (false: none).
u8 RouteLink(CameraField* f, u16 node, u16* to, u16* how) {
    if (f->mRoute.mLinkCount == 0) {
        return 0;
    }
    int l = f->mRoute.mLinkOf[node];
    if (l == 0xFFFF) {
        return 0;
    }
    if (!f->mRoute.mNodes[node].mUsed) {
        return 0;
    }
    u16* link = &f->mRoute.mLinks[l * 3];
    if (link[1] == 0xFFFF) {
        return 0;
    }
    *to = link[1];
    *how = link[2];
    return 1;
}

// Whether pos is in a node (an area, or a spot's circle).
u8 FieldMark(CameraField* f, u16 node, Vec2* pos) {
    u16 i;
    switch (RouteNodeKind(f, node, &i)) {
    case 2:
        if (RouteInArea(f, i, pos)) {
            return 1;
        }
        break;
    case 3:
        if (RouteAtSpot(f, i, pos)) {
            return 1;
        }
        break;
    }
    return 0;
}

// The area or spot node at pos (0xFFFF: none).
u16 RouteNodeAt(CameraField* f, const Vec2* pos) {
    u16 node = f->mRoute.mPointCount + f->mRoute.mMarkerCount;
    u16 n = f->mRoute.mAreaCount;
    for (int i = 0; i < n; i++, node++) {
        if (RouteInArea(f, i, pos)) {
            return node;
        }
    }
    n = f->mRoute.mSpotCount;
    for (int i = 0; i < n; i++, node++) {
        if (RouteAtSpot(f, i, pos)) {
            return node;
        }
    }
    return 0xFFFF;
}

u8 RouteAtSpot(CameraField* f, u16 spot, const Vec2* pos) {
    Vec3* s = &f->mRoute.mSpots[spot];
    Vec2 c;
    c.x = s->x;
    c.y = s->y;
    return fn_8000874C(&c, pos) <= s->z;
}

u8 RouteCrossesMarker(CameraField* f, u16 marker, const Vec2* from, const Vec2* to, Vec2* hit) {
    RouteMarker* m = &f->mRoute.mMarkers[marker];
    Vec2 a, b;
    a.x = m->m00;
    a.y = m->m04;
    b.x = m->m08;
    b.y = m->m0C;
    return fn_80008A24(from, to, &a, &b, hit) != 0;
}

u8 RouteInArea(CameraField* f, u16 area, const Vec2* pos) {
    RouteArea* a = &f->mRoute.mAreas[area];
    return FieldInTriangles(pos, a->mTriCount, a->mVertCount, a->mVerts, a->mTris) != 0;
}


// Whether the line from -> to crosses the ground mesh's edge or a wall.
u8 CameraField::IsBlocked(const Vec2* from, const Vec2* to) {
    Vec2 a = *from;
    u16* edges = mEdges;
    u16 n = mEdgeCount;
    Vec3* verts = mVerts;
    Vec2 b = *to;
    Vec2 hit;
    for (int i = 0; i < n; i++) {
        Vec2 p;
        p.x = verts[edges[i * 2]].x;
        p.y = verts[edges[i * 2]].z;
        Vec2 q;
        q.x = verts[edges[i * 2 + 1]].x;
        q.y = verts[edges[i * 2 + 1]].z;
        if (fn_80008A24(&a, &b, &p, &q, &hit)) {
            return 1;
        }
    }
    FieldWall* walls = mWalls;
    if (walls != 0) {
        u32 objCount = mHead.mObjectCount;
        FieldObject* objs = mObjects;
        u32 wallCount = mWallInfo.mWallCount;
        for (u32 i = 0; i < wallCount; i++) {
            u16 o = walls[i].mObject;
            if (objs == 0) {
                HANG();
            }
            if (o >= objCount) {
                HANG();
            }
            if (!objs[o].HasWalls()) {
                continue;
            }
            for (int t = 0; t < walls[i].mTriCount; t++) {
                u16* tri = &walls[i].mTris[t * 3];
                Vec2* wv = walls[i].mVerts;
                int i0 = tri[0];
                int i1 = tri[1];
                int i2 = tri[2];
                Vec2 c0;
                c0.x = wv[i0].x;
                c0.y = wv[i0].y;
                Vec2 c1;
                c1.x = wv[i1].x;
                c1.y = wv[i1].y;
                Vec2 c2;
                c2.x = wv[i2].x;
                c2.y = wv[i2].y;
                if (fn_80008A24(&a, &b, &c0, &c1, &hit)) {
                    return 1;
                }
                if (fn_80008A24(&a, &b, &c1, &c2, &hit)) {
                    return 1;
                }
                if (fn_80008A24(&a, &b, &c2, &c0, &hit)) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

void RandomPointInTriangle(Vec2* out, const Vec2* a, const Vec2* b, const Vec2* c);
extern "C" f32 fn_8001ABE4(Random* r); // 0..1
extern "C" f32 fn_8001AA98(Random* r, f32 lo, f32 hi);
extern "C" u16 fn_8001A8E0(Random* r, u16 lo, u16 hi);

// A random point in an area (its triangles weighted by their size).
void RouteAreaRandomPoint(RouteArea* a, Vec2* out) {
    f32 weights[256];
    Vec2 tri[3];
    const Vec2* v[3];
    int n = a->mTriCount;
    if (n > 0xFF) {
        HANG();
    }
    f32 total = 0.0f;
    {
        Vec2* verts = a->mVerts;
        u16* tris = a->mTris;
        for (int i = 0; i < n; i++) {
            for (int j = 0; j < 3; j++) {
                v[j] = &verts[tris[i * 3 + j]];
            }
            f32 cross = (v[2]->x - v[0]->x) * (v[1]->y - v[0]->y) - (v[1]->x - v[0]->x) * (v[2]->y - v[0]->y);
            if (cross >= 0.0f) {
                weights[i] = cross / 2.0f;
            } else {
                weights[i] = cross / -2.0f;
            }
            total += weights[i];
        }
    }
    f32 r = fn_8001AA98(&lbl_801ACAA4, 0.0f, total);
    int i;
    for (i = 0; i < n; i++) {
        r -= weights[i];
        if (r < 0.0f) {
            break;
        }
    }
    if (i >= n) {
        i = 0;
    }
    {
        Vec2* verts = a->mVerts;
        u16* tris = a->mTris;
        for (int j = 0; j < 3; j++) {
            tri[j].x = verts[tris[i * 3 + j]].x;
            tri[j].y = verts[tris[i * 3 + j]].y;
        }
    }
    RandomPointInTriangle(out, &tri[0], &tri[1], &tri[2]);
}

// A random point in a spot's circle.
void RouteSpotRandomPoint(Vec3* spot, Vec2* out) {
    f32 a, r, s, c;
    r = spot->z * fn_8001ABE4(&lbl_801ACAA4);
    a = fn_8001AA98(&lbl_801ACAA4, 0.0f, 6.2831855f);
    s = sin(a);
    out->x = spot->x + r * s;
    c = cos(a);
    out->y = spot->y + r * c;
}

// A random point of a node.
u8 RouteRandomPoint(CameraField* f, u16 node, Vec2* out) {
    u16 i;
    switch (RouteNodeKind(f, node, &i)) {
    case 0: {
        Vec2* pts = f->mRoute.mPoints;
        out->x = pts[i].x;
        out->y = pts[i].y;
        return 1;
    }
    case 1:
        out->x = fn_8001AA98(&lbl_801ACAA4, f->mRoute.mMarkers[i].m00, f->mRoute.mMarkers[i].m08);
        out->y = fn_8001AA98(&lbl_801ACAA4, f->mRoute.mMarkers[i].m04, f->mRoute.mMarkers[i].m0C);
        return 1;
    case 2:
        RouteAreaRandomPoint(&f->mRoute.mAreas[i], out);
        return 1;
    case 3:
        RouteSpotRandomPoint(&f->mRoute.mSpots[i], out);
        return 1;
    }
    return 0;
}

// A random point of a random area.
u8 RouteRandomAreaPoint(CameraField* f, Vec2* out) {
    u16 n = f->mRoute.mAreaCount;
    if (n == 0) {
        return 0;
    }
    u16 node = f->mRoute.mPointCount + f->mRoute.mMarkerCount;
    node += fn_8001A8E0(&lbl_801ACAA4, 0, n - 1);
    u16 i;
    if (RouteNodeKind(f, node, &i) != 2) {
        HANG();
    }
    return RouteRandomPoint(f, node, out);
}

struct SkyColor {
    u8 r, g, b, a;
};

// The colour of a sky model's node: models 0 and 2 keep it in node 2,
// models 1 and 3 in node 1 (setting the wrong one hangs on a two-node model).
static inline SkyColor* SkyColorOf(TFHModelSubstance* m, int node) {
    return (SkyColor*)((u8*)m->GetNode(node) + 0xC);
}

void FieldSetSkyColor0(CameraField* f, const SkyColor* c) {
    SkyColor* d = SkyColorOf(f->CF_MODELS[0], 2);
    d->r = c->r;
    d->g = c->g;
    d->b = c->b;
    d->a = c->a;
}

void FieldSetSkyColor1(CameraField* f, const SkyColor* c) {
    SkyColor* d = SkyColorOf(f->CF_MODELS[1], 1);
    d->r = c->r;
    d->g = c->g;
    d->b = c->b;
    d->a = c->a;
}

void FieldSetSkyColor2(CameraField* f, const SkyColor* c) {
    SkyColor* d = SkyColorOf(f->CF_MODELS[2], 2);
    d->r = c->r;
    d->g = c->g;
    d->b = c->b;
    d->a = c->a;
}

void FieldSetSkyColor3(CameraField* f, const SkyColor* c) {
    SkyColor* d = SkyColorOf(f->CF_MODELS[3], 1);
    d->r = c->r;
    d->g = c->g;
    d->b = c->b;
    d->a = c->a;
}

SkyColor* FieldSkyColor0(CameraField* f) {
    return SkyColorOf(f->CF_MODELS[0], 2);
}

SkyColor* FieldSkyColor1(CameraField* f) {
    return SkyColorOf(f->CF_MODELS[1], 1);
}

SkyColor* FieldSkyColor2(CameraField* f) {
    return SkyColorOf(f->CF_MODELS[2], 2);
}

SkyColor* FieldSkyColor3(CameraField* f) {
    return SkyColorOf(f->CF_MODELS[3], 1);
}

// The sky's hour offset.
static const f32 sSkyOffset[1] = {17.5f};

// Places the sun for the time of day (hours).
void FollowSetup(CameraField* f, f32 hour) {
    f32 a = 6.2831855f * -(sSkyOffset[0] + hour) / 360.0f;
    f32 x = 10000.0f * (f32)sin(a);
    f32 z = 10000.0f * (f32)cos(a);
    TFHSubstNodeTransform* root = RootOf(f->CF_MODELS[0]);
    root->mPos.x = x;
    root->mPos.y = 10000.0f;
    root->mPos.z = z;
}

// Places the moon.
void FollowSetup2(CameraField* f) {
    f32 a = 6.2831855f * -sSkyOffset[0] / 360.0f;
    f32 x = 10000.0f * (f32)sin(a);
    f32 z = 10000.0f * (f32)cos(a);
    TFHSubstNodeTransform* root = RootOf(f->CF_MODELS[2]);
    root->mPos.x = x;
    root->mPos.y = 10000.0f;
    root->mPos.z = z;
}
