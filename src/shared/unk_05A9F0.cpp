// MotionPlayer (client and alone): plays a motion on a creature: picks the
// motion's definition for the creature's kind, starts its effects and
// sounds, shows or hides the player's weapon and shield, and counts it
// down a frame at a time. Placeholder names.
// NONMATCHING: draft.
#include "types.h"
#ifdef MODULE_ALONE
#include "alone/unk_05A9F0.h"
#endif
#include "game/StateCC.h"
#include "game/Effect.h"
#include "game/common.h"

extern "C" {
void* memcpy(void* dst, const void* src, u32 n);
f32 fn_800080C4(const void* keys);                        // a colour fade's start (main.dol)
void fn_80007F40(Color* out, const void* keys, f32 t);    // the colour along it
extern const MotionDef lbl_3_rodata_27790[];              // gMotionDefs
}
void CreatureEffect(CCreature* c, int anim, u8 priority, int mode, bool hold, int arg, int speed);
void PlaySoundAt(int sound, const Vec3& pos, int volume, int delay);

// A motion's definitions: the first and how many (one per creature kind).
struct MotionDefRange {
    int mFirst;
    s16 mCount;
};
extern "C" const MotionDefRange lbl_3_rodata_27090[];

void MotionEffectStart(int motion, CCreature* creature);
void MotionEffectSound(int motion, CCreature* creature);

extern "C" const MotionDef* fn_3_5A9F0(int index) {
    if (index >= 0x1B0) {
        while (true) {
        }
    }
    return &lbl_3_rodata_27790[index];
}

// The definition of a motion for a creature kind.
extern "C" int fn_3_5AA10(int motion, int kind) {
    if (motion >= 0xE0) {
        while (true) {
        }
    }
    if (kind == 0) {
        while (true) {
        }
    }
    u8 code = gCreatureKindTable[kind];
    const MotionDefRange* r = &lbl_3_rodata_27090[motion];
    if (r->mCount == 1) {
        return r->mFirst;
    }
    for (int i = 0; i < r->mCount; i++) {
        if (code == lbl_3_rodata_27790[r->mFirst + i].mKind) {
            return r->mFirst + i;
        }
    }
    for (int i = 0; i < r->mCount; i++) {
        if (lbl_3_rodata_27790[r->mFirst + i].mKind == 0xFF) {
            return r->mFirst + i;
        }
    }
    return r->mFirst;
}

static inline int KindOf(CCreature* c) {
    int kind = c->mModel->mKind;
    return kind ? kind : c->unk2;
}

extern "C" int fn_3_5AAD4(MotionPlayer* p) {
    if (p->mIndex >= 0x165) {
        return 1;
    }
    if (p->mMotion == 0 || p->mMotion == 1) {
        return 1;
    }
    return 2;
}

MotionPlayer::MotionPlayer() {}

void MotionPlayer::Start(int motion, CCreature* creature) {
    mMotion = motion;
    mIndex = fn_3_5AA10(motion, KindOf(creature));
    mCurFrame = 0;
    const MotionDef* def = fn_3_5A9F0(mIndex);
    memcpy(Def(), def, 0x80);
    mCreature = creature;
    CCreature* c = mCreature;
    if (c->mType & 0x10) {
        switch (Def()->mShow & 3) {
        case 0:
            ((AppearanceCPlayer*)c->mModel)->SetWeaponShow(0);
            break;
        case 1:
            ((AppearanceCPlayer*)c->mModel)->SetWeaponShow(1);
            break;
        case 2:
            ((AppearanceCPlayer*)c->mModel)->SetWeaponShow(2);
            break;
        }
        switch (Def()->mShow & 0xC) {
        case 0:
        case 4:
            ((AppearanceCPlayer*)c->mModel)->SetShieldShow(0);
            break;
        case 8:
            ((AppearanceCPlayer*)c->mModel)->SetShieldShow(1);
            break;
        }
    }
    MotionEffectStart(mMotion, mCreature);
    MotionEffectSound(mMotion, mCreature);
}

void MotionEffectStart(int motion, CCreature* creature) {
    const MotionDef* def = fn_3_5A9F0(fn_3_5AA10(motion, KindOf(creature)));
    for (u32 i = 0; i < 2; i++) {
        const EffectSpec* spec = (const EffectSpec*)def->mEffects[i];
        EffectPtr<EffectCCr> e;
        e.mEffect = 0;
        if ((u32)spec->mId == 0xFFFFFFFF) {
            break;
        }
        e.Set(new (4) EffectCCr(spec, creature));
    }
}

void MotionEffectSound(int motion, CCreature* creature) {
    const MotionDef* def = fn_3_5A9F0(fn_3_5AA10(motion, KindOf(creature)));
    for (u32 i = 0; i < 2; i++) {
        if (def->mSounds[i].mId != -1) {
            PlaySoundAt(def->mSounds[i].mId, creature->GetPosition(), def->mSounds[i].mVolume, def->mSounds[i].mDelay);
        }
    }
}

extern "C" void fn_3_5AEEC(MotionPlayer* p, MotionDef* def);

#pragma push
#pragma opt_common_subs off
u8 MotionPlayer::IsDone() {
    if (!mCreature) {
        return 0;
    }
    fn_3_5AEEC(this, Def());
    if (fn_800080C4(Def()->mColorKeys) >= 0.0f) {
        Color color;
        Appearance* model = mCreature->mModel;
        fn_80007F40(&color, Def()->mColorKeys, mCurFrame);
        model->SetColor(Def()->mColorSlot, &color);
    }
    mCurFrame++;
    Def()->mEnd--;
    Def()->mLength--;
    Def()->mFrame--;
    if (Def()->mLength == 0) {
        return 1;
    }
    return 0;
}
#pragma pop

// The definition's creature effect, when its end frame comes.
extern "C" void fn_3_5AEEC(MotionPlayer* p, MotionDef* def) {
    if (def->mEnd == 0 && def->mEffect) {
        if (((CreatureStatus*)p->mCreature->GetStatus())->unk2[0] == 3 && p->mMotion >= 0x77 && p->mMotion <= 0x89) {
            return;
        }
        s16 a = def->m1A;
        CreatureEffect(p->mCreature, def->mEffect, fn_3_5AAD4(p), def->m15, a == 0, a, 1);
    }
}

void MotionPlayer::Stop() {
    CCreature* c = mCreature;
    if (c) {
        if ((c->mType & 0x10) && c->mModel) {
            ((AppearanceCPlayer*)c->mModel)->SetWeaponShow(0);
            ((AppearanceCPlayer*)c->mModel)->SetShieldShow(0);
        }
        if (fn_800080C4(Def()->mColorKeys) >= 0.0f) {
            mCreature->mModel->SetColor(0, &COLOR_WHITE);
        }
        mCreature = 0;
    }
}

int MotionPlayer::GetFrame() {
    return lbl_3_rodata_27790[mIndex].mFrame;
}

s16 MotionPlayer::GetLength() {
    return lbl_3_rodata_27790[mIndex].mLength;
}

int MotionPlayer::GetEndFrame() {
    return lbl_3_rodata_27790[mIndex].mEnd;
}

int MotionLength(int motion, int kind) {
    return fn_3_5A9F0(fn_3_5AA10(motion, kind))->mFrame;
}

int MotionParam6(int motion, int kind) {
    return fn_3_5A9F0(fn_3_5AA10(motion, kind))->m6;
}

int MotionParam8(int motion, int kind) {
    return fn_3_5A9F0(fn_3_5AA10(motion, kind))->m8;
}

int MotionParamC(int motion, int kind) {
    return fn_3_5A9F0(fn_3_5AA10(motion, kind))->mC;
}

int MotionParam10(int motion, int kind) {
    return fn_3_5A9F0(fn_3_5AA10(motion, kind))->m10;
}
