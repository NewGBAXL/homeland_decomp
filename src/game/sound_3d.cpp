// main.dol 0x8002A3F8-0x8002A6D0: playing a sound effect at a position in
// the world, quieter with distance from the camera's target and panned by its
// horizontal offset. The pan ramps subtract in place (dx -= ...), which keeps
// the offset in f3 as the original does. (The two constructors at 0x8002A3E4 that open this
// unit's address range are sound.cpp's.)
#include "game/main/TFHSubstNode.h"
#include "fake_tgmath.h"

extern "C" {
// sound.cpp: plays a sound.
void fn_80029A78(int sound, u8 volume, int pan, int a, int b, int c);
void fn_8002A3F8(int sound, const Vec3& pos, u8 volume, s16 a, u8 attenuate);
}

extern TFHSubstNodeObjectCamera* gTFHCamera;

static inline f32 Length(const Vec3& v) {
    return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
}

static inline Vec3 Sub(const Vec3& a, const Vec3& b) {
    return Vec3(a.x - b.x, a.y - b.y, a.z - b.z);
}

static inline f32 Clamp01(f32 v) {
    v = v < 1.0f ? v : 1.0f;
    v = v > 0.0f ? v : 0.0f;
    return v;
}

static inline void Sub(Vec* out, const Vec& a, const Vec& b) {
    out->x = a.x - b.x;
    out->y = a.y - b.y;
    out->z = a.z - b.z;
}

extern "C" void fn_8002A3F8(int sound, const Vec3& pos, u8 volume, s16 a, u8 attenuate) {
    TFHSubstNodeObjectCamera* camera = gTFHCamera;
    if (camera == 0) {
        return;
    }
    if (camera->mHasTarget == 0) {
        return;
    }
    f32 x = camera->mTarget.x;
    f32 y = camera->mTarget.y;
    f32 z = camera->mTarget.z;
    if (attenuate) {
        Vec3 d(pos.x - x, pos.y - y, pos.z - z);
        Vec3* p = &d;
        f32 k = Clamp01((50.0f - Length(*p)) / 30.0f);
        if (k <= 0.0f) {
            return;
        }
        volume = volume * k;
    }
    f32 dx = pos.x - x;
    int pan;
    if (dx < -37.5f) {
        pan = 0;
    } else if (dx < -20.0f) {
        dx -= -37.5f;
        pan = 64.0f * (dx / 17.5f);
    } else if (dx < 20.0f) {
        pan = 0x40;
    } else if (dx < 37.5f) {
        dx -= 20.0f;
        pan = 64.0f + 63.0f * (dx / 17.5f);
    } else {
        pan = 0x7F;
    }
    fn_80029A78(sound, volume, pan, a, 0, 0);
}
