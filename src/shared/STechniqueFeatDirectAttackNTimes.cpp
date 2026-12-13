// A technique (feat or spell) on the host. Placeholder names.
#include "game/STechnique.h"
#include "game/StateCC.h"

#include "shared/STechniqueDirectAttack.inc"

// Whether the result is a hit (ResultHit; defined after Execute, which
// calls it out of line).
static u8 IsHit(PhenomenonResult* r);

STechniqueFeatDirectAttackNTimes::STechniqueFeatDirectAttackNTimes(TechniqueParam& param) : STechnique(param) {}

// Draft: register allocation differs once IsHit is a call (the params get
// r22-r24, not r29-r31); with IsHit inlined they match.
void STechniqueFeatDirectAttackNTimes::Execute(SCreature* owner, s16* time) {
    TechniqueMsg msg;
    s16 stun;
    SCreature* target = owner->mZone->Find(mTarget);
    owner->OnTechniqueTarget(target);
    *time = Power(owner);
    int n = 0;
    s16 motion = -1;
    int damage = 0;
    stun = 0;
    ActionTarget hits[4];
    for (int i = 0; i < Count(); i++) {
        if (i >= 4) {
            HANG();
        }
        PhenomenonDamage* phenomenon = MakeAttack(owner, i);
        if (!phenomenon) {
            HANG();
        }
        if (target->mHp > 0) {
            ActionTarget result;
            target->Receive(phenomenon, (PhenomenonResult*)&result, owner);
            msg.Add((PhenomenonResult*)&result);
            SItem* weapon = PlayerEquipped((SAccountPlayer*)owner, 0);
            if (weapon) {
                weapon->OnHit(owner, target, (PhenomenonResult*)&result);
            }
            if (IsHit((PhenomenonResult*)&result)) {
                motion = Motion(owner, i);
                hits[n] = result;
                n++;
            }
            damage += ResultDamage((PhenomenonResult*)&result);
        }
        delete phenomenon;
    }
    if (IsPowerAttack(mId)) {
        if (owner->Base()->mPower >= (s16)AttackCost(owner->mSkill20, (u8)owner->unk14)) {
            ((CCreature*)owner)->AddPower(-(s16)AttackCost(owner->mSkill20, (u8)owner->unk14));
        }
    }
    Send(owner, &msg);
    if (motion != -1) {
        target->OnAttacked(owner, motion, &stun, damage);
    }
    *time = MaxS16(*(u16*)time, stun);
}

static u8 IsHit(PhenomenonResult* r) {
    return ResultHit(r);
}

int STechniqueFeatDirectAttackNTimes::Rate(SCreature* owner, bool flag) {
    TechniqueMsg msg;
    SCreature* target = owner->mZone->Find(mTarget);
    if (!target) {
        return 0;
    }
    int total = 0;
    for (int i = 0; i < Count(); i++) {
        if (i >= 4) {
            HANG();
        }
        PhenomenonDamage* phenomenon = MakeAttack(owner, i);
        if (!phenomenon) {
            HANG();
        }
        total += target->WouldReceive(owner, mId, phenomenon, flag ? 1 : 0);
        delete phenomenon;
    }
    int maxHp = (s16)((CCreature*)target)->GetMaxHp();
    return total < maxHp ? total : maxHp;
}
