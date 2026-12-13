// Finding a free spot near a point in an area (alone unk_10D6F4, server
// unk_0647C8): try small offsets (19 alone, 44 server; first also
// rejecting spots another object stands on), then the point itself, then the area's own placement.
// Names are placeholders.
#include "types.h"
#include "game/MaxPlayers.h"
#include "game/Camera.h"
#include "game/ScriptBuiltinCallees.h"

extern "C" {
void fn_80008E84(Vec3* out, const Vec2* in);
Vec2* fn_80008738(Vec2* out, const Vec3* in);
}

struct PlaceObject {
    /* 0x00 */ u8 unk0[2];
    /* 0x02 */ u16 mKind;
    /* 0x04 */ u8 unk4[4];
    /* 0x08 */ f32 mRadius;
    /* 0x0C */ u8 unkC[0x28 - 0xC];
    /* 0x28 */ Vec2 mPos;
};

struct ObjectRange {
    ObjectRange() {}
    ObjectRange(void* table, int from, int count);
    void Next();

    PlaceObject** mBegin;
    PlaceObject** mEnd;
    PlaceObject** mCur;
};

#ifdef MODULE_SERVER
// The server tries three rings (5, 10 and 15 away), then the close ones.
#define PLACE_COUNT 44
static const s8 sPlaceOffsets[PLACE_COUNT][2] = {
    {0, 0},     {5, 0},     {0, 5},    {-5, 0},   {0, -5},    {10, 0},    {8, 4},     {5, 8},     {0, 10},
    {-4, 8},    {-8, 4},    {-10, 0},  {-8, -4},  {-5, -8},   {0, -10},   {5, -8},    {8, -5},    {15, 0},
    {14, 4},    {11, 9},    {8, 12},   {3, 14},   {-1, 14},   {-6, 13},   {-10, 11},  {-13, 7},   {-14, 2},
    {-14, -2},  {-13, -7},  {-10, -11}, {-6, -13}, {-1, -14}, {3, -14},   {8, -12},   {11, -9},   {14, -4},
    {2, 0},     {1, 1},     {0, 2},    {-1, 1},   {-2, 0},    {-1, -1},   {0, -2},    {1, -1},
};
#else
#define PLACE_COUNT 19
static const s8 sPlaceOffsets[PLACE_COUNT][2] = {
    {0, 0}, {5, 0}, {0, 5}, {-5, 0}, {0, -5}, {10, 0}, {6, 7}, {-2, 9}, {-9, 4}, {-9, -4},
    {-2, -9}, {6, -7}, {2, 0}, {1, 1}, {0, 2}, {-2, 1}, {-2, -1}, {0, -2}, {1, -1},
};
#endif

static inline bool Differs(const Vec3& a, const Vec3& b) {
    return a.x != b.x || a.y != b.y || a.z != b.z;
}

u8 CanPlace(Camera* area, const Vec2* spot, const Vec2* from, PlaceObject* obj, s8 checkObjects);

void FindPlace(Vec2* out, Camera* area, const Vec2* pos, PlaceObject* obj, u8 strict) {
    Vec2 spot;
    int i;
    if (strict) {
        for (i = 0; i < PLACE_COUNT; i++) {
            spot.x = pos->x + sPlaceOffsets[i][0];
            spot.y = pos->y + sPlaceOffsets[i][1];
            if (CanPlace(area, &spot, pos, obj, 1)) {
                break;
            }
        }
        if (i < PLACE_COUNT) {
            *out = spot;
            return;
        }
    }
    for (i = 0; i < PLACE_COUNT; i++) {
        spot.x = pos->x + sPlaceOffsets[i][0];
        spot.y = pos->y + sPlaceOffsets[i][1];
        if (CanPlace(area, &spot, pos, obj, 0)) {
            break;
        }
    }
    if (i < PLACE_COUNT) {
        *out = spot;
        return;
    }
    if (CanPlace(area, pos, pos, obj, 0)) {
        *out = *pos;
        return;
    }
    SBC_1032B4(area, obj->mKind, 0, 1, &spot);
    *out = spot;
}

u8 CanPlace(Camera* area, const Vec2* spot, const Vec2* from, PlaceObject* obj, s8 checkObjects) {
    Vec3 at;
    fn_80008E84(&at, spot);
    s16 cell = -1;
    if (!SBC_14310(area->GetField(), &at, &cell, 4, obj->mRadius)) {
        return 0;
    }
    ObjectRange range;
    Vec3 start;
    fn_80008E84(&start, from);
    if (Differs(at, start)) {
        Vec2 ground;
        if (area->GetField()->IsBlocked(fn_80008738(&ground, &at), from)) {
            return 0;
        }
    }
    if (!checkObjects) {
        return 1;
    }
    range = ObjectRange(area, 0, MAX_PLAYERS); // the players
    f32 z;
    f32 x;
    x = spot->x;
    z = spot->y;
    for (; range.mCur < range.mEnd; range.Next()) {
        PlaceObject* o = *range.mCur;
        bool same = o->mPos.x == x && o->mPos.y == z;
        if (same) {
            return 0;
        }
    }
    return 1;
}
