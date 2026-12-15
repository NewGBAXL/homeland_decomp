// Placeholder names.
// NONMATCHING: Apply (94.7%): register allocation (the original gives this
// and out r30/r31 and the pooled constant base a low register).
#include "game/HostRodata.h"
#include "game/Phenomenon.h"
#include "game/Angle.h"
#include "game/Random.h"
#include "game/HostMsg.h"

extern "C" void fn_800088D0(Vec2* pos, const f32* angle, f32 distance); // moves pos along angle (main.dol)
int BrainKind(void* brain);                                  // alone 0xC7B7C (placeholder)
struct ScriptClass;
ScriptClass* ScriptClassAt(void* image, int index);

PhenomenonDoppelganger::PhenomenonDoppelganger(s16 kind, s16 power) : Phenomenon(0x5A, 0x21) {
    mKind10 = kind;
    mPower12 = power;
}

// The source jumps next to the target and (a monster with brain 0x1B or
// 0x1C) leaves 2 or 3 copies of itself around it.
void PhenomenonDoppelganger::Apply(PhenomenonResult* out) {
    Phenomenon::Apply(out);
    f32 x = mTarget->mPos.x;
    Angle dir;
    f32 y = mTarget->mPos.y;
    dir.value = NormalizeAngle(6.2831855f * fn_8001A8E0(&lbl_801ACAA4, 0, 360) / 360.0f);
    f32 toX;
    f32 toY;
    for (int i = 0; i < 0x48; i++) {
        Vec2 to(x, y);
        fn_800088D0(&to, &dir.value, 15.0f);
        if (mSource->V58((void*)mSource->V84(), &to)) {
            toX = to.x;
            toY = to.y;
            break;
        }
        if (i == 0x47) {
            return;
        }
        dir += 0.08726647f;
    }
    Vec2 spots[3];
    switch (mKind10) {
    default:
        HANG();
    case 2: {
        spots[0] = Vec2(x, y);
        spots[1] = Vec2(x, y);
        Angle a;
        a.value = NormalizeAngle(dir.value + NormalizeAngle(2.0943952f));
        fn_800088D0(&spots[0], &a.value, 15.0f);
        Angle b;
        b.value = NormalizeAngle(dir.value + NormalizeAngle(-2.0943952f));
        fn_800088D0(&spots[1], &b.value, 15.0f);
        break;
    }
    case 3: {
        spots[0] = Vec2(x, y);
        spots[1] = Vec2(x, y);
        spots[2] = Vec2(x, y);
        Angle a;
        a.value = NormalizeAngle(dir.value + NormalizeAngle(1.5707964f));
        fn_800088D0(&spots[0], &a.value, 15.0f);
        Angle b;
        b.value = NormalizeAngle(dir.value + NormalizeAngle(-1.5707964f));
        fn_800088D0(&spots[1], &b.value, 15.0f);
        Angle c;
        c.value = NormalizeAngle(dir.value + NormalizeAngle(3.1415927f));
        fn_800088D0(&spots[2], &c.value, 15.0f);
        break;
    }
    }
    DoppelgangerResult* r = (DoppelgangerResult*)out;
    for (int i = 0; i < 3; i++) {
        r->mCopies[i] = 0xFFFF;
    }
    SMonster* monster = AsMonster(mSource);
    if (!monster) {
        return;
    }
    if (BrainKind(monster) != 0x1B && BrainKind(monster) != 0x1C) {
        return;
    }
    for (int i = 0; i < mKind10; i++) {
        r->mCopies[i] = 0xFFFF;
        if (mSource->V58((void*)mSource->V84(), &spots[i])) {
            SZone* zone = mSource->mZone;
            ScriptClass* cls = ScriptClassAt((u8*)zone + 0x540, monster->mCopyClass);
            if (cls) {
                SCreature* copy = zone->Spawn(cls, monster->mCopyKind, 0, 0, spots[i].x, spots[i].y);
                if (copy) {
                    copy->SetNoWarp(mPower12, 0);
                    copy->Face(mTarget);
                    copy->SetHp(mSource->mHp);
                    copy->mZone->Touch();
                    s8 skill = copy->mSkill20;
                    s16 hp = copy->mHp;
                    s16 power = copy->mPower;
                    u16 id = copy->mId;
                    if (BeginHostMsg(0x1DC)) {
                        HostWriteU16(id);
                        HostWriteS8(skill);
                        HostWriteS16(hp);
                        HostWriteS16(power);
                        HostWriteS8(0);
                        EndHostMsg();
                    }
                    r->mCopies[i] = copy->mId;
                }
            }
        }
    }
    r->mPos.x = x;
    r->mPos.y = y;
    r->mDir = dir.value;
    mSource->mPos.x = toX;
    mSource->mPos.y = toY;
}

PHENOMENON_DEFINE(PhenomenonDoppelganger, 0x38)
