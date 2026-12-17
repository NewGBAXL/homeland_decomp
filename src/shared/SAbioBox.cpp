// SAbioBox (server and alone; type 0x8081): a box players ask to open, the
// base of SAbioBoxStable/SAbioBoxUnstable. Its kind decides who may open
// it (once each, by force, or not at all: it runs away), and once open the
// script's answer (WorldStateQuery13C) gives the opener an item, score, a
// spawned creature, healing, a condition or an elemental hit, each told to
// the clients and passed on to the subclass. MonsterItem picks a monster's
// drop by weight. Placeholder names.
// NONMATCHING: what is left.
// - fn_4_173B0/fn_4_174F0/fn_4_17328/WorldStateQuery13C: the original passes
//   the code as an int (zero-extended only for WriteU8, not for OnPhenomenon
//   or by the callers), so OnPhenomenon's code is likely an int; retyping it
//   (header, SAbioBoxStable/Unstable and their symbols) makes the first three
//   exact.
// - Configure/TryOpen switch on the kind with no extsb: mKind (and the
//   parameter) look unsigned, a header change.
// - V90: the original keeps the look word in a register (a copy local does
//   that but is a redundant assignment), ORs the stunned flag without a
//   clrlwi, and passes m162 to HostWriteS8 unextended (an s8 field would).
//   int/u32 state, s8 or cast views of m162 and an inline look helper are
//   all worse.
// - TryOpen's 0x188 block: id loaded before facing/x/y gains in server and
//   loses in alone (the modules differ there, as in SCreature's senders).
// - alone fn_2_A691C/A6B60 and fn_4_1702C: who/id (or the spawned creature)
//   in swapped saved registers; the alone order loses in server.
#ifdef MODULE_ALONE
#define lbl_4_rodata_17A58 lbl_2_rodata_50650 // link-all: the alone name (tools/linkall/map_nowhere.py)
#endif
#include "types.h"
#include "game/SCreature.h"
#include "game/StateS.h"
#include "game/HostMsg.h"
#include "game/Phenomenon.h"
#include "game/ManualMsgSender.h"
#include "game/Random.h"
#include "game/STechnique.h"
#include "game/main/mpsStream.h"

#ifdef MODULE_ALONE
#define fn_4_16720 fn_2_A6254
#define fn_4_16E90 fn_2_A691C
#define fn_4_1702C fn_2_A6A8C
#define fn_4_17124 fn_2_A6B60
#define fn_4_17214 fn_2_A6C2C
#define fn_4_172A8 fn_2_A6CC0
#define fn_4_17328 fn_2_A6D40
#define fn_4_173B0 fn_2_A6DC8
#define fn_4_174F0 fn_2_A6F08
#define fn_4_17A7C fn_2_A7494
#define fn_4_118C fn_2_173C
#endif

extern "C" {
void* memcpy(void* dst, const void* src, u32 n);
void fn_800088D0(Vec2* pos, const f32* angle, f32 distance); // moves a point along an angle
void fn_4_17A7C();        // clears the stable boxes' opened table (SAbioBoxStable.cpp)
u8 fn_4_118C(u16 item);   // the item can drop (placeholder)
}
f32 NormalizeAngle(f32 angle);
void AngleBetween(f32* angle, CCreature* from, CCreature* to);
u8 BagDuplicate(SBag* bag, int id);
int MonsterStat28(int monster);
extern u8 gItemFlags[]; // per item from 0x77 (SItemManager.cpp)
// The host's message sender (as STechnique.cpp declares it).
class SManualMsgSender : public ManualMsgSender {
public:
    virtual u8 BeginMsg(u16 id);
    virtual void EndMsg();
    virtual void WriteU16(u16 value);
    virtual void WriteU32(u32 value);
    virtual void WriteData(void* data, u32 size);
};
extern SManualMsgSender gSManualMsgSender;

// The facing, copied as a word.
struct Facing {
    f32 v;
};

static f32 sRunAngles[5] = {0.0f, 0.39269909f, -0.39269909f, 0.78539819f, -0.78539819f};

static const u16 sStunnedFlag[1] = {0x4000};

SAbioBox::SAbioBox(int a) : SAbio(a, 0x8081) {
    Init();
}

// Tells the clients about it (its state, and whether it is stunned).
void SAbioBox::V90(int noWarp) {
    u16 state = (mState & 0xF) | 0x8000;
    if (*((u8*)this + 0x16F) == 5) {
        state |= sStunnedFlag[0];
    }
    u32 look = 0;
    memcpy(&look, &unk21, 3);
    u16 kind = unk2;
    u8 m44 = this->m44;
    u16 id = mId;
    Facing facing = *(const Facing*)&mFacing;
    u16 m3E = this->m3EU;
    f32 a;
    f32 b = m5C;
    a = m58;
    u8 c = m162;
    s8 d = m161;
    f32 x = mPos.x;
    f32 y = mPos.y;
    if (BeginHostMsg(0x182)) {
        HostWriteU16(id);
        HostWriteFloat(x);
        HostWriteFloat(y);
        HostWriteFloat(facing.v);
        HostWriteU16(kind);
        HostWriteU32(look);
        HostWriteU8(m44);
        HostWriteS8(d);
        HostWriteS8(c);
        HostWriteFloat(a);
        HostWriteFloat(b);
        HostWriteU8(noWarp);
        HostWriteU16(m3E);
        HostWriteU16(state);
        EndHostMsg();
    }
}

// A new game: no stable box is open.
extern "C" void fn_4_16720() {
    fn_4_17A7C();
}

void SAbioBox::Init() {
    mActionStates.Change(0);
    mState = 0;
    m44 = 2;
    m30 = 1.0f;
}

void SAbioBox::Setup(s8 kind, u16 count) {
    Configure(kind, count, count);
}

void SAbioBox::Configure(s8 kind, u16 lo, u16 hi) {
    mKind = kind;
    switch (kind) {
    case 1:
        mParams.Add05(0x7FFF);
        break;
    case 2:
        if ((u8)lo > 4 || (u8)hi > 4) {
            HANG();
        }
        if (lo > hi) {
            HANG();
        }
        mLeft = fn_8001A830(&lbl_801ACAA4, lo, hi);
        for (int i = 0; i < 4; i++) {
            mOpeners[i] = 0xFFFF;
        }
        break;
    case 3:
        if (lo > hi) {
            HANG();
        }
        *(u8*)mOpeners = fn_8001A8E0(&lbl_801ACAA4, lo, hi);
        break;
    case 4:
    case 0:
        break;
    default:
        HANG();
    }
}

// Asked to open: shut boxes say so (0x271), the others open if TryOpen lets them.
void SAbioBox::OnAsk(SCreature* asker) {
    if (!mState) {
        HostSendEscaped((SPlayer*)asker);
        u16 id = mId;
        if (BeginHostMsg(0x271)) {
            HostWriteU16(id);
            EndHostMsg();
        }
    } else if (TryOpen(asker)) {
        OnOpen(asker);
    }
}

// The angle from one creature to another (as MoveAlgorithmRunAway.cpp has it).
static inline f32 AngleTo(SCreature* from, SCreature* to) {
    f32 a;
    AngleBetween(&a, from->Base(), to->Base());
    return a;
}

// Whether it may open for the asker (kind 2: a new opener while any are
// left; kind 3: enough force; kind 4: it runs away instead).
u8 SAbioBox::TryOpen(SCreature* asker) {
    int i;
    mZone->Touch();
    switch (mKind) {
    case 2: {
        if (!HasOpened(asker) && mLeft) {
            mLeft--;
            for (i = 0; i < 4; i++) {
                if (mOpeners[i] == 0xFFFF) {
                    mOpeners[i] = asker->mId;
                    break;
                }
            }
        }
        u8 left = mLeft;
        if (left) {
            u16 who = asker->mId;
            u16 id = mId;
            if (BeginHostMsg(0x276)) {
                HostWriteU16(id);
                HostWriteU16(who);
                HostWriteU8(0);
                HostWriteU8(left);
                EndHostMsg();
            }
            return 0;
        }
        break;
    }
    case 3:
        if ((u8)asker->Base()->GetForce() < *(u8*)mOpeners) {
            u16 who = asker->mId;
            u16 id = mId;
            if (BeginHostMsg(0x276)) {
                HostWriteU16(id);
                HostWriteU16(who);
                HostWriteU8(1);
                HostWriteU8(0);
                EndHostMsg();
            }
            return 0;
        }
        break;
    case 4: {
        f32 away = AngleTo(asker, this);
        int frames = mZone->mFrames;
        f32 step = Base()->WalkSpeed(0) * (f32)frames;
        for (i = 0; i < 5; i++) {
            Angle dir;
            dir.value = NormalizeAngle(away + NormalizeAngle(sRunAngles[i]));
            Vec2 to;
            to.x = mPos.x;
            to.y = mPos.y;
            fn_800088D0(&to, &dir.value, step);
            if (FindEscapePos(&dir, &to)) {
                mPos.x = to.x;
                mPos.y = to.y;
                if (!(mFlags23 & 0x10)) {
                    mFacing = dir.value;
                }
                mActionPending = 0;
                Facing facing = *(const Facing*)&mFacing;
                f32 y;
                f32 x = mPos.x;
                y = mPos.y;
                u16 id = mId;
                if (BeginHostMsg(0x188)) {
                    HostWriteU16(id);
                    HostWriteU8(0);
                    HostWriteFloat(x);
                    HostWriteFloat(y);
                    HostWriteFloat(facing.v);
                    EndHostMsg();
                }
                return 0;
            }
        }
        break;
    }
    }
    return 1;
}

u8 SAbioBox::HasOpened(SCreature* asker) {
    for (int i = 0; i < 4; i++) {
        if (mOpeners[i] == asker->mId) {
            return 1;
        }
    }
    return 0;
}

// The script's answer to an opening (kinds 0-11).
u8 WorldStateQuery13C(void* obj, void* by, int kind, u16 a, s16 b);
extern "C" {
bool fn_4_16E90(SAbioBox* box, SCreature* by, int item);
u8 fn_4_1702C(SAbioBox* box, SCreature* by);
void fn_4_17124(SAbioBox* box, SAccountPlayer* by, u16 score);
u8 fn_4_17214(SAbioBox* box, SCreature* by, u16 amount);
u8 fn_4_172A8(SAbioBox* box, SCreature* by, u16 amount);
u8 fn_4_17328(SAbioBox* box, SCreature* by, int condition, u8 code);
u8 fn_4_173B0(SAbioBox* box, SCreature* by, Phenomenon* p, u8 code);
u8 fn_4_174F0(SAbioBox* box, SCreature* by, int kind, u16 amount, s16 power);
}

#pragma push
#pragma optimization_level 1
u8 WorldStateQuery13C(void* obj, void* by, int kind, u16 a, s16 b) {
    SAbioBox* box = (SAbioBox*)obj;
    SCreature* c = (SCreature*)by;
    if (kind >= 7 && kind <= 11) {
        return fn_4_174F0(box, c, kind, a, b);
    }
    switch (kind) {
    case 0:
        return ((u8 (*)(SAbioBox*, SCreature*, int))fn_4_16E90)(box, c, a); // (read as a u8 here)
    case 2:
        return fn_4_1702C(box, c);
    case 1:
        fn_4_17124(box, (SAccountPlayer*)c, a);
        return 1;
    case 3:
        return fn_4_17214(box, c, a);
    case 4:
        return fn_4_172A8(box, c, a);
    case 5:
        return fn_4_17328(box, c, 0xB, kind);
    case 6:
        return fn_4_17328(box, c, 0x1D, kind);
    }
    HANG(); // an unknown kind
}
#pragma pop

// Gives the opener an item: 0 given, 1 bag full, 2 not allowed, 4 none (0x272).
extern "C" bool fn_4_16E90(SAbioBox* box, SCreature* by, int item) {
    int result = 4;
    if (item == 0) {
        result = 0;
    } else {
        SBag* bag = by->GetBag();
        if (bag->mFree == bag->mCount) {
            result = 1;
        } else {
            u8 banned = 0;
            if (item >= 0x77 && item <= 0x171 && !(gItemFlags[item - 0x77] & 1)) {
                banned = 1;
            }
            if (banned) {
                result = 2;
            } else if (BagDuplicate(bag, item)) {
                result = 0;
            }
        }
    }
    box->mZone->Touch();
    u16 who = by->mId;
    u16 id = box->mId;
    if (BeginHostMsg(0x272)) {
        HostWriteU16(id);
        HostWriteU16(who);
        HostWriteU16(item);
        HostWriteU8(result);
        EndHostMsg();
    }
    box->OnItem(by, item, result);
    return result == 0;
}

// The player's bag (SPlayer's override; the original defines it here).
SBag* SPlayer::GetBag() {
    return (SBag*)m4C8;
}

// Spawns a creature near it for the opener (0x273).
extern "C" u8 fn_4_1702C(SAbioBox* box, SCreature* by) {
    SCreature* spawned = by->mZone->SpawnRandom(&box->mPos, 9);
    box->mZone->Touch();
    u16 who = by->mId;
    u16 id = box->mId;
    if (BeginHostMsg(0x273)) {
        HostWriteU16(id);
        HostWriteU16(who);
        HostWriteS8(spawned != 0);
        EndHostMsg();
    }
    box->OnSpawn(by, spawned);
    return 1;
}

// Adds to the opener's score (0x274).
extern "C" void fn_4_17124(SAbioBox* box, SAccountPlayer* by, u16 score) {
    by->SetScore(by->m5C0 + score, by->m5C4);
    box->mZone->Touch();
    u16 who = by->mId;
    u16 id = box->mId;
    if (BeginHostMsg(0x274)) {
        HostWriteU16(id);
        HostWriteU16(who);
        HostWriteU16(score);
        EndHostMsg();
    }
    box->OnScore(by, score);
}

extern "C" u8 fn_4_17214(SAbioBox* box, SCreature* by, u16 amount) {
    Phenomenon* p = new PhenomenonHealHp(amount, VariantB(0xC1, by->unk2));
    u8 done = fn_4_173B0(box, by, p, 3);
    if (p) {
        delete p;
    }
    return done;
}

extern "C" u8 fn_4_172A8(SAbioBox* box, SCreature* by, u16 amount) {
    Phenomenon* p = new PhenomenonHealPow(amount);
    u8 done = fn_4_173B0(box, by, p, 4);
    if (p) {
        delete p;
    }
    return done;
}

extern "C" u8 fn_4_17328(SAbioBox* box, SCreature* by, int condition, u8 code) {
    Phenomenon* p = new PhenomenonCondition(condition, 3);
    u8 done = fn_4_173B0(box, by, p, code);
    if (p) {
        delete p;
    }
    return done;
}

// Applies a phenomenon to the opener and sends the result (0x275).
extern "C" u8 fn_4_173B0(SAbioBox* box, SCreature* by, Phenomenon* p, u8 code) {
    u8 done = 0;
    TechniqueMsg msg;
    if (p) {
        PhenomenonResult result;
        result.mFlags = 0;
        result.mDamageResult = 0;
        done = 1;
        by->Receive(p, &result, box);
        msg.Add(&result);
    }
    box->mZone->Touch();
    mpsStream* out = (mpsStream*)gSManualMsgSender.Begin(0x275);
    out->WriteS16(box->mId);
    out->WriteU8(code);
    out->WriteU32(msg.mWriter.Size());
    out->WriteData(msg.mWriter.Begin(), msg.mWriter.Size());
    gSManualMsgSender.Send();
    box->OnPhenomenon(by, code, done);
    return done;
}

// An elemental hit on the opener (kinds 7-11: normal, fire, wind, cold, lightning).
extern "C" u8 fn_4_174F0(SAbioBox* box, SCreature* by, int kind, u16 amount, s16 power) {
    Phenomenon* p;
    switch (kind) {
    case 7:
        p = new PhenomenonDamageNormal(3, amount, 0x1E);
        break;
    case 8:
        p = new PhenomenonFire(3, amount, 0x1E);
        break;
    case 9:
        p = new PhenomenonWind(3, amount, 0x1E, 1, power, AttackInfo(0x96, 1, 0xF0, 1, 0x14A, 1));
        break;
    case 10:
        p = new PhenomenonCold(3, amount, 0x1E, power, AttackInfo(0x96, 1, 0xF0, 1, 0x14A, 1));
        break;
    case 11:
        p = new PhenomenonLightning(3, amount, 0x1E, power, AttackInfo(0x96, 1, 0xF0, 1, 0x14A, 1));
        break;
    default:
        HANG();
    }
    u8 done = fn_4_173B0(box, by, p, kind);
    if (p) {
        delete p;
    }
    return done;
}

// A monster's drop: one of its items that can drop, by weight.
struct DropChoice {
    u16 mItem;
    u8 mUpTo;
    u8 unk3;
};

struct MonsterDrops {
    /* 0x0 */ u8 unk0[3];
    /* 0x3 */ u8 mCount;
    /* 0x4 */ u8 unk4[6];
    /* 0xA */ struct {
        s16 mWeight;
        u8 mSkip;
        u8 unk3;
        u16 mItem;
        u8 unk6[2];
    } mDrops[8];
};
// The drops that can fall, with their running weights.
struct DropList {
    void Add(const DropChoice& c) {
        DropChoice* d = &mChoices[mCount++];
        d->mItem = c.mItem;
        d->mUpTo = c.mUpTo;
        if (mCount > 8) {
            HANG();
        }
    }

    DropChoice& At(int i) {
        if (i >= mCount) {
            HANG();
        }
        return mChoices[i];
    }

    int mCount;
    DropChoice mChoices[8];
};
extern const u8 lbl_4_rodata_17A58[]; // the monster table (0x4A bytes each)

u16 MonsterItem(int monster) {
    const MonsterDrops* m = (const MonsterDrops*)(lbl_4_rodata_17A58 + (s16)MonsterStat28(monster) * 0x4A);
    DropList list;
    list.mCount = 0;
    u8 prev = 0;
    u8 total = 0;
    for (u8 i = 0; i < m->mCount; i++) {
        if (m->mDrops[i].mSkip) {
            break;
        }
        u16 item = m->mDrops[i].mItem;
        if (fn_4_118C(item)) {
            DropChoice c = {0};
            u8 upTo = total + m->mDrops[i].mWeight - prev;
            c.mItem = item;
            c.mUpTo = upTo;
            list.Add(c);
            total = upTo;
        }
        prev = (u8)m->mDrops[i].mWeight;
    }
    if (list.mCount == 0) {
        return 0;
    }
    u8 roll = fn_8001A830(&lbl_801ACAA4, 0, total - 1);
    for (u8 i = 0; i < list.mCount; i++) {
        if (roll < list.At(i).mUpTo) {
            return list.At(i).mItem;
        }
    }
    // No return here: the original falls off the end (the roll is always
    // below the last running weight, so it never gets here).
    // NONMATCHING: the drop's item lands in r31 (r26 in the original) and
    // the roll compare is cmplw (cmpw); the open-coded copy under
    // opt_dead_assignments off scored 96.3 but kept a dead local.
}
