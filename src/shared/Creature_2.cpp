// The Creature base (client and alone Creature_2, server Creature; the
// splitter's unit names): a
// creature's setup, stats with their equipment and condition bonuses,
// distances and angles, free-spot searches and its kind's class.
// Placeholder names. The server builds the host's parts (CREATURE_HOST)
// without the small virtuals its copy lacks (include/server/Creature_2.h
// maps the client names, generated through the alone ones).
// NONMATCHING: draft. Notes from the 2026-12-16 pass:
// - GetMaxHp, ConditionKind (fn_3_85644), GetBaseForce/Agility/Mind and
//   GetAgility/GetMind: the original schedules the first load into the
//   prologue (before stw r31 / mr r31,r3, or before the stb of the local);
//   ours keeps it after. A wrapper for the first read, a local copy of this,
//   restructured ifs, and optimize_for_size off / scheduling 603 / 750 did
//   not move it.
// - Client text and .rodata order: ours emits fn_3_8614C, fn_3_8621C and
//   fn_3_86564 late (after the next functions, last first), which puts 0.1f
//   after fn_3_86658's constants and shifts fn_3_86658's pool offsets by 4.
//   They are extern "C" here; with C++ linkage (as alone's names
//   GroundType__FP9CCreature and IsBlockedAt__FP9SCreatureP4Vec2 show) the
//   order and the pool match. Needs the client symbols renamed.
#include "game/CCreature.h"
#include "game/StateCC.h"
#include "game/Camera.h"
#include "game/common.h"
#ifdef MODULE_ALONE
#include "alone/Creature_2.h"
#include "game/SCreature.h"
#endif
#ifdef MODULE_SERVER
#include "server/Creature_2.h"
#include "game/SCreature.h"
#endif
// The host's parts (alone and the server).
#if defined(MODULE_ALONE) || defined(MODULE_SERVER)
#define CREATURE_HOST 1
#endif

#define PF(p, T, off) (*(T*)((u8*)(p) + (off)))

struct CreatureBaseStats {
    /* 0x0 */ f32 mSize;
    /* 0x4 */ f32 mSpeed;
    /* 0x8 */ s16 mHp;
    /* 0xA */ s16 mMp;
    /* 0xC */ u8 mA;
    /* 0xD */ u8 mB;
    /* 0xE */ u8 mC;
};
void GetBaseStats(int kind, CreatureBaseStats* out);

extern "C" {
double pow(double x, double y);
double floor(double x);
double ceil(double x);
s16 fn_3_877D4(s16* value, int delta); // within 0..999
u8 fn_3_8780C(u8* value, int delta);   // within 1..255
s16 fn_3_87844(s16* value, int delta); // within 1..999
u8 fn_3_87740(CCreature* c);
}

#ifdef CREATURE_HOST
extern "C" void fn_3_85308(CCreature* c, int type, int kind, const Vec2* pos, const f32* facing);
f32 NormalizeAngle(f32 angle);

// The host's creature base: cleared flags, then set up facing nowhere.
Creature::Creature(int type, int kind) {
    for (int i = 2; i >= 0; i--) {
        ((u8*)this)[0x21 + i] = 0;
    }
    f32 facing = NormalizeAngle(0.0f);
    fn_3_85308((CCreature*)this, type, kind, &VEC2_ZERO, &facing);
}
#endif

// A creature's setup: its kind, place and facing, and its kind's stats.
extern "C" void fn_3_85308(CCreature* c, int type, int kind, const Vec2* pos, const f32* facing) {
    c->mType = type;
    c->unk2 = kind;
    c->mPos = *pos;
    if (!(c->mFlags23 & 0x10)) {
        c->mFacing = *facing;
    }
    c->mAnimOverride = 0xFF;
    c->mLevel = 1;
    c->mExp = 0;
    c->mActive49 = 0;
    c->m4B = 0;
    c->unk4A = 0;
    CreatureBaseStats stats;
    GetBaseStats(kind, &stats);
    c->m30 = stats.mSpeed;
    if (0.0f == c->m30) {
        c->m30 = 0.0001f;
        while (true) {
        }
    }
    c->mRadius = stats.mSize;
    c->mBaseHp = stats.mHp;
    c->m18 = stats.mMp;
    c->mHp = c->mBaseHp;
    c->mPower = c->m18;
    c->mBaseParams[0] = stats.mA;
    c->mBaseParams[1] = stats.mB;
    c->mBaseParams[2] = stats.mC;
    c->unk48 = 0;
    c->mBuffs = 0;
    c->m20 = 0;
    for (int i = 0; i < 4; i++) {
        c->mCells[i] = -1;
    }
    c->mWarpCount = 0;
    c->m3EU = 0xFFFF;
    c->m4C = -1;
}

// The class of a creature kind.
extern "C" int fn_3_85440(int kind) {
    if (kind >= 1 && kind <= 0x20) {
        return 0x10;
    }
    if (kind >= 0x21 && kind <= 0x26) {
        return 0x12;
    }
    if (kind >= 0x27 && kind <= 0x147) {
        return 0x20;
    }
    if (kind >= 0x148 && kind <= 0x24B) {
        return 0x40;
    }
    if (kind >= 0x24C && kind <= 0x250) {
        return 0x100;
    }
    if (kind >= 0x251 && kind <= 0x26B) {
        return 0x80;
    }
    while (true) {
    }
}


// Whether two creatures are on opposite sides (players and monsters).
u8 SameSide(CCreature* a, CCreature* b) {
    u16 type = a->mType;
    if (type & 0x10) {
        return (b->mType >> 5) & 1;
    }
    if (type & 0x20) {
        return (b->mType >> 4) & 1;
    }
    return 0;
}

// Whether two creatures are on the same team.
extern "C" u8 fn_3_8550C(CCreature* a, CCreature* b) {
    int team = a->m4C;
    if (team != -1 && team != -2 && team == b->m4C) {
        return 1;
    }
    return 0;
}

// The maximum HP (monsters get more with their level).
s16 CCreature::GetMaxHp() {
    s16 hp = mBaseHp;
    if (!(mType & 0x20)) {
        f32 level = m20;
        f32 scale = pow(level, 0.6f);
        fn_3_87844(&hp, (int)(hp * (0.3f * scale)));
    }
    return hp;
}

void Creature::SetHp(s16 hp) {
    mHp = hp;
    if (mHp > (s16)((CCreature*)this)->GetMaxHp()) {
        mHp = ((CCreature*)this)->GetMaxHp();
    }
}

// How hurt the creature is: 0 fine, 1 hurt, 2 badly.
#pragma push
#pragma optimization_level 2
extern "C" int fn_3_85644(CCreature* c) {
    s16 hp = c->mHp;
    if (hp > 0.5f * (s16)c->GetMaxHp()) {
        return 0;
    }
    if (hp > 0.2f * (s16)c->GetMaxHp()) {
        return 1;
    }
    return 2;
}
#pragma pop

#ifdef CREATURE_HOST
// Adds to the HP within 0 and the maximum: the new HP.
// NONMATCHING (86%): the original compares hp without extending it again and
// does not extend the clamped value before SetHp. Typing the second
// ternary's 0 as s16 gives 94% (not kept: a cast only for codegen); int
// locals, if-forms, MinOf/MaxOf templates and levels 2-4 do worse.
#pragma push
#pragma optimization_level 1
int AddHp(SCreature* creature, s16 amount) {
    s16 hp = creature->mHp + amount;
    s16 max = creature->Base()->GetMaxHp();
    s16 clamped = hp < max ? hp : max;
    creature->SetHp(clamped > 0 ? clamped : 0);
    return creature->mHp;
}
#pragma pop
#endif

// The force: base, a skill, a buff, equipment and a condition.
int CCreature::GetForce() {
    u8 force = GetBaseForce();
    if (fn_3_87740(this)) {
        fn_3_8780C(&force, 50);
    }
    if (mBuffs & 0x2000) {
        fn_3_8780C(&force, 10);
    }
    fn_3_8780C(&force, V24());
    u8* condition = (u8*)V4C();
    if (condition[8] == 0xD) {
        fn_3_8780C(&force, (s8)condition[0x22]);
    }
    return force;
}

#ifdef CREATURE_HOST
#ifndef MODULE_SERVER // (not in the server's copy)
int Creature::V24() {
    return 0;
}
#endif
#endif

int CCreature::GetAgility() {
    u8 agility = GetBaseAgility();
    if (mBuffs & 0x2000) {
        fn_3_8780C(&agility, 10);
    }
    fn_3_8780C(&agility, V28());
    u8* condition = (u8*)V4C();
    if (condition[9] == 0xE) {
        fn_3_8780C(&agility, (s8)condition[0x23]);
    }
    return agility;
}

#ifdef CREATURE_HOST
#ifndef MODULE_SERVER // (not in the server's copy)
int Creature::V28() {
    return 0;
}
#endif
#endif

int CCreature::GetMind() {
    u8 mind = GetBaseMind();
    if (mBuffs & 0x2000) {
        fn_3_8780C(&mind, 10);
    }
    fn_3_8780C(&mind, V2C());
    u8* condition = (u8*)V4C();
    if (condition[0xA] == 0xF) {
        fn_3_8780C(&mind, (s8)condition[0x24]);
    }
    return mind;
}

#ifdef CREATURE_HOST
#ifndef MODULE_SERVER // (not in the server's copy)
int Creature::V2C() {
    return 0;
}
#endif
#endif

static inline const MonsterStats& MonsterStatsOf(int kind) {
    if (kind < 0x27 || kind > 0x147) {
        while (true) {
        }
    }
    const MonsterStats* base = gMonsterStats - 0x27;
    return base[kind];
}

// A creature changed into a monster takes the monster's stats.
#pragma push
#pragma opt_common_subs off
u8 CCreature::GetBaseForce() {
    if (unk2 == 8 && m24 != 0 && fn_3_85440(m24) == 0x20) {
        int kind = m24;
        u8 force = MonsterStatsOf(kind).mA;
        fn_3_8780C(&force, PF(&MonsterStatsOf(kind), s16, 0x14) / 3);
        return force;
    }
    return mBaseParams[0];
}
#pragma pop

u8 CCreature::GetBaseAgility() {
    if (unk2 == 8 && m24 != 0 && fn_3_85440(m24) == 0x20) {
        return MonsterStatsOf(m24).mB;
    }
    return mBaseParams[1];
}

u8 CCreature::GetBaseMind() {
    if (unk2 == 8 && m24 != 0 && fn_3_85440(m24) == 0x20) {
        return MonsterStatsOf(m24).mC;
    }
    return mBaseParams[2];
}

extern "C" u8 fn_3_87650(CCreature* c);

// The power a charged attack takes at a charge level.
static inline s16 ChargeCost(u8 level, int charge) {
    if (charge == 0) {
        return 0;
    }
    int base;
    switch (level) {
    case 1:
    case 2:
    case 3:
        base = 14;
        break;
    default:
        base = (int)(13.5 * (level - 1) - 23.5);
        break;
    }
    f32 r = pow((f32)((charge - 1) / 33.0), 0.26f);
    int cost = (int)(base * (1.0 + charge / 12.0f) / (3.0 + 37.0 * (1.0 - r)));
    s16 out = 1;
    if (cost >= 1) {
        out = cost;
    }
    return out;
}

#ifdef CREATURE_HOST
extern "C" bool fn_2_207E0(CCreature* c) {
    return c->V74();
}
#endif

// The attack: the force, raised by a charge the creature has the power for.
int CCreature::GetAttack(int hand) {
    s16 attack = (u8)GetForce();
    if (hand == 0 && fn_3_87650(this) && m20 > 0) {
        if (mPower >= ChargeCost(mLevel, m20)) {
            int charge = m20;
            if (charge <= 0) {
                while (true) {
                }
            }
            f32 root = pow((f32)charge, 0.5);
            attack = attack * (f32)(2.0 * root);
        }
    }
    fn_3_877D4(&attack, V30());
    return attack;
}

#ifdef CREATURE_HOST
#ifndef MODULE_SERVER // (not in the server's copy)
int Creature::V30() {
    return 0;
}
#endif
#endif

static inline f32 RoundF(f32 x) {
    if (x >= 0.0f) {
        return floor(x + 0.5f);
    }
    return ceil(x - 0.5f);
}

int CCreature::GetDefense() {
    s16 defense = RoundF(((u8)GetAgility() + (u8)GetForce()) / 4.0f);
    fn_3_877D4(&defense, V34());
    return defense;
}

#ifdef CREATURE_HOST
#ifndef MODULE_SERVER // (not in the server's copy)
int Creature::V34() {
    return 0;
}
#endif

u8 GetKindBase(int kind);
extern "C" u8 fn_2_209F8(u8* value, int delta); // within 0..100

// The chance of a critical hit: the kind's, equipment, and a buff.
u8 CriticalChance(CCreature* c) {
    u8 chance = GetKindBase(c->unk2);
    fn_2_209F8(&chance, c->V38());
    if (c->mBuffs & 0x4000) {
        chance += 100;
    }
    return chance;
}

#ifndef MODULE_SERVER // (not in the server's copy)
int Creature::V38() {
    return 0;
}
#endif
#endif

extern const u32 gLevelExp[32][50];

static inline u32 LevelExp(int kind, u8 level) {
    if (kind < 1 || kind > 0x20) {
        while (true) {
        }
    }
    if (level < 1 || level > 50) {
        while (true) {
        }
    }
    int i = level - 1;
    return gLevelExp[kind - 1][i];
}

// The level a player reaches with an experience change.
extern "C" u8 fn_3_85DF4(CCreature* c, u8 level, int from, int to) {
    if (!(c->mType & 0x10)) {
        while (true) {
        }
    }
    if (to > from) {
        for (; level < 50; level++) {
            if (to < (int)LevelExp(c->unk2, level + 1)) {
                break;
            }
        }
    } else {
        for (; level > 1; level--) {
            if (to >= (int)LevelExp(c->unk2, level)) {
                break;
            }
        }
    }
    return level;
}

struct LevelStats {
    s16 mHp;
    s16 mMp;
    u8 mA;
    u8 mB;
    u8 mC;
    u8 pad;
};
void GetLevelStats(int cls, u8 level, LevelStats* out);

// A player's stats for its level.
void CCreature::ApplyStats() {
    if (mType & 0x10) {
        LevelStats stats;
        GetLevelStats(unk2, mLevel, &stats);
        mBaseHp = stats.mHp;
        m18 = stats.mMp;
        mBaseParams[0] = stats.mA;
        mBaseParams[1] = stats.mB;
        mBaseParams[2] = stats.mC;
    }
}

extern "C" void fn_3_85F64(CCreature* c, s16 power) {
    c->mPower = power;
    c->mPower = c->mPower > 0 ? c->mPower : 0;
    int max = c->GetMaxPower();
    c->mPower = c->mPower < (s16)max ? c->mPower : max;
}

// NONMATCHING (77%): the original converts m20 first and keeps the int-to-
// float constant's address in r7, base in r8 and its xoris in r6. Tried
// base * (m20 / 12.0f) as one expression, a float local for the ratio, the
// operands swapped, int/s16 locals, power read straight from m18.
// Returning s16 makes AddPower exact in a scratch build, but breaks alone.rel
// and server.rel (matching heal/technique units treat the result as an
// int), so it returns int (tested 2026-12-16).
int CCreature::GetMaxPower() {
    s16 base = m18;
    int v = base * (m20 / 12.0f);
    s16 power = base;
    fn_3_877D4(&power, v);
    return power;
}

#ifdef CREATURE_HOST
s16 CCreature::AddPower(int amount) {
    int power = mPower + amount;
    if (amount < 0) {
        if (power < 0) {
            power = 0;
        }
    } else if (power > (s16)GetMaxPower()) {
        power = GetMaxPower();
    }
    mPower = power;
    return mPower;
}
#endif

extern "C" f32 fn_8000874C(const Vec2* a, const Vec2* b); // the distance (main.dol)
f32 NormalizeAngle(f32 angle);
struct CameraField;
extern "C" void fn_3_13FC4(CameraField* field, const Vec2* pos, s16* cells);

f32 CreatureDistance(CCreature* a, CCreature* b) {
    if (!b) {
        return 999999.0f;
    }
    return fn_8000874C(&a->mPos, &b->mPos);
}

// The distance between the creatures' edges.
f32 ReachDistance(CCreature* a, CCreature* b) {
    if (b) {
        f32 ra = a->mRadius;
        f32 rb = b->mRadius;
        return fn_8000874C(&a->mPos, &b->mPos) - ra - rb;
    }
    return 999999.0f;
}

void AngleBetween(f32* angle, CCreature* from, CCreature* to) {
    if (to) {
        fn_800087E0(angle, &from->mPos, &to->mPos);
    } else {
        *angle = NormalizeAngle(0.0f);
    }
}

// The field cells the creature stands in.
extern "C" void fn_3_8614C(CCreature* c) {
    Vec2 pos = c->mPos;
    fn_3_13FC4(c->GetCamera()->GetField(), &pos, c->mCells);
}

extern "C" f32 fn_3_861A4(CCreature* c) {
    return c->m30;
}

// The speed, halved by a condition.
extern "C" f32 fn_3_861AC(CCreature* c) {
    f32 speed = fn_3_861A4(c);
    if (((u8*)c->V4C())[2] == 2) {
        speed *= 0.5f;
    }
    return speed;
}

#ifdef CREATURE_HOST
// The kind's speed.
extern "C" void fn_2_1E580(CCreature* c) {
    c->m30 = gModelInfo[c->unk2].mSpeed;
}
#endif

#include "game/TargetFilter.h"

extern "C" {
double asin(double x);
double cos(double x);
void fn_800088D0(Vec2* pos, const f32* angle, f32 distance); // moves pos along angle (main.dol)
f32 fn_80008950(const Vec2* v);                              // the length (main.dol)
Vec3* fn_80008E84(Vec3* out, const Vec2* pos);               // (x, 0, y) (main.dol)
Vec2* fn_80008738(Vec2* out, const Vec3* in);                // (x, z) (main.dol)
#ifndef CREATURE_HOST
u8 fn_3_139D4(CameraField* field, f32 radius, const Vec3* to, void* at, int flags);
#endif
u8 fn_3_875F4(CCreature* a, CCreature* b);
}

// The square root of a positive value (the caller checks).
static inline f32 SqrtF(f32 x) {
    double guess = __frsqrte((double)x);
    guess = 0.5 * guess * (3.0 - guess * guess * x);
    guess = 0.5 * guess * (3.0 - guess * guess * x);
    guess = 0.5 * guess * (3.0 - guess * guess * x);
    volatile f32 y = (f32)(x * guess);
    return y;
}

// The nearest creature in the way of a step along an angle: whether none
// is (mode 1 skips players, 2 takes only creatures with flag 2, 3 none).
extern "C" u8 fn_3_8621C(CCreature* self, Camera* area, const Vec2* from, const f32* angle, f32* outDist,
                         CCreature** outHit, int mode, u8 skipAllies, f32 range) {
    *outDist = range;
    if (mode == 3) {
        return 1;
    }
    if (!self->V60()) {
        return 1;
    }
    Vec2 to = *from;
    fn_800088D0(&to, angle, range);
    f32 best = range;
    f32 dx = to.x - from->x;
    f32 dy = to.y - from->y;
    u8 clear = 1;
    CreatureIter it = AreaCreatures(area);
    for (; it.mCur < it.mEnd; it.Next()) {
        CCreature* c = *it.mCur;
        if (c == self) {
            continue;
        }
        if (!c->V60()) {
            continue;
        }
        if (skipAllies && fn_3_875F4(self, c)) {
            continue;
        }
        switch (mode) {
        case 1:
            if (c->mType & 0x10) {
                continue;
            }
            break;
        case 2:
            if (!(c->mFlags22 & 2)) {
                continue;
            }
            break;
        }
        f32 reach = 0.1f + (self->mRadius + c->mRadius);
        Vec2 d(c->mPos.x - from->x, c->mPos.y - from->y);
        if (fn_80008950(&d) > range + reach) {
            continue;
        }
        f32 along = d.x * dx + d.y * dy;
        if (along <= 0.0f) {
            continue;
        }
        f32 side = (d.x * -dy + d.y * dx) / range;
        if (side < 0.0f) {
            side = -side;
        }
        if (side > reach) {
            continue;
        }
        f32 proj = along / range;
        if (proj > range && fn_8000874C(&to, &c->mPos) > reach) {
            continue;
        }
        f32 h = reach * reach - side * side;
        if (h > 0.0f) {
            h = SqrtF(h);
        }
        f32 dist = proj - h;
        if (best > dist) {
            *outHit = c;
            best = dist;
            clear = 0;
            *outDist = dist;
        }
    }
    return clear;
}

#ifdef CREATURE_HOST
#include "shared/CreatureFlags.inc"

// Can be targeted: present, alive (or a corpse that can be, or bound), and free.
#ifndef MODULE_SERVER // (not in the server's copy)
#pragma push
#pragma optimization_level 0
#pragma push
#pragma scheduling off
bool Creature::V60() {
    CREATURE_V60_BODY
}
#pragma pop
#pragma pop
#endif

extern "C" u8 fn_2_1EB00(CCreature* c, const Vec2* to) {
    return c->GetCamera()->GetField()->IsBlocked(&c->mPos, to);
}
#endif

// Whether the way to a point is blocked and the creature can't stand
// at either end.
extern "C" bool fn_3_86564(CCreature* c, const Vec2* to) {
    CameraField* field = c->GetCamera()->GetField();
    if (!field->IsBlocked(&c->mPos, to)) {
        return 0;
    }
    Vec3 at;
    fn_80008E84(&at, &c->mPos);
    if (fn_3_139D4(field, 0.0f, &at, c->mCells, 1)) {
        return 1;
    }
    Vec3 end;
    fn_80008E84(&end, to);
    at = end;
    return !fn_3_139D4(field, 0.0f, &at, c->mCells, 1);
}

// NONMATCHING (98.5%): the original tests NormalizeAngle's result for > pi
// in f1 before moving it into rel's register. Copying the result into a
// second local first gives 99.9 (not kept: a redundant copy); a helper
// returning the signed angle, a ternary, an Angle local and reusing a did not.
// The free angles around a step along an angle: whether nothing is in the
// way; else the angle range to avoid and the distance to the creature.
extern "C" u8 fn_3_86658(CCreature* c, Camera* area, const f32* angle, int mode, u8 skipAllies, f32* outDist,
                         f32* outMin, f32* outMax, f32 range) {
    Vec2 to = c->mPos;
    fn_800088D0(&to, angle, range);
    Vec3 to3;
    fn_80008E84(&to3, &to);
    f32 half;
    if (c->mRadius < range) {
        half = asin(c->mRadius / 2.0f / range);
    } else {
        half = 0.17453294f;
    }
    Vec2 end;
    if (!c->V58(area, fn_80008738(&end, &to3))) {
        *outMin = -half;
        *outMax = half;
        *outDist = -1.0f;
        return 0;
    }
    f32 dist;
    CCreature* hit;
    if (fn_3_8621C(c, area, &c->mPos, angle, &dist, &hit, mode, skipAllies, range)) {
        *outDist = range;
        return 1;
    }
    *outDist = dist;
    f32 a;
    fn_800087E0(&a, &c->mPos, &hit->mPos);
    f32 hr;
    f32 rel = NormalizeAngle(a - *angle);
    if (rel > 3.1415927f) {
        rel -= 6.2831855f;
    }
    hr = hit->mRadius;
    f32 ratio = (c->mRadius + hr) / fn_8000874C(&c->mPos, &hit->mPos);
    if (ratio > 1.0f || dist < 0.0f) {
        *outDist = 0.0f;
        *outMin = rel - 1.5725416f;
        *outMax = 1.5725416f + rel;
    } else {
        f32 s = asin(ratio);
        *outMin = rel - s;
        *outMax = rel + s;
    }
    if (*outMin >= -0.08726647f) {
        *outMin = -0.08726647f;
    }
    if (*outMax <= 0.08726647f) {
        *outMax = 0.08726647f;
    }
    return 0;
}

#include "game/Angle.h"

extern "C" bool fn_3_87148(CCreature* c, Camera* area, const Vec2* to, int mode);
extern "C" int fn_3_87014(CCreature* c, Camera* area, const Vec2* to, int mode, u16 cell);

// A free way to step along: sweeps the facing either side (how far and in
// what steps by kind) and takes the side that gets furthest.
// NONMATCHING (98.8%): register colouring. Calling with (Camera*)area_ in
// place of the area local puts the parameters in the original's registers
// but the pool base and skipAllies then swap (98.45).
#pragma push
#pragma opt_lifetimes off
u8 Creature::V54(void* area_, f32 range, f32* facing, f32* turn, f32* distance, int kind, int mode) {
    Camera* area = (Camera*)area_;
    u8 skipAllies = 0;
    f32 limit;
    f32 step;
    switch (kind) {
    case 0:
        limit = 0.55850536f;
        step = 0.5235988f;
        break;
    case 2:
        limit = 1.5690511f;
        step = 0.5235988f;
        break;
    case 3:
        limit = 1.2217306f;
        step = 0.2617994f;
        break;
    case 4:
        limit = 1.5690511f;
        step = 0.08726647f;
        break;
    case 1: {
        limit = 1.0471976f;
        step = 0.08726647f;
        u8 moving = CreatureLinked(this);
        if (moving) {
            skipAllies = 1;
        }
        break;
    }
    default:
        limit = 1.5690511f;
        step = 0.17453294f;
        break;
    }
    f32 dist;
    f32 lo;
    f32 hi;
    if (fn_3_86658((CCreature*)this, area, facing, mode, skipAllies, &dist, &lo, &hi, range)) {
        *turn = *facing;
        *distance = range;
        return 1;
    }
    if (dist <= -1.0f) {
        if (kind == 1) {
            Vec2 back = mPos;
            fn_800088D0(&back, facing, 0.707f * -mRadius);
            Vec2 ahead = mPos;
            fn_800088D0(&ahead, facing, range);
            *turn = *facing;
            *distance = range;
            if (!fn_3_87148((CCreature*)this, area, &mPos, 3) || ((CCreature*)this)->GetCamera()->GetField()->IsBlocked(&mPos, &back)) {
                if (!fn_3_86564((CCreature*)this, &ahead)) {
                    return 1;
                }
            }
        }
        dist = 0.0f;
    }
    f32 left = lo;
    f32 right = hi;
    f32 leftAngle = 0.0f;
    f32 rightAngle = leftAngle;
    f32 bestLeft = dist;
    f32 bestRight = bestLeft;
    f32 base = *facing;
    while (left > -limit) {
        Angle a;
        a.value = base;
        a += left;
        u8 done = fn_3_86658((CCreature*)this, area, &a.value, mode, skipAllies, &dist, &lo, &hi,
                             range * (f32)cos(65.0f * (left / 90.0f)));
        if (bestLeft < dist) {
            bestLeft = dist;
            leftAngle = left;
        }
        if (done) {
            break;
        }
        if (dist <= -1.0f) {
            left -= step;
        } else {
            left += lo;
        }
    }
    base = *facing;
    while (right < limit) {
        Angle a;
        a.value = base;
        a += right;
        u8 done = fn_3_86658((CCreature*)this, area, &a.value, mode, skipAllies, &dist, &lo, &hi,
                             range * (f32)cos(70.0f * (right / 90.0f)));
        if (bestRight < dist) {
            bestRight = dist;
            rightAngle = right;
        }
        if (done) {
            break;
        }
        if (dist <= -1.0f) {
            right += step;
        } else {
            right += hi;
        }
    }
    *turn = *facing;
    if (bestRight > bestLeft) {
        *(Angle*)turn += rightAngle;
        *distance = bestRight;
    } else {
        *(Angle*)turn += leftAngle;
        *distance = bestLeft;
    }
    if (*distance < 0.01f) {
        return 0;
    }
    Vec2 to = mPos;
    fn_800088D0(&to, turn, *distance);
    return V58(area, &to) != 0;
}
#pragma pop

#ifdef CREATURE_HOST
// (FieldBlocked is declared in alone/Creature_2.h.)
extern "C" u8 fn_2_20230(Camera* area, const Vec2* at, f32 size);

// Whether a spot of a size is free: open ground and (unless any will do)
// no creature there.
bool SZone::IsFreeSpot(Vec2* pos, int any, f32 size) {
    if (((Camera*)this)->GetField()) {
        Vec3 at;
        fn_80008E84(&at, pos);
        s16 cells[4];
        for (int i = 0; i < 4; i++) {
            cells[i] = -1;
        }
        if (!FieldBlocked(((Camera*)this)->GetField(), &at, cells, 4, size)) {
            return 0;
        }
    }
    if ((u8)any) {
        return 1;
    }
    return !fn_2_20230((Camera*)this, pos, size);
}

extern "C" u8 fn_2_20230(Camera* area, const Vec2* at, f32 size) {
    for (CreatureIter it = AreaCreatures(area); it.mCur < it.mEnd; it.Next()) {
        CCreature* c = *it.mCur;
        if (c->V60()) {
            f32 reach = size + c->mRadius;
            if (fn_8000874C(&c->mPos, at) < reach) {
                return 1;
            }
        }
    }
    return 0;
}
#endif

#ifdef CREATURE_HOST
// Whether a creature of the other side is within a distance of a point.
extern "C" u8 fn_2_1FE1C(CCreature* c, const Vec2* at, f32 distance) {
    CreatureIter it = AreaCreatures(c->GetCamera());
    f32 radius = c->mRadius;
    for (; it.mCur < it.mEnd; it.Next()) {
        CCreature* other = *it.mCur;
        if (SameSide(c, other)) {
            f32 r = other->mRadius;
            if (fn_8000874C(at, &other->mPos) - radius - r <= distance) {
                return 1;
            }
        }
    }
    return 0;
}
#endif

// Free spots at a distance around a direction, trying angles either side:
// how many it found (up to want), or -1 if none and some were outside the
// cell.
extern "C" int fn_3_86D94(CCreature* c, Vec2* out, int want, Camera* area, const Vec2* from, const f32* angle,
                          u32 count, int mode, f32 range, f32 step, u16 cell) {
    int found = 0;
    bool outside = 0;
    *out = *from;
    fn_800088D0(out, angle, range);
    int r = fn_3_87014(c, area, out, mode, cell);
    outside = outside || r == 2;
    if (r == 0 && ++found == want) {
        return 1;
    }
    f32 base = *angle;
    Vec2 start = *from;
    for (u32 i = 1; i <= count; i++) {
        *out = start;
        f32 off = step * i;
        f32 a = NormalizeAngle(base + NormalizeAngle(off));
        fn_800088D0(out, &a, range);
        r = fn_3_87014(c, area, out, mode, cell);
        outside = outside || r == 2;
        if (r == 0 && ++found == want) {
            return found;
        }
        *out = start;
        f32 b = NormalizeAngle(base - NormalizeAngle(off));
        fn_800088D0(out, &b, range);
        r = fn_3_87014(c, area, out, mode, cell);
        outside = outside || r == 2;
        if (r == 0 && ++found == want) {
            return found;
        }
    }
    if (found == 0 && outside) {
        return -1;
    }
    return found;
}

#ifdef CREATURE_HOST
// Where a spot search stands (kept by the caller between frames).
struct SpotState {
    /* 0x00 */ Vec2 mPos;
    /* 0x08 */ u8 mOutside;
    /* 0x0C */ u32 mRing;
    /* 0x10 */ u32 mStep;
    /* 0x14 */ s8 mRestart;
    /* 0x15 */ s8 mOtherSide;
};

// The mark FindSpot leaves on a searched cell. A real .rodata object: the
// original loads it (lwz) through FindSpot's constant-pool base, from the
// word after the int-to-float double (alone .rodata 0x31B20).
static const u32 sCellSearched = 0x10;

// The zone's map cell (checked).
#ifdef MODULE_SERVER
#define ZONE_CELLS 0x214 // the server's zone fields sit 0x40 later
#define ZONE_CELL_COUNT 0x10C
#else
#define ZONE_CELLS 0x1D4
#define ZONE_CELL_COUNT 0xC8
#endif
static inline u32& CellFlags(SZone* zone, u16 cell) {
    u8* cells = *(u8**)((u8*)zone + ZONE_CELLS);
    if (!cells) {
        while (true) {
        }
    }
    if (cell >= *(u32*)((u8*)zone + ZONE_CELL_COUNT)) {
        while (true) {
        }
    }
    return *(u32*)(cells + cell * 0x3C + 0x10);
}

// A searched cell keeps the mark only where it was set before.
static inline void RestoreCell(SZone* zone, u16 cell) {
    u32& flags = CellFlags(zone, cell);
    if (flags & 4) {
        flags |= sCellSearched;
    } else {
        flags &= ~0x10;
    }
}

// Searches rings of spots around a position, both sides by turns; resumes
// where it stopped.
#pragma push
#pragma opt_dead_assignments off
#pragma push
#pragma opt_loop_invariants off
u8 FindSpot(SCreature* creature, SpotSearch* search, Vec2* out) {
    SpotState* st = (SpotState*)out;
    if (st->mRestart) {
        st->mRestart = 0;
        st->mRing = 0;
        st->mStep = 0;
        st->mOtherSide = 0;
    }
    st->mOutside = 0;
    u8 found = 0;
    f32 step = search->mStep;
    Vec2 origin = search->mPos;
    s16 cell = search->m2A;
    u32 steps = search->m20;
    f32 distance = search->mDistance;
    f32 spread = search->mSpread;
    u32 rings = search->mTries;
    for (; st->mRing <= rings; st->mRing++) {
        f32 range = distance + spread * st->mRing;
        for (; st->mStep <= steps; st->mStep++) {
        again:
            if (found) {
                return 1;
            }
            Angle a;
            a.value = NormalizeAngle(search->mAngle);
            a += st->mStep * (step * (st->mOtherSide ? -1.0f : 1.0f));
            Vec2 p = origin;
            fn_800088D0(&p, &a.value, range);
            if (cell >= 0) {
                CellFlags(search->mZone, cell) |= sCellSearched;
            }
            if (!((Camera*)search->mZone)->GetField()->IsBlocked(&search->mPos, &p)) {
                if (search->m2A >= 0) {
                    CellFlags(search->mZone, search->m2A) &= ~0x10;
                }
                u16 within = search->m28;
                int r = fn_3_87014((CCreature*)creature, (Camera*)search->mZone, &p, search->m24, within);
                if (search->m2A >= 0) {
                    RestoreCell(search->mZone, search->m2A);
                }
                switch (r) {
                case 2:
                    st->mOutside = 1;
                    break;
                case 0:
                    found = 1;
                    st->mPos = p;
                    break;
                }
            }
            if (st->mStep != 0) {
                st->mOtherSide = !st->mOtherSide;
                if (st->mOtherSide) {
                    goto again;
                }
            }
            st->mOtherSide = 0;
        }
        st->mStep = 0;
    }
    if (found) {
        return 1;
    }
    if (search->m2A >= 0) {
        RestoreCell(search->mZone, search->m2A);
    }
    return 0;
}
#pragma pop
#pragma pop

// The same search for a free spot of a size in the zone.
extern "C" u8 fn_2_1F9DC(SpotSearch* search, SpotState* st, f32 size) {
    if (st->mRestart) {
        st->mRestart = 0;
        st->mRing = 0;
        st->mStep = 0;
        st->mOtherSide = 0;
    }
    int free = 0;
    switch (search->m24) {
    case 3:
        free = 1;
        break;
    case 0:
        free = 0;
        break;
    }
    u8 found = 0;
    st->mOutside = 0;
    f32 step = search->mStep;
    Vec2 origin = search->mPos;
    u32 steps = search->m20;
    f32 spread = search->mSpread;
    f32 distance = search->mDistance;
    u32 rings = search->mTries;
    for (; st->mRing <= rings; st->mRing++) {
        f32 range = distance + spread * st->mRing;
        for (; st->mStep <= steps; st->mStep++) {
        again:
            if (found) {
                return 1;
            }
            Angle a;
            a.value = NormalizeAngle(search->mAngle);
            a += st->mStep * (step * (st->mOtherSide ? -1.0f : 1.0f));
            Vec2 p = origin;
            fn_800088D0(&p, &a.value, range);
            found = search->mZone->IsFreeSpot(&p, free, size);
            if (found) {
                st->mPos = p;
            }
            if (st->mStep != 0) {
                st->mOtherSide = !st->mOtherSide;
                if (st->mOtherSide) {
                    goto again;
                }
            }
            st->mOtherSide = 0;
        }
        st->mStep = 0;
    }
    return found != 0;
}

// Whether the creature can walk straight from one point to another,
// checking along the way.
u8 WalkTo(SCreature* creature, int area, Vec2* from, Vec2* to, int mode) {
    f32 step = 1.5f * fn_3_861A4(creature->Base());
    f32 facing;
    f32 angle;
    fn_800087E0(&angle, from, to);
    facing = angle;
    f32 length = fn_8000874C(from, to);
    if (!fn_3_87148(creature->Base(), (Camera*)area, from, mode) || !fn_3_87148(creature->Base(), (Camera*)area, to, mode)) {
        return 0;
    }
    Vec2 p = *from;
    for (f32 d = 0.0f; d < length; d += step) {
        fn_800088D0(&p, &facing, step);
        if (!fn_3_87148(creature->Base(), (Camera*)area, &p, mode)) {
            return 0;
        }
    }
    return 1;
}
#endif

extern "C" {
u8 fn_3_16A18(CameraField* field, u16 cell, const Vec2* to); // (placeholder)
bool fn_3_87148(CCreature* c, Camera* area, const Vec2* to, int mode);
u8 fn_3_871F0(CCreature* c, Camera* area, const Vec2* to, int mode);
u8 fn_3_8729C(CCreature* self, const Vec2* to, CCreature* other, int mode);
CCreature* fn_3_8754C(CCreature* c);
u8 fn_3_1644(u16 item);
extern u16 lbl_3_data_1B298;
}

// Whether the creature can step to a point: 0 yes, 1 the way is taken,
// 2 the point is outside the cell.
extern "C" int fn_3_87014(CCreature* c, Camera* area, const Vec2* to, int mode, u16 cell) {
    if (!fn_3_87148(c, area, to, mode)) {
        return 1;
    }
    if (cell != 0xFFFF && !fn_3_16A18(area->GetField(), cell, to)) {
        return 2;
    }
    return 0;
}

u8 Creature::V58(void* area_, const Vec2* to) {
    f32 radius = mRadius;
    if (((Camera*)area_)->GetField() && V5C()) {
        Vec3 at;
        fn_80008E84(&at, to);
        if (!fn_3_139D4(((Camera*)area_)->GetField(), radius, &at, mCells, 4)) {
            return 0;
        }
    }
    return 1;
}

#ifdef CREATURE_HOST
#ifndef MODULE_SERVER // (not in the server's copy)
#pragma push
#pragma optimization_level 0
bool Creature::V5C() {
    CREATURE_V5C_BODY
}
#pragma pop
#endif
#endif

extern "C" bool fn_3_87148(CCreature* c, Camera* area, const Vec2* to, int mode) {
    if (!c->V58(area, to)) {
        return 0;
    }
    if (mode != 3 && (u8)c->V60()) {
        return !fn_3_871F0(c, area, to, mode);
    }
    return 1;
}

// Whether another creature stands in the way at a point.
extern "C" u8 fn_3_871F0(CCreature* c, Camera* area, const Vec2* to, int mode) {
    if (mode == 3) {
        return 0;
    }
    for (CreatureIter it = AreaCreatures(area); it.mCur < it.mEnd; it.Next()) {
        if (fn_3_8729C(c, to, *it.mCur, mode)) {
            return 1;
        }
    }
    return 0;
}

extern "C" u8 fn_3_8729C(CCreature* self, const Vec2* to, CCreature* other, int mode) {
    if (mode == 3) {
        while (true) {
        }
    }
    switch (mode) {
    case 0:
        break;
    case 1:
        if (other->mType & 0x10) {
            return 0;
        }
        break;
    case 2:
        if (!(other->mFlags22 & 2)) {
            return 0;
        }
        break;
    case 3:
    default:
        while (true) {
        }
    }
    if (other != self && other->V60()) {
        f32 reach = self->mRadius + other->mRadius;
        if (fn_8000874C(&other->mPos, to) < reach) {
            return 1;
        }
    }
    return 0;
}

static inline bool IsKind5Or16(u16 item) {
    switch (gItemTable[item - 1].mWeaponKind) {
    case 0x10:
    case 5:
        return true;
    }
    return false;
}

u8 CCreature::UseAltSwing() {
    if (((u8*)V4C())[0xB] != 0x21) {
        return 0;
    }
    if (V48()) {
        u16 item = *V48();
        if ((int)item != 0 && !IsKind5Or16(item)) {
            return 1;
        }
    }
    return 0;
}

f32 CCreature::WalkSpeed(int mode) {
    CCreature* c = this;
    if (c->V74() && !(c->mFlags21 & 0x80)) {
        c = fn_3_8754C(c);
    }
    if (c->mFlags22 & 0x10) {
        if (!CreatureLinked(c)) {
            return 0.05f;
        }
    }
    if (mode == 3) {
        return 1.5f * fn_3_861AC(c);
    }
    return fn_3_861AC(c);
}

// The creature at the root of what it is part of.
extern "C" CCreature* fn_3_8754C(CCreature* c) {
    CCreature* next;
    while ((next = c->V7C(0)) != 0) {
        c = next;
    }
    return c;
}

extern "C" CCreature* fn_3_875A0(CCreature* c) {
    CCreature* next;
    while ((next = c->V7C(0)) != 0) {
        c = next;
    }
    return c;
}

struct CreatureRef2 {
    void Refresh();
    CCreature* mCreature;
};

// Whether b is a's root or one of its parts.
extern "C" u8 fn_3_875F4(CCreature* a, CCreature* b) {
    CreatureRef2 ref;
    ref.mCreature = fn_3_8754C(a);
    for (; ref.mCreature; ref.Refresh()) {
        if (ref.mCreature == b) {
            return 1;
        }
    }
    return 0;
}

extern "C" u8 fn_3_87650(CCreature* c) {
    u8 result = 0;
    if (!c->V74() && c->V78()) {
        result = 1;
    }
    return result;
}

extern "C" u8 fn_3_876C0(CCreature* c) {
    if (!c->V48()) {
        return 0;
    }
    int item = *c->V48();
    if (item == 0 || !fn_3_1644(item)) {
        return 0;
    }
    return 1;
}

struct FlagAndValue {
    u8 IsSet();
};

extern "C" u8 fn_3_87740(CCreature* c) {
    if (c->V8C()) {
        return c->V8C()->IsSet();
    }
    return 0;
}

#ifdef CREATURE_HOST
#ifndef MODULE_SERVER // (not in the server's copy)
FlagAndValue* Creature::V8C() {
    return 0;
}
#endif
#endif

extern "C" void fn_3_877A0(const u16* item, u8 use) {
    lbl_3_data_1B298 = use ? *item : 0xFFFF;
}

#ifdef CREATURE_HOST
// The base's deleting destructor.
#ifndef MODULE_SERVER // (not in the server's copy)
#endif
#endif

#ifndef MODULE_SERVER // (not in the server's copy)
void Creature::SetRank(s8 value) {
    m20 = value;
}
#endif

#ifdef CREATURE_HOST
extern const char* gCitizenNames[];

static inline const char* CitizenName(int kind) {
    if (kind == 0) {
        while (true) {
        }
    }
    if (kind >= 0x26C) {
        while (true) {
        }
    }
    return gCitizenNames[kind];
}

#ifndef MODULE_SERVER // (not in the server's copy)
#pragma push
#pragma scheduling off
#pragma push
#pragma optimization_level 0
const char* Creature::GetName() {
    return CitizenName(unk2);
}
#pragma pop
#pragma pop

int Creature::GetHitBonus() {
    return 0;
}

int Creature::GetEvadeBonus() {
    return 0;
}

int* Creature::V40() {
    return 0;
}

int* Creature::GetCharge() {
    return 0;
}

CreatureWeapon* Creature::GetWeapon() {
    return 0;
}
#endif
#endif

u8 Creature::V68(int) {
    return 0;
}

#ifdef CREATURE_HOST
#ifndef MODULE_SERVER // (not in the server's copy)
u8 Creature::CanGuard() const {
    return 0;
}

u8 Creature::V70() const {
    return 0;
}
#endif

extern "C" u8 fn_2_209F8(u8* value, int delta) {
    int v = *value + delta;
    if (delta < 0) {
        if (v < 0) {
            v = 0;
        }
    } else if (v > 100) {
        v = 100;
    }
    *value = v;
    return *value;
}
#endif

extern "C" s16 fn_3_877D4(s16* value, int delta) {
    int v = *value + delta;
    if (delta < 0) {
        if (v < 0) {
            v = 0;
        }
    } else if (v > 999) {
        v = 999;
    }
    *value = v;
    return *value;
}

extern "C" u8 fn_3_8780C(u8* value, int delta) {
    int v = *value + delta;
    if (delta < 0) {
        if (v < 1) {
            v = 1;
        }
    } else if (v > 255) {
        v = 255;
    }
    *value = v;
    return *value;
}

extern "C" s16 fn_3_87844(s16* value, int delta) {
    int v = *value + delta;
    if (delta < 0) {
        if (v < 1) {
            v = 1;
        }
    } else if (v > 999) {
        v = 999;
    }
    *value = v;
    return *value;
}
