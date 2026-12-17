// The script VM's thread (alone unk_11A5D0, server unk_0AE828): a bytecode
// interpreter. A thread has a value stack, a frame, a program counter and
// a run state; Step decodes one opcode's arguments by its type string and
// calls its handler through a member-function table. gScriptManager is the
// running thread; beside it sit a running flag and the jump buffer that
// script errors longjmp to. Those two are statics: Run and ScriptObjValue
// address all three from the .bss base, which MWCC does only when the
// function touches file statics. Names are placeholders.
// NONMATCHING: all functions are written. Left:
// - OpStoreLocal/OpStoreArg: the original keeps one default-constructed
//   value (li -1 at entry), stores the pop into it before the void check
//   and passes it straight to Set; ours copies it to a second slot. Tried:
//   PopValue() as the argument (NRVO doesn't happen), copy-init, a
//   pointer/reference check helper, an index local.
// - OpStoreGlobal: the original stores the popped value to a slot before
//   the check and again after; PopValue gets all but the first store.
// - PopArgCount: one cmplwi scheduled a line late (CopyUp helper).
// - Unwind: cmplw operands swapped. Unwind's helpers are really
//   StateSCreatureEvent::GetScriptId and Next(ScriptObj*, u8); calling
//   them adds a clrlwi on the flag, so Unwind's own flag is probably a
//   u8 too (its symbol name Unwind__9ScriptObjFi is ours).
// - FillArray: the two Make temporaries' stack slots are swapped.
// The handler table is a member-pointer
// array with an initializer, which MWCC fills in __sinit; that also makes
// it address this file's statics from one base, as the original does.
#include "types.h"

extern "C" {
void* memcpy(void* dst, const void* src, unsigned long n);
int __setjmp(long* env);
}
typedef long jmp_buf[100];

struct ScriptValue {
    ScriptValue() { mRaw = -1; }

    int mRaw;

    static ScriptValue Make(int raw);
    int ToInt() const;
    int Tag() const { return mRaw & 3; }
};
extern ScriptValue gScriptNil;
extern ScriptValue gScriptEmpty;
extern ScriptValue gScriptUnnamed;
const char* ScriptValueString(const ScriptValue* v, void* context);

struct ScriptObject;
struct ScriptInstance;
void* ScriptValueText(ScriptValue* v);
ScriptValue GetScriptSlot(ScriptObject* obj, int index);
ScriptValue GetScriptElement(ScriptObject* obj, int index);
void SetScriptSlot(ScriptObject* obj, int index, ScriptValue value);
void SetScriptElement(ScriptObject* obj, int index, ScriptValue value);
int ScriptRawOf(void* p);
int ScriptValueIsTrue(ScriptValue* v);
const char* ScriptName(void* context, u32 id);

// A native builtin (ScriptBuiltins120990.cpp).
struct ScriptBuiltinEntry {
    ScriptValue (*mFunc)(int argc, ScriptValue* argv);
    void* unk4;
};
#if defined(MODULE_ALONE)
#define gScriptBuiltins lbl_2_data_2D9D0 // link-all: the table's real name (OpCallBuiltin)
#elif defined(MODULE_SERVER)
#define gScriptBuiltins lbl_4_data_14EE8
#endif
extern ScriptBuiltinEntry gScriptBuiltins[];
ScriptObject* GetScriptObject(void* id);
ScriptObject* CheckScriptZero(ScriptValue* v);
void* WorldLookup(void* id);
void* HostWorld149FEC(void* self); // alone 0x149FEC
void ScriptVarSet(u32 kind, u32 index, ScriptValue* value); // alone 0x1472D8 (Host147250)
ScriptValue ScriptVarGet(u32 kind, u32 index);             // alone 0x1474AC (Host147250)

// The zone, as the clock (the server's fields sit 0x40 later).
struct ThreadClock {
#ifdef MODULE_SERVER
    /* 0x000 */ u8 unk0[0x518];
#else
    /* 0x000 */ u8 unk0[0x4D8];
#endif
    /* 0x4D8 */ int mFrameTicks;
    /* 0x4DC */ u8 unk4DC[4];
    /* 0x4E0 */ u8 m4E0[0xC];
    /* 0x4EC */ void* mOwnerThread;
    /* 0x4F0 */ u8 m4F0;
    /* 0x4F1 */ u8 unk4F1[0x540 - 0x4F1];
    /* 0x540 */ u8 mStrings[1];
};
void ClockCall106E58(void* p);                               // alone 0x106E58
// SZone::ReleasePlayers (alone 0x104768): the clock is the zone; called by
// its symbol name since SZone's class isn't visible here.
extern "C" void ReleasePlayers__5SZoneFii(ThreadClock* zone, void* thread, int how);
void ThreadsCall11F01C(void* b, void* thread);               // alone 0x11F01C

struct WorldObjectView {
    u8 unk0[0x244];
    struct Sub {
        virtual void V0();
        virtual void V4();
        virtual void V8();
        virtual int GetKind(); // slot 0x14 (the action state's id)
    }* mSub;
};
int SubWaitId(void* sub);                                    // alone 0xDDE58
void SubThreadEnded(void* sub, void* thread, int a);         // alone 0xDDFC8
struct ObjectRange {
    ObjectRange(struct Camera* area);
    void Next();

    /* 0x0 */ WorldObjectView** mBegin;
    /* 0x4 */ WorldObjectView** mEnd;
    /* 0x8 */ WorldObjectView** mCur;
};

extern "C" char* strcpy(char* dst, const char* src);
extern int lbl_804D6DA4;                                     // main.dol: a mode flag
// Something with a name (its vtable pointer is at 0x54).
class NamedObject {
public:
    u8 unk0[0x54];
    virtual void V8();
    virtual void VC();
    virtual const char* GetName();
};
NamedObject* PlayerC9C70();                                  // alone 0xC9C70
NamedObject* PlayerC9CAC();                                  // alone 0xC9CAC
// SCreature::PlayerName (the creature's name for scripts), by its symbol.
extern "C" void PlayerName__9SCreatureFPc(void* creature, char* out);
void ScriptValueFormat(ScriptValue* v, char* out, void* context);
int ScriptFormatAll(void* context, int count, ScriptValue* values, char* out, int size);
class ScriptClass;
struct ScriptMemberRef {
    const char* mName;
    u8* mCode;
    int mArgCount;
};
ScriptClass* ScriptClassAt(void* image, int index);
class ScriptClass {
public:
    bool FindMethod(u32 id, ScriptMemberRef* out);
    bool FindVariable(u32 id, ScriptMemberRef* out);
    bool GetVariable(int index, ScriptMemberRef* out);
    bool FindVariableByName(const char* name, ScriptMemberRef* out);
};
struct ScriptInstanceView {
    u8 unk0[8];
    ScriptClass* mClass;
};

class ScriptStack {
public:
    enum { SIZE = 0x60 };

    ScriptStack();
    void Add();
    void Sub();
    void Mul();
    void Div();
    void Neg();
    void Greater();
    void Less();
    void GreaterEqual();
    void LessEqual();
    void Equal(void* context);
    void NotEqual(void* context);
    void And();
    void Or();
    void Not();
    void Rotate(int n);
    void Swap();
    ScriptValue* At(int i);
    ScriptValue Peek(int depth);
    void Set(int i, ScriptValue v);

    void Push(ScriptValue v) {
        if ((u32)mTop >= SIZE) {
            while (true) {
            }
        }
        mStack[mTop++] = v;
    }
    void Drop(u32 n) { mTop -= n; }
    ScriptValue Pop() {
        if (mTop <= 0) {
            while (true) {
            }
        }
        return mStack[--mTop];
    }

    /* 0x000 */ ScriptValue mStack[SIZE];
    /* 0x180 */ int mTop;
};

class AmeThreadArray {
public:
    void* Alloc(u32 size);
    void Remove(void* p);
    int IdOf(void* p);

    /* 0x0000 */ u8 unk0[0x9224];
    /* 0x9224 */ void* mB;
    /* 0x9228 */ ThreadClock* mA;
};

struct ScriptFrame {
    ScriptInstance* mSelf;
    int mFrame;
    int mArgCount;
    u8* mPc;
};

struct ScriptWait {
    void* mA;
    void* mB;
};

class ScriptObj {
public:
    static void* operator new(unsigned long size, AmeThreadArray* array);
    ScriptObj(AmeThreadArray* array, const char* name, ScriptClass* cls, u8* code, ScriptValue* args, int argc);
    ScriptObj(AmeThreadArray* array, const char* name, ScriptInstance* self, u8* code, ScriptValue* args, int argc);
    void Init(AmeThreadArray* array, const char* name, ScriptInstance* self, u8* code, ScriptValue* args, int argc);
    int Read16();
    int Read32();
    int ReadArg(char type);
    void AddWait(void* a, void* b);
    void RemoveWait(void* a, void* b);
    void Run();
    void Suspend();
    void Sleep(f32 seconds);
    int Step();
    int OpNop(int* args);
    int OpPushZero(int* args);
    int OpPushOne(int* args);
    int OpPushByte(int* args);
    int OpPushRaw(int* args);
    int OpDup(int* args);
    int OpOver(int* args);
    int OpSwap(int* args);
    int OpPushNils(int* args);
    int OpStoreArg(int* args);
    int OpLoadArg(int* args);
    int OpStoreLocal(int* args);
    int OpLoadLocal(int* args);
    int OpLoadLocalAt(int* args);
    int OpPushArgCount(int* args);
    int OpStoreSlot(int* args);
    int OpLoadSlot(int* args);
    int OpPushSelf(int* args);
    int OpStoreGlobal(int* args);
    int OpLoadGlobal(int* args);
    int OpStoreElement(int* args);
    int OpLoadElement(int* args);
    int OpFillSlot(int* args);
    int OpFillLocal(int* args);
    int OpFillArg(int* args);
    int OpDrop(int* args);
    int OpAdd(int* args);
    int OpSub(int* args);
    int OpMul(int* args);
    int OpDiv(int* args);
    int OpNeg(int* args);
    int OpGreater(int* args);
    int OpLess(int* args);
    int OpGreaterEqual(int* args);
    int OpLessEqual(int* args);
    int OpEqual(int* args);
    int OpNotEqual(int* args);
    int OpAnd(int* args);
    int OpOr(int* args);
    int OpNot(int* args);
    int OpJump(int* args);
    int OpJumpIfTrue(int* args);
    int OpJumpIfFalse(int* args);
    int OpCallSelf(int* args);
    int OpCallSelfLocal(int* args);
    int OpCallClass(int* args);
    int OpCallObject(int* args);
    int OpCallObjectRotated(int* args);
    int OpCallBuiltin(int* args);
    int OpPrint(int* args);
    int OpReturn(int* args);
    int OpReturnEmpty(int* args);
    int OpEnd(int* args);
    int OpEndEmpty(int* args);
    int OpMessage1(int* args);
    int OpMessage2(int* args);
    int OpMessage3(int* args);
    int OpClearText(int* args);
    int OpAppendValue(int* args);
    int OpAppendName(int* args);
    int OpAppendInitial(int* args);
    int OpAppendPlayerName(int* args);
    int OpPushUnnamed(int* args);
    void FillArray(ScriptValue v);                             // alone 0x11CD60
    void CallMember(ScriptInstance* self, int name, int argc);  // alone 0x11CB5C
    void CallLocal(ScriptInstance* self, int name, int argc);  // alone 0x11CC64
    void CallClass(int cls, int name, int argc);              // alone 0x11CA34
    int PopArgCount();                                         // alone 0x11C9C0
    void Print(int n);                                         // alone 0x11D028
    void Unwind(int a);

    ScriptValue PopValue() {
        ScriptValue v = mStack.Pop();
        if ((u32)v.mRaw == 0xFFFFFFFB) {
            while (true) {
            }
        }
        return v;
    }

    /* 0x000 */ AmeThreadArray* mArray;
    /* 0x004 */ int mId;
    /* 0x008 */ void* mStrings;
    /* 0x00C */ ScriptStack mStack;
    /* 0x190 */ ScriptInstance* mSelf;
    /* 0x194 */ int mFrame;
    /* 0x198 */ int mArgCount;
    /* 0x19C */ u8* mPc;
    /* 0x1A0 */ ScriptFrame mFrames[10];
    /* 0x240 */ int mDepth;
    /* 0x244 */ int mState;
    /* 0x248 */ u8 mPending;
    /* 0x24C */ int mWait;
    /* 0x250 */ ScriptWait mWaits[4];
    /* 0x270 */ char mText[0x100];
    /* 0x370 */ int mTextLength;
    /* 0x374 */ const char* mName;
};

// The running thread (global: other units read it), a running flag and
// the jump buffer script errors return to.
ScriptObj* gScriptManager;
static u8 sScriptRunning;
static jmp_buf sScriptJump;

void ScriptObjStop(ScriptObj* obj);

void* ScriptObj::operator new(unsigned long size, AmeThreadArray* array) {
    void* p = array->Alloc(size);
    if (p == 0) {
        while (true) {
        }
    }
    return p;
}

ScriptObj::ScriptObj(AmeThreadArray* array, const char* name, ScriptClass* cls, u8* code, ScriptValue* args, int argc) {
    mDepth = 0;
    Init(array, name, 0, code, args, argc);
}

ScriptObj::ScriptObj(AmeThreadArray* array, const char* name, ScriptInstance* self, u8* code, ScriptValue* args, int argc) {
    mDepth = 0;
    if (self == 0) {
        while (true) {
        }
    }
    Init(array, name, self, code, args, argc);
}

void ScriptObj::Init(AmeThreadArray* array, const char* name, ScriptInstance* self, u8* code, ScriptValue* args, int argc) {
    mArray = array;
    mName = name;
    mStrings = array->mA->mStrings;
    mId = mArray->IdOf(this);
    mStack.mTop = 0;
    for (int i = 0; i < argc; i++) {
        mStack.Push(args[i]);
    }
    mSelf = self;
    mFrame = 0;
    mPc = code;
    mArgCount = argc;
    mDepth = 0;
    mState = 0;
    mPending = 1;
    mWait = 0;
    for (int i = 0; i < 4; i++) {
        mWaits[i].mB = 0;
        mWaits[i].mA = 0;
    }
    mText[0] = 0;
    mTextLength = 0;
}

int ScriptObj::Read16() {
    u8 hi = *mPc++;
    return (hi << 8) | *mPc++;
}

int ScriptObj::Read32() {
    int v = *mPc++ << 24;
    v |= *mPc++ << 16;
    v |= *mPc++ << 8;
    v |= *mPc++;
    return v;
}

int ScriptObj::ReadArg(char type) {
    switch (type) {
    case 'b':
        return *mPc++;
    case 's':
        return Read16();
    default:
        return Read32();
    }
}

// Other units pass the running thread as a ScriptManager*.
struct ScriptManager {
    AmeThreadArray* mArray;
};

void* ScriptCall11A8EC(ScriptManager* mgr) {
    return mgr->mArray->mB;
}

void ScriptObj::AddWait(void* a, void* b) {
    if (a == 0) {
        while (true) {
        }
    }
    for (int i = 0; i < 4; i++) {
        ScriptWait* w = &mWaits[i];
        if (w->mA == 0) {
            w->mA = a;
            w->mB = b;
            return;
        }
    }
    while (true) {
    }
}


void ScriptObj::RemoveWait(void* a, void* b) {
    if (a == 0) {
        while (true) {
        }
    }
    for (int i = 0; i < 4; i++) {
        ScriptWait* w = &mWaits[i];
        if (w->mA == a && w->mB == b) {
            w->mA = 0;
            w->mB = 0;
            return;
        }
    }
}

static inline ScriptInstance* CurrentSelf() {
    ScriptObj* t = gScriptManager;
    if (t == 0) {
        while (true) {
        }
    }
    return t->mSelf;
}

ScriptInstance* ScriptCurrentSelf() {
    return CurrentSelf();
}

ScriptObject* CurrentScriptArray() {
    return GetScriptObject(ScriptCurrentSelf());
}

ScriptObject* CurrentObjArray() {
    return CheckScriptZero((ScriptValue*)ScriptCurrentSelf());
}

void* HostWorld1426Get() {
    return HostWorld149FEC(ScriptCurrentSelf());
}

struct SelfKind {
    int mKind;
    u8 unk4[0x98 - 4];
    void* m98;
};

void* CurrentWorld13C() {
    SelfKind* self = (SelfKind*)ScriptCurrentSelf();
    if (self->mKind != 4) {
        while (true) {
        }
    }
    return WorldLookup(self);
}

void* CurrentSelf98() {
    SelfKind* self = (SelfKind*)ScriptCurrentSelf();
    if (self->mKind != 5) {
        while (true) {
        }
    }
    return self->m98;
}

ScriptValue ScriptObjValue(ScriptObj* t, int untilReturn) {
    ScriptObj* saved = gScriptManager;
    jmp_buf savedJump;
    memcpy(savedJump, sScriptJump, sizeof(jmp_buf));
    int depth = t->mDepth;
    u8 savedRunning = sScriptRunning;
    if (depth < 1) {
        untilReturn = 0;
    }
    ScriptValue result;
    gScriptManager = t;
    sScriptRunning = 1;
    if (__setjmp(sScriptJump) != 0) {
        result = gScriptNil;
    } else {
        int r;
        while ((r = t->Step()) != 3) {
            if (r == 5) {
                break;
            }
            if (r != 0) {
                while (true) {
                }
            }
            if ((u8)untilReturn && t->mDepth < depth) {
                break;
            }
        }
        if (r == 5) {
            result = gScriptNil;
        } else {
            result = t->mStack.Pop();
        }
    }
    sScriptRunning = savedRunning;
    memcpy(sScriptJump, savedJump, sizeof(jmp_buf));
    gScriptManager = saved;
    if (!(u8)untilReturn) {
        t->Unwind(0);
        t->mState = 3;
        ScriptObjStop(t);
    }
    return result;
}

void ScriptObj::Run() {
    if (mState == 1) {
        if (mWait > 0) {
            mWait -= mArray->mA->mFrameTicks;
        }
        if (mWait <= 0) {
            mState = 0;
        }
    }
    if (mState == 0) {
        gScriptManager = this;
        sScriptRunning = 1;
        if (__setjmp(sScriptJump) != 0) {
            gScriptManager = 0;
            sScriptRunning = 0;
            ScriptObjStop(this);
            return;
        }
        int r;
        do {
            r = Step();
        } while (r == 0);
        gScriptManager = 0;
        sScriptRunning = 0;
        if (r == 3) {
            Unwind(0);
            mState = 3;
            ScriptObjStop(this);
        } else if (r == 4) {
            ScriptObjStop(this);
            return;
        } else {
            mState = r;
        }
    }
    mPending = 0;
}

void ScriptObj::Suspend() {
    mWait = 1;
    mState = 1;
}

void ScriptObj::Sleep(f32 seconds) {
    mWait = (int)(30.0f * seconds);
    mState = 1;
}

void ScriptObjStart(ScriptObj* obj) {
    if (obj->mState == 2) {
        obj->mState = 0;
        obj->mPending = 1;
    }
}

typedef int (ScriptObj::*OpHandler)(int* args);

#define OP_COUNT 0x3F

// Data at the start of this file's .data that nothing here reads: three
// RGBA colors, a flag and two doubles (3.0 and 0.5, as in sqrtf).
u32 gScriptThreadColors[4] = {0xA40025FF, 0xFFD63FFF, 0x67CC67FF, 0x01000000};
double gScriptThreadConsts[2] = {3.0, 0.5};
#include "game/ServerPtmf.h" // server: three member-pointer constants follow

static u8 sOpArgCount[0x40] = {
    0, 1, 0, 0, 0, 1, 1, 1, 1, 1, 0, 0, 1, 1, 0, 2, 2, 0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 1, 1, 1, 2, 2, 3, 2, 2, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0,
};
static const char* sOpArgTypes[OP_COUNT] = {
    "0", "v", "0", "0", "0", "b", "b", "b", "b", "b", "0", "0", "b", "b", "0", "bs",
    "bs", "0", "0", "b", "b", "b", "0", "0", "0", "0", "0", "0", "0", "0", "0", "0",
    "0", "0", "0", "0", "0", "i", "i", "i", "ib", "ib", "iib", "ib", "ib", "ib", "b", "0",
    "0", "0", "0", "0", "0", "0", "0", "0", "0", "0", "0", "0", "0", "0", "b",
};
static OpHandler sOpHandlers[OP_COUNT] = {
    (OpHandler)&ScriptObj::OpNop,
    (OpHandler)&ScriptObj::OpPushRaw,
    (OpHandler)&ScriptObj::OpDup,
    (OpHandler)&ScriptObj::OpOver,
    (OpHandler)&ScriptObj::OpSwap,
    (OpHandler)&ScriptObj::OpPushNils,
    (OpHandler)&ScriptObj::OpStoreArg,
    (OpHandler)&ScriptObj::OpLoadArg,
    (OpHandler)&ScriptObj::OpStoreLocal,
    (OpHandler)&ScriptObj::OpLoadLocal,
    (OpHandler)&ScriptObj::OpLoadLocalAt,
    (OpHandler)&ScriptObj::OpPushArgCount,
    (OpHandler)&ScriptObj::OpStoreSlot,
    (OpHandler)&ScriptObj::OpLoadSlot,
    (OpHandler)&ScriptObj::OpPushSelf,
    (OpHandler)&ScriptObj::OpStoreGlobal,
    (OpHandler)&ScriptObj::OpLoadGlobal,
    (OpHandler)&ScriptObj::OpStoreElement,
    (OpHandler)&ScriptObj::OpLoadElement,
    (OpHandler)&ScriptObj::OpFillSlot,
    (OpHandler)&ScriptObj::OpFillLocal,
    (OpHandler)&ScriptObj::OpFillArg,
    (OpHandler)&ScriptObj::OpDrop,
    (OpHandler)&ScriptObj::OpAdd,
    (OpHandler)&ScriptObj::OpSub,
    (OpHandler)&ScriptObj::OpMul,
    (OpHandler)&ScriptObj::OpDiv,
    (OpHandler)&ScriptObj::OpNeg,
    (OpHandler)&ScriptObj::OpGreater,
    (OpHandler)&ScriptObj::OpLess,
    (OpHandler)&ScriptObj::OpGreaterEqual,
    (OpHandler)&ScriptObj::OpLessEqual,
    (OpHandler)&ScriptObj::OpEqual,
    (OpHandler)&ScriptObj::OpNotEqual,
    (OpHandler)&ScriptObj::OpAnd,
    (OpHandler)&ScriptObj::OpOr,
    (OpHandler)&ScriptObj::OpNot,
    (OpHandler)&ScriptObj::OpJump,
    (OpHandler)&ScriptObj::OpJumpIfTrue,
    (OpHandler)&ScriptObj::OpJumpIfFalse,
    (OpHandler)&ScriptObj::OpCallSelf,
    (OpHandler)&ScriptObj::OpCallSelfLocal,
    (OpHandler)&ScriptObj::OpCallClass,
    (OpHandler)&ScriptObj::OpCallObject,
    (OpHandler)&ScriptObj::OpCallObjectRotated,
    (OpHandler)&ScriptObj::OpCallBuiltin,
    (OpHandler)&ScriptObj::OpPrint,
    (OpHandler)&ScriptObj::OpReturn,
    (OpHandler)&ScriptObj::OpReturnEmpty,
    (OpHandler)&ScriptObj::OpEnd,
    (OpHandler)&ScriptObj::OpEndEmpty,
    (OpHandler)&ScriptObj::OpMessage1,
    (OpHandler)&ScriptObj::OpMessage2,
    (OpHandler)&ScriptObj::OpMessage3,
    (OpHandler)&ScriptObj::OpClearText,
    (OpHandler)&ScriptObj::OpAppendValue,
    (OpHandler)&ScriptObj::OpAppendName,
    (OpHandler)&ScriptObj::OpAppendInitial,
    (OpHandler)&ScriptObj::OpAppendPlayerName,
    (OpHandler)&ScriptObj::OpPushUnnamed,
    (OpHandler)&ScriptObj::OpPushZero,
    (OpHandler)&ScriptObj::OpPushOne,
    (OpHandler)&ScriptObj::OpPushByte,
};

int ScriptObj::Step() {
    const u8 op = *mPc++;
    if (op >= 0x3F) {
        while (true) {
        }
    }
    int args[3];
    for (int i = 0; i < sOpArgCount[op]; i++) {
        args[i] = ReadArg(sOpArgTypes[op][i]);
    }
    OpHandler h = sOpHandlers[op];
    return (this->*h)(args);
}

int ScriptObj::OpNop(int* args) {
    return 0;
}

int ScriptObj::OpPushZero(int* args) {
    mStack.Push(ScriptValue::Make(1));
    return 0;
}

int ScriptObj::OpPushOne(int* args) {
    mStack.Push(ScriptValue::Make(5));
    return 0;
}

int ScriptObj::OpPushByte(int* args) {
    mStack.Push(ScriptValue::Make(((s8)args[0] << 2) | 1));
    return 0;
}

int ScriptObj::OpPushRaw(int* args) {
    mStack.Push(ScriptValue::Make(args[0]));
    return 0;
}

int ScriptObj::OpDup(int* args) {
    mStack.Push(mStack.Peek(0));
    return 0;
}

int ScriptObj::OpOver(int* args) {
    mStack.Push(mStack.Peek(1));
    return 0;
}

int ScriptObj::OpSwap(int* args) {
    mStack.Swap();
    return 0;
}

int ScriptObj::OpPushNils(int* args) {
    int n = args[0];
    ScriptValue nil = ScriptValue::Make(0);
    for (int i = 0; i < n; i++) {
        mStack.Push(nil);
    }
    return 0;
}

int ScriptObj::OpStoreArg(int* args) {
    ScriptValue v;
    v = mStack.Pop();
    if ((u32)v.mRaw == 0xFFFFFFFB) {
        while (true) {
        }
    }
    mStack.Set(mFrame + (mArgCount + args[0]), v);
    return 0;
}

int ScriptObj::OpLoadArg(int* args) {
    ScriptValue v = *mStack.At(mFrame + mArgCount + args[0]);
    mStack.Push(v);
    return 0;
}

int ScriptObj::OpStoreLocal(int* args) {
    ScriptValue v;
    v = mStack.Pop();
    if ((u32)v.mRaw == 0xFFFFFFFB) {
        while (true) {
        }
    }
    mStack.Set(mFrame + args[0], v);
    return 0;
}

int ScriptObj::OpLoadLocal(int* args) {
    ScriptValue v = *mStack.At(mFrame + args[0]);
    mStack.Push(v);
    return 0;
}

int ScriptObj::OpLoadLocalAt(int* args) {
    ScriptValue v;
    v = mStack.Pop();
    if (v.Tag() != 1) {
        while (true) {
        }
    }
    v = *mStack.At(mFrame + v.ToInt());
    mStack.Push(v);
    return 0;
}

int ScriptObj::OpPushArgCount(int* args) {
    ScriptValue v = ScriptValue::Make((mArgCount << 2) | 1);
    mStack.Push(v);
    return 0;
}

int ScriptObj::OpStoreSlot(int* args) {
    ScriptValue v;
    v = mStack.Pop();
    if ((u32)v.mRaw == 0xFFFFFFFB) {
        while (true) {
        }
    }
    SetScriptSlot((ScriptObject*)mSelf, args[0], v);
    return 0;
}

int ScriptObj::OpLoadSlot(int* args) {
    mStack.Push(GetScriptSlot((ScriptObject*)mSelf, args[0]));
    return 0;
}

int ScriptObj::OpPushSelf(int* args) {
    mStack.Push(ScriptValue::Make(ScriptRawOf(ScriptCurrentSelf())));
    return 0;
}

int ScriptObj::OpStoreGlobal(int* args) {
    ScriptValue v = PopValue();
    ScriptVarSet(args[0], args[1], &v);
    return 0;
}

int ScriptObj::OpLoadGlobal(int* args) {
    mStack.Push(ScriptVarGet(args[0], args[1]));
    return 0;
}

int ScriptObj::OpStoreElement(int* args) {
    ScriptValue v = mStack.Pop();
    if ((u32)v.mRaw == 0xFFFFFFFB) {
        while (true) {
        }
    }
    ScriptValue obj = mStack.Pop();
    if (obj.Tag() != 0) {
        while (true) {
        }
    }
    ScriptValue i = mStack.Pop();
    if (i.Tag() != 1) {
        while (true) {
        }
    }
    SetScriptElement((ScriptObject*)ScriptValueText(&obj), i.ToInt(), v);
    return 0;
}

int ScriptObj::OpLoadElement(int* args) {
    ScriptValue e;
    ScriptValue obj = mStack.Pop();
    if (obj.Tag() != 0) {
        while (true) {
        }
    }
    ScriptValue i = mStack.Pop();
    if (i.Tag() != 1) {
        while (true) {
        }
    }
    e = GetScriptElement((ScriptObject*)ScriptValueText(&obj), i.ToInt());
    mStack.Push(e);
    return 0;
}

int ScriptObj::OpFillSlot(int* args) {
    FillArray(GetScriptSlot((ScriptObject*)mSelf, args[0]));
    return 0;
}

int ScriptObj::OpFillLocal(int* args) {
    FillArray(*mStack.At(mFrame + args[0]));
    return 0;
}

int ScriptObj::OpFillArg(int* args) {
    FillArray(*mStack.At(mFrame + mArgCount + args[0]));
    return 0;
}

int ScriptObj::OpDrop(int* args) {
    if (mStack.mTop <= 0) {
        while (true) {
        }
    }
    mStack.mTop--;
    return 0;
}

#define STACK_OP(name, call)            \
    int ScriptObj::name(int* args) {    \
        mStack.call;                    \
        return 0;                       \
    }

STACK_OP(OpAdd, Add())
STACK_OP(OpSub, Sub())
STACK_OP(OpMul, Mul())
STACK_OP(OpDiv, Div())
STACK_OP(OpNeg, Neg())
STACK_OP(OpGreater, Greater())
STACK_OP(OpLess, Less())
STACK_OP(OpGreaterEqual, GreaterEqual())
STACK_OP(OpLessEqual, LessEqual())
STACK_OP(OpEqual, Equal(mStrings))
STACK_OP(OpNotEqual, NotEqual(mStrings))
STACK_OP(OpAnd, And())
STACK_OP(OpOr, Or())
STACK_OP(OpNot, Not())

int ScriptObj::OpJump(int* args) {
    mPc += args[0];
    return 0;
}

int ScriptObj::OpJumpIfTrue(int* args) {
    ScriptValue v;
    v = mStack.Pop();
    if ((u8)ScriptValueIsTrue(&v)) {
        mPc += args[0];
    }
    return 0;
}

int ScriptObj::OpJumpIfFalse(int* args) {
    ScriptValue v;
    v = mStack.Pop();
    if (!(u8)ScriptValueIsTrue(&v)) {
        mPc += args[0];
    }
    return 0;
}

int ScriptObj::OpCallSelf(int* args) {
    CallMember(mSelf, args[0], (s8)args[1]);
    return 0;
}

int ScriptObj::OpCallSelfLocal(int* args) {
    CallLocal(mSelf, args[0], (s8)args[1]);
    return 0;
}

int ScriptObj::OpCallClass(int* args) {
    CallClass(args[0], args[1], (s8)args[2]);
    return 0;
}

int ScriptObj::OpCallObject(int* args) {
    ScriptValue v;
    v = mStack.Pop();
    if (v.Tag() != 0) {
        ScriptName(mStrings, args[0]);
        while (true) {
        }
    }
    CallMember((ScriptInstance*)ScriptValueText(&v), args[0], (s8)args[1]);
    return 0;
}

int ScriptObj::OpCallObjectRotated(int* args) {
    mStack.Rotate(args[1] + 1);
    ScriptValue v;
    v = mStack.Pop();
    if (v.Tag() != 0) {
        ScriptName(mStrings, args[0]);
        while (true) {
        }
    }
    CallMember((ScriptInstance*)ScriptValueText(&v), args[0], (s8)args[1]);
    return 0;
}

int ScriptObj::OpCallBuiltin(int* args) {
    ScriptBuiltinEntry* e = &gScriptBuiltins[args[0]];
    int n = (s8)args[1];
    if (n == -1) {
        n = PopArgCount();
    }
    ScriptValue argv[30];
    if (n >= 30) {
        while (true) {
        }
    }
    for (int i = n - 1; i >= 0; i--) {
        argv[i] = mStack.Pop();
    }
    ScriptValue result = e->mFunc(n, argv);
    mStack.Push(result);
    return mState;
}

int ScriptObj::OpPrint(int* args) {
    Print(args[0]);
    return 0;
}

static inline void RestoreFrame(ScriptObj* t) {
    if (t->mDepth <= 0) {
        while (true) {
        }
    }
    ScriptFrame* fr = t->mFrames;
    ScriptFrame f = fr[--t->mDepth];
    *(ScriptFrame*)&t->mSelf = f;
}
int ScriptObj::OpReturn(int* args) {
    ScriptValue result = mStack.Pop();
    mStack.Drop(mStack.mTop - mFrame);
    mStack.Push(result);
    if (mDepth > 0) {
        RestoreFrame(this);
    } else {
        if (mStack.mTop != 1) {
            while (true) {
            }
        }
        if (mFrame != 0) {
            while (true) {
            }
        }
        return 3;
    }
    return 0;
}

int ScriptObj::OpReturnEmpty(int* args) {
    mStack.Push(gScriptEmpty);
    return OpReturn(args);
}

int ScriptObj::OpEnd(int* args) {
    ScriptValue result = mStack.Pop();
    mStack.Drop(mStack.mTop);
    mStack.Push(result);
    return 3;
}

int ScriptObj::OpEndEmpty(int* args) {
    mStack.Push(gScriptEmpty);
    return OpEnd(args);
}

// The message ops pop and check their arguments; the display itself is
// not in this build.
int ScriptObj::OpMessage1(int* args) {
    char text[0x40];
    ScriptValue n = mStack.Pop();
    ScriptValue s = mStack.Pop();
    if (n.Tag() != 1) {
        while (true) {
        }
    }
    if (s.Tag() != 3) {
        while (true) {
        }
    }
    n.ToInt();
    ScriptValueFormat(&s, text, mStrings);
    return 0;
}

int ScriptObj::OpMessage2(int* args) {
    ScriptValue m;
    char text[0x40];
    ScriptValue n = mStack.Pop();
    ScriptValue s = mStack.Pop();
    if (n.Tag() != 1) {
        while (true) {
        }
    }
    if (s.Tag() != 3) {
        while (true) {
        }
    }
    n.ToInt();
    ScriptValueFormat(&s, text, mStrings);
    m = mStack.Pop();
    if (m.Tag() != 1) {
        while (true) {
        }
    }
    m.ToInt();
    return 0;
}

int ScriptObj::OpMessage3(int* args) {
    ScriptValue m;
    char text[0x40];
    char text2[0x400];
    ScriptValue n = mStack.Pop();
    ScriptValue s = mStack.Pop();
    if (n.Tag() != 1) {
        while (true) {
        }
    }
    if (s.Tag() != 3) {
        while (true) {
        }
    }
    n.ToInt();
    ScriptValueFormat(&s, text, mStrings);
    ScriptValue s2 = mStack.Pop();
    m = mStack.Pop();
    if (m.Tag() != 1) {
        while (true) {
        }
    }
    if (s2.Tag() != 3) {
        while (true) {
        }
    }
    ScriptValueFormat(&s2, text2, mStrings);
    m.ToInt();
    return 0;
}

int ScriptObj::OpClearText(int* args) {
    mTextLength = 0;
    mText[0] = 0;
    return 0;
}

int ScriptObj::OpAppendValue(int* args) {
    ScriptValue v;
    v = mStack.Pop();
    ScriptValueFormat(&v, &mText[mTextLength], mStrings);
    while (mText[mTextLength] != 0) {
        mTextLength++;
    }
    return 0;
}

// The creature a script self names (a kind-4 self).
static inline void* SelfCreature(int* self) {
    if (*self != 4) {
        while (true) {
        }
    }
    return WorldLookup(self);
}

static inline void SpeakerName(ScriptObj* t, char* out) {
#ifndef MODULE_SERVER
    if (lbl_804D6DA4 == 0) {
        NamedObject* p = PlayerC9C70();
        strcpy(out, p->GetName());
    } else
#endif
    {
        int* self = (int*)t->mSelf;
        if (*self != 4) {
            while (true) {
            }
        }
        PlayerName__9SCreatureFPc(SelfCreature(self), out);
    }
}

int ScriptObj::OpAppendName(int* args) {
    char name[0x10];
    SpeakerName(this, name);
    strcpy(&mText[mTextLength], name);
    while (mText[mTextLength] != 0) {
        mTextLength++;
    }
    return 0;
}

static inline bool IsLeadByte(u16 c) {
    return (c >= 0x81 && c <= 0x9F) || (c >= 0xE0 && c <= 0xEF) || c == 0xFD || c == 0xFE || c >= 0x100;
}

int ScriptObj::OpAppendInitial(int* args) {
    char name[0x10];
    SpeakerName(this, name);
    if (name[0] != 0) {
        mText[mTextLength++] = name[0];
        if (IsLeadByte(name[0])) {
            mText[mTextLength++] = name[1];
        }
    }
    return 0;
}

int ScriptObj::OpAppendPlayerName(int* args) {
    if (lbl_804D6DA4 != 0) {
        while (true) {
        }
    }
#ifndef MODULE_SERVER
    NamedObject* p = PlayerC9CAC();
    strcpy(&mText[mTextLength], p->GetName());
    while (mText[mTextLength] != 0) {
        mTextLength++;
    }
#endif
    return 0;
}

int ScriptObj::OpPushUnnamed(int* args) {
    mStack.Push(gScriptUnnamed);
    return 0;
}

static inline void SaveFrame(ScriptObj* t) {
    // mSelf, mFrame, mArgCount and mPc are a ScriptFrame, copied whole.
    ScriptFrame f = *(ScriptFrame*)&t->mSelf;
    if ((u32)t->mDepth >= 10) {
        while (true) {
        }
    }
    ScriptFrame* fr = t->mFrames;
    fr[t->mDepth++] = f;
}

// Callers pass the running thread as an AmeThreadArray*.
void ScriptCallAll(AmeThreadArray* threads, void* selfp, int argc, ScriptValue* argv) {
    ScriptObj* t = (ScriptObj*)threads;
    ScriptInstance* self = (ScriptInstance*)selfp;
    if (self == 0) {
        while (true) {
        }
    }
    if (argc < 1) {
        while (true) {
        }
    }
    SaveFrame(t);
    ScriptMemberRef ref;
    const char* name = ScriptValueString(&argv[0], t->mStrings);
    if (!((ScriptInstanceView*)self)->mClass->FindVariableByName(name, &ref)) {
        while (true) {
        }
    }
    if (ref.mArgCount >= 0 && ref.mArgCount != argc - 1) {
        while (true) {
        }
    }
    argc--;
    for (int i = 0; i < argc; i++) {
        t->mStack.Push(argv[i + 1]);
    }
    t->mSelf = self;
    t->mFrame = t->mStack.mTop - argc;
    t->mArgCount = argc;
    t->mPc = ref.mCode;
}

// Pushes copies of the n values that start depth + n - 1 below the top.
static inline void CopyUp(ScriptStack* s, int depth, int n) {
    if ((u32)(s->mTop + n) >= ScriptStack::SIZE) {
        while (true) {
        }
    }
    int from = s->mTop - depth - n + 1;
    for (int i = 0; i < n; i++) {
        s->mStack[s->mTop++] = s->mStack[from++];
    }
}
int ScriptObj::PopArgCount() {
    int n = mArgCount;
    CopyUp(&mStack, mStack.mTop - mFrame - n + 1, n);
    return n;
}

static inline void EnterFrame(ScriptObj* t, ScriptInstance* self, int n, ScriptMemberRef& ref) {
    if (ref.mArgCount >= 0 && ref.mArgCount != n) {
        while (true) {
        }
    }
    t->mSelf = self;
    int frame = t->mStack.mTop - n;
    if (frame < t->mFrame) {
        while (true) {
        }
    }
    t->mFrame = frame;
    t->mArgCount = n;
    t->mPc = ref.mCode;
}

void ScriptObj::CallClass(int cls, int name, int argc) {
    if (argc == -1) {
        argc = PopArgCount();
    }
    SaveFrame(this);
    ScriptClass* c = ScriptClassAt(mStrings, cls);
    ScriptName(mStrings, name);
    if (c) {
        ScriptMemberRef ref;
        if (!c->FindMethod(name, &ref)) {
            while (true) {
            }
        }
        EnterFrame(this, 0, argc, ref);
    }
}

void ScriptObj::CallMember(ScriptInstance* self, int name, int argc) {
    if (argc == -1) {
        argc = PopArgCount();
    }
    SaveFrame(this);
    ScriptName(mStrings, name);
    ScriptMemberRef ref;
    if (!((ScriptInstanceView*)self)->mClass->FindVariable(name, &ref)) {
        while (true) {
        }
    }
    EnterFrame(this, self, argc, ref);
}

void ScriptObj::CallLocal(ScriptInstance* self, int index, int argc) {
    if (argc == -1) {
        argc = PopArgCount();
    }
    SaveFrame(this);
    ScriptMemberRef ref;
    if (!((ScriptInstanceView*)self)->mClass->GetVariable(index, &ref)) {
        while (true) {
        }
    }
    EnterFrame(this, self, argc, ref);
}

void ScriptObj::FillArray(ScriptValue v) {
    if (v.Tag() != 0) {
        while (true) {
        }
    }
    ScriptObject* obj = (ScriptObject*)ScriptValueText(&v);
    const u8 n = *mPc++;
    SetScriptSlot(obj, 0, ScriptValue::Make((n << 2) | 1));
    for (u32 i = 0; i < n; i++) {
        int value = Read32();
        SetScriptElement(obj, i, ScriptValue::Make(value));
    }
}

void ScriptObjStop(ScriptObj* t) {
    int state = t->mState;
    if (state == 5) {
        return;
    }
    t->mState = 5;
    ThreadClock* clock = t->mArray->mA;
    if (clock->mOwnerThread == t) {
        if (state != 3) {
            clock->m4F0 = 1;
            ClockCall106E58(clock->m4E0);
            ReleasePlayers__5SZoneFii(clock, t, 2);
            clock->m4F0 = 0;
        } else {
            ReleasePlayers__5SZoneFii(clock, t, 1);
        }
    } else {
        t->Unwind(1);
    }
    for (int i = 0; i < 4; i++) {
        ScriptWait* w = &t->mWaits[i];
        if (w->mA != 0) {
            ScriptWait saved = *w;
            w->mA = 0;
            w->mB = 0;
            ((void (*)(ScriptObj*, void*))saved.mA)(t, saved.mB); // with its context, as the original
        }
    }
    ThreadsCall11F01C(t->mArray->mB, t);
    t->mArray->Remove(t);
}

void ScriptObj::Unwind(int a) {
    if ((u32)mId == 0xFFFF) {
        return;
    }
    ObjectRange range = ObjectRange((struct Camera*)mArray->mA);
    for (; range.mCur < range.mEnd; range.Next()) {
        WorldObjectView* obj = *range.mCur;
        int kind = obj->mSub ? obj->mSub->GetKind() : 0;
        if (kind == 2) {
            u32 id = mId;
            WorldObjectView::Sub* sub = obj->mSub;
            if ((u32)SubWaitId(sub) == id) {
                SubThreadEnded(sub, this, a);
            }
        }
    }
}

void ScriptObj::Print(int n) {
    if (n >= 16) {
        while (true) {
        }
    }
    ScriptValue values[16];
    for (int i = 0; i < n; i++) {
        values[i] = mStack.Peek(n - i - 1);
    }
    mStack.Drop(n);
    char text[0x100];
    ScriptFormatAll(mStrings, n, values, text, sizeof(text));
}

ScriptValue ScriptStack::Peek(int depth) {
    if (depth < 0) {
        while (true) {
        }
    }
    if (depth >= mTop) {
        while (true) {
        }
    }
    return mStack[mTop - depth - 1];
}
