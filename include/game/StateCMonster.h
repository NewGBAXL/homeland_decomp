#ifndef GAME_STATECMONSTER_H
#define GAME_STATECMONSTER_H

#include "types.h"
#include "game/CCreature.h"
#include "game/TState.h"

class CMonster;

// An action state of a monster (CMonster.cpp); GetId is 0 by default. States
// are built in one of two 4-byte buffers in the monster, the one the current
// state is not using.
class ActionStateCMonster : public TState<CMonster> {
public:
    virtual int GetId() { return 0; } // slot 0x14
    static void* operator new(unsigned long size, CMonster* owner);
};

// The current state of an owner, with room for N-byte states; the vtable
// pointer follows the data.
template <class T, int N>
class TStateHandler {
public:
    TStateHandler() {}
    ~TStateHandler() {}

    void Change(TState<T>* state) {
        if (state && mState == state) {
            while (true) {
            }
        }
        if (mState) {
            mState->Exit(mOwner);
        }
        mState = state;
        if (mState) {
            mState->Enter(mOwner);
        }
    }

    /* 0x00 */ TState<T>* mState;
    /* 0x04 */ T* mOwner;
    /* 0x08 */ u8 mBuffers[2][N];
    /* 0x10 */ // vtable
    virtual TState<T>* Get() { return mState; }
};

// A monster on the client (CMonster.cpp). Placeholder names.
class CMonster : public CCreature {
public:
    class ActionStateCMonsterHandler : public TStateHandler<CMonster, 4> {
    public:
        virtual ActionStateCMonster* Get() { return (ActionStateCMonster*)mState; }
    };

    CMonster(u16 id, int a, int b, int c, int d, s16 e, f32 f);
    virtual void VBC();
    virtual const char* GetName();
    virtual void V90();
    virtual u8 VA0();
    int GetStateId();
    u8 CountPreBinders();
    void StartPreBind(void* by, const Vec2* to, const f32* angle, u8 slow);
    void EndPreBind();
    u8 HasPreBinder();
    void UpdateBinders();
    void StartBind(CCreature* binder); // (the binder is unused)
    void EndBind();
    virtual u8 CanGuard() const;
    u8 IsBoundBy(CCreature* other);
    virtual int VD0();
    virtual void VDC();
    virtual BinderList VA4(int flags);
    virtual void VA8();
    virtual void VB0(const Vec2* to);
    virtual u8 V70() const;
    virtual u8 V64(Creature* other) { return IsBoundBy((CCreature*)other); } // IsAlly

    /* 0x3B8 */ ActionStateCMonsterHandler mStates;
    /* 0x3CC */ u8 m3CC;
};

#endif
