// The god's miracles (server unk_09E528): whether one can be cast (the
// god's points, what is picked on the detail screen, the zone's event),
// asking for it (a yes/no ring or a target menu), and casting it: a
// blessing, summoning a monster or a golem, a box, lightning, healing,
// strength, a revival, whispering to a player and chasing one. The
// miracles are unk_09E444's table. Names are placeholders.
// NONMATCHING: the weak Zone/CameraField/CameraFollow copy constructors
// (the server's CameraFollow copies its tweens as sub-structs, Camera.h has
// them flat); register allocation elsewhere; .data: this unit also emits
// TState<GodSystem>'s weak RTTI and vtable.
#include "types.h"
#define HOSTRODATA_TABLE_ONLY
static const u32 sRodataMask[2] = {0xEBEBEBE6, 0x10101010};
static const u32 sGodUnk[8] = {0x6000, 0x6000, 0xC000, 0x4000, 0x10000, 0x4000, 0x14000, 0xC000};
static const u32 sRodataHead[2] = {0, 0};
static const u32 sRodataHead6[2] = {6, 0};
#include "game/HostRodata.h"
#include "game/common.h"
#include "game/SCreature.h"
#include "game/STechnique.h"
#include "game/GodState.h"
#include "game/main/Frame.h"
#include "game/main/Menu.h"
#include "game/main/mpsStream.h"

#define HANG() while (true) {}

struct GodMiracle {
    s16 m0;
    s16 mCost;
    s8 mTarget; // 0: a creature, 1: a monster, 2: a dead one, 3: nothing, 4: anything
    u8 m5;
};
extern const char* const lbl_4_rodata_29FE8[24]; // the names (unk_09E444)
extern const char* const lbl_4_rodata_2A048[24]; // the descriptions
extern const GodMiracle lbl_4_rodata_2A0A8[24];

// The messages (unk_094DC4's texts).
extern const char* const lbl_4_rodata_26318;
extern const char* const lbl_4_rodata_2631C;
extern const char* const lbl_4_rodata_26320;
extern const char* const lbl_4_rodata_26334;
extern const char* const lbl_4_rodata_26338;
extern const char* const lbl_4_rodata_2633C;
extern const char* const lbl_4_rodata_26340;
extern const char* const lbl_4_rodata_26344;
extern const char* const lbl_4_rodata_26348;
extern const char* const lbl_4_rodata_2634C;
extern const char* const lbl_4_rodata_26350;
extern const char* const lbl_4_rodata_26354;
extern const char* const lbl_4_rodata_26358;
extern const char* const lbl_4_rodata_2635C;
extern const char* const lbl_4_rodata_26360;
extern const char* const lbl_4_rodata_26364;
extern const char* const lbl_4_rodata_26368;
extern const char* const lbl_4_rodata_26374;
extern const char* const lbl_4_rodata_26378;
extern const char* const lbl_4_rodata_2637C;
extern const char* const lbl_4_rodata_26380;
extern const char* const lbl_4_rodata_26384;
extern const char* const lbl_4_rodata_26388;
extern const char* const lbl_4_rodata_2638C;
extern const char* const lbl_4_rodata_26390;
extern const char* const lbl_4_rodata_26394;
extern const char* const lbl_4_rodata_26398;
extern const char* const lbl_4_rodata_2639C;
extern const char* const lbl_4_rodata_263A0;
extern const char* const lbl_4_rodata_263A8;

extern PlayerPad lbl_4_rodata_29E70; // the god's pad

// The announcer (lbl_4_bss_55854).
class GodAnnouncer {
public:
    virtual void V08();
    virtual void Byte(int v);  // slot 0x0C
    virtual void Begin(int a); // slot 0x10
    virtual void V14();
    virtual void V18();
    virtual void V1C();
    virtual void Flag20(int v); // slot 0x20
    virtual void Flag24(int v); // slot 0x24
    virtual void Size(int n);   // slot 0x28
};
extern GodAnnouncer* lbl_4_bss_55854;

// A chase menu entry (MenuGodTechChaseStrategy.cpp).
struct ChaseEntry {
    char mName[0xE];
    u16 mId;
    s8 mKind;
    u8 mFlags;
};
class MenuGodTechChase;
class MenuGodTechChaseStrategy {
public:
    u16 SelectedId() const;

    u8 unk0[0x288]; // see MenuGodTechChaseStrategy.cpp
};
class MenuGodTechChase {
public:
    typedef int (*Handler)(void* user, MenuGodTechChase* menu);
    static void* operator new(unsigned long size) { return fn_80013694(size); }
    MenuGodTechChase(const MenuPoint& pos, void* user, MenuStack* stack, const ChaseEntry* entries, int count,
                     Handler handler);
    u8 unk0[0x14];
    MenuGodTechChaseStrategy mStrategy;
};

struct PoolIter {
    PoolIter(void* array, int start, int count, int kind);
    void Next();

    void* mArray;
    int mKind;
    int mStart;
    int mEnd;
    int mIndex;
};

void SendTechniqueAs(SCreature* c, int id, TechniqueMsg* msg);
extern "C" {
u8 fn_80006E08(void);
void fn_80029A78(int screen, int a, int b, int c, int d, int e);
void fn_80029D18(int a);
void fn_8001B56C(int value, char* out);
int sprintf(char* out, const char* fmt, ...);
u32 strlen(const char* s);
char* strcpy(char* dst, const char* src);
int strcmp(const char* a, const char* b);
void* memcpy(void* dst, const void* src, u32 n);
void fn_4_99890(GodState* s, const char* text);
void fn_4_2BFD8(SCreature* c);
int fn_8001AB0C(Random* r, int range);
int fn_8001BCF4(int a, int port, void (*change)(void), void (*done)(void), int b, int c, int d, int e);
const char* fn_8001C28C(void);
void fn_4_9CE34(const char* text, char* out); // GodCmiRingChase
void fn_4_138F8(void* to, const char* b, int c, int d);
void fn_4_139B0(const char* text, int a, int b, int c);
u8 fn_4_6D3A8(int a);
void fn_4_6D424(void);
void fn_8001BF98(int port);
void fn_8001BFB8(void);
void* fn_8001983C(void* objects, u16 id);
#ifndef fn_4_EFD3C
#define fn_4_EFD3C Write__20mtStreamOutputBufferFPCviii // mtStreamOutputBuffer::Write(data, size, offset, whence), by its symbol name
#endif
void fn_4_EFD3C(GodAnnouncer* a, const char* text, int size, int b, int c);
}
void* FindScriptClass(void* image, const char* name);
f32 GetModelSize(int kind);
class SPlayer;
void HostSendEscaped(SPlayer* player);
void HostAddressAll();
void StartEffect(int kind, const Vec2* at);
extern "C" double pow(double x, double y);
extern u8 gNetObjects[];

// The host's chunked sender (SManualMsgSender.cpp).
class SManualMsgSender : public ManualMsgSender {
public:
    virtual u8 BeginMsg(u16 id);
    virtual void EndMsg();
    virtual void WriteU16(u16 value);
    virtual void WriteU32(u32 value);
    virtual void WriteData(void* data, u32 size);
};
extern SManualMsgSender gSManualMsgSender;

int sMiracle;                    // the one being cast
static FrameText* sWhisperFrame; // the text being typed
static u8 sWhisperData[0x46];
static u16 sWhisperTo;
s8 sCooldown; // (the god screens tick it down)
static char sQuestion[0x68];

int MiracleCount() {
    return 0x17;
}

static inline const GodMiracle* Miracle(int i) {
    return &lbl_4_rodata_2A0A8[i];
}

static inline bool CanPay(int i) { return gActingList.mPoints >= Miracle(i)->mCost; }
u8 IsGodEnabled();

// Whether what is picked suits a miracle.
u8 CanTarget(int i) {
    int points = gActingList.mPoints;
    if (!IsGodEnabled()) {
        return 0;
    }
    const GodMiracle* m = Miracle(i);
    if (points < m->mCost) {
        return 0;
    }
    int screen = ((GodState*)gActingList.mState)->GetId();
    SCreature* c = gActingList.CurrentPicked();
    switch (m->mTarget) {
    case 4:
        return 1;
    case 1:
        if (screen == 3 && c != 0 && (c->mType & 0x10)) {
            return 1;
        }
        break;
    case 0:
        if (screen == 3 && c != 0 && ((c->mType & 0x20) || (c->mType & 0x10))) {
            return 1;
        }
        break;
    case 2:
        if (screen == 3 && c != 0) {
            return c->mActive49 != 0;
        }
        break;
    case 3:
        if (screen == 3 && c == 0) {
            return 1;
        }
        break;
    }
    return 0;
}

// Whether a miracle can be cast now.
u8 CanCast(int i) {
    int points = gActingList.mPoints;
    if (!IsGodEnabled()) {
        return 0;
    }
    const GodMiracle* m = Miracle(i);
    if (points < m->mCost) {
        return 0;
    }
    int screen = ((GodState*)gActingList.mState)->GetId();
    switch (i) {
    case 22:
    case 23:
        if (gActingList.HasFlag(i - 0x16)) {
            return 0;
        }
        break;
    case 5:
    case 6:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
        if (screen == 3) {
            SZone* zone = (SZone*)((GodStateDetailView*)gActingList.mState)->Zone();
            if (zone != 0 && !zone->HasEvent()) {
                return 0;
            }
        }
        break;
    }
    switch (m->mTarget) {
    case 4:
        return 1;
    case 0:
    case 1:
    case 2:
    case 3:
        if (screen == 3) {
            return 1;
        }
        break;
    }
    return 0;
}

u8 IsGodEnabled() {
    return fn_80006E08() != 0;
}

s16 MiracleCost(int i) {
    return Miracle(i)->mCost;
}

const char* MiracleName(int i) {
    if (IsGodEnabled()) {
        return lbl_4_rodata_29FE8[i];
    }
    return lbl_4_rodata_29FE8[0];
}

const char* MiracleDesc(int i) {
    if (IsGodEnabled()) {
        return lbl_4_rodata_2A048[i];
    }
    return lbl_4_rodata_2A048[0];
}

// The cast miracle's cost is paid (not for the free ones).
void PayMiracle() {
    switch (sMiracle) {
    case 6:
    case 9:
        break;
    default:
        gActingList.AddPoints(-Miracle(sMiracle)->mCost);
        break;
    }
}

int AskMiracle(u32 i, MenuStack* stack);

int StartMiracle(u32 i, MenuStack* stack) {
    switch (AskMiracle(i, stack)) {
    case 0:
        PayMiracle();
        break;
    case 1:
    case 3:
        break;
    case 2:
        fn_4_99890((GodState*)gActingList.mState, lbl_4_rodata_26334);
        break;
    case 6:
        return 0;
    }
    return 3;
}

void AskTarget(MenuStack* stack, const char* text);
void AskYesNo(MenuStack* stack);

// What a miracle needs asked first.
int AskMiracle(u32 i, MenuStack* stack) {
    sMiracle = i;
    if (!CanCast(sMiracle)) {
        return 2;
    }
    const char* text;
    switch (sMiracle) {
    case 22:
    case 23:
        AskYesNo(stack);
        return 6;
    case 5:
        text = lbl_4_rodata_2637C;
        break;
    case 7:
        text = lbl_4_rodata_2638C;
        break;
    case 8:
        text = lbl_4_rodata_26390;
        break;
    case 6:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
        text = lbl_4_rodata_26380;
        break;
    case 2:
    case 3:
    case 4:
        text = lbl_4_rodata_26384;
        break;
    case 9:
        text = lbl_4_rodata_26388;
        break;
    case 10:
    case 11:
    case 12:
    case 13:
        text = lbl_4_rodata_26394;
        break;
    case 1:
        text = lbl_4_rodata_26398;
        break;
    default:
        HANG();
    }
    AskTarget(stack, text);
    return 6;
}

void CancelMiracle(Menu* menu) {
    ((GodState*)gActingList.mState)->m14 = 0;
}

int CastMiracle();

// The target is chosen: the miracle is cast.
int ConfirmMiracle(Menu* menu) {
    int r = CastMiracle();
    if (r == 1) {
        PayMiracle();
        ((GodState*)gActingList.mState)->m14 = 0;
        return 0;
    }
    const char* text;
    switch (r) {
    case 0:
        PayMiracle();
        return 3;
    default:
        return 3;
    case 6:
        return 0;
    case 2:
        text = lbl_4_rodata_26334;
        break;
    case 7:
        text = lbl_4_rodata_2635C;
        break;
    case 8:
        text = lbl_4_rodata_26360;
        break;
    case 9:
        text = lbl_4_rodata_26338;
        break;
    case 10:
        text = lbl_4_rodata_2633C;
        break;
    case 11:
        text = lbl_4_rodata_26340;
        break;
    case 12:
        text = lbl_4_rodata_26344;
        break;
    case 14:
        text = lbl_4_rodata_2634C;
        break;
    case 15:
        text = lbl_4_rodata_26350;
        break;
    case 16:
        text = lbl_4_rodata_26358;
        break;
    case 17:
        text = lbl_4_rodata_26354;
        break;
    case 13:
        text = lbl_4_rodata_26364;
        break;
    case 18:
        text = lbl_4_rodata_26368;
        break;
    }
    fn_4_99890((GodState*)gActingList.mState, text);
    fn_80029D18(0x11);
    return 0;
}

int CastBless();
int CastSummon(int kind);
int CastMonster();
int CastBox(s16 kind);
int CastLightning(int i);
int CastHeal();
int CastStrength();
int CastRevive();
int CastWhisper();

int CastMiracle() {
    switch (sMiracle) {
    case 7:
        if (sCooldown) {
            return 6;
        }
        return CastStrength();
    case 8:
        if (sCooldown) {
            return 6;
        }
        return CastHeal();
    case 6:
        return CastMonster();
    case 5:
        return CastBless();
    case 14:
        return CastSummon(0x93);
    case 15:
        return CastSummon(0x96);
    case 16:
        return CastSummon(0x98);
    case 19:
        return CastSummon(0x9F);
    case 17:
        return CastSummon(0x9A);
    case 18:
        return CastSummon(0x9C);
    case 20:
        return CastSummon(0xA0);
    case 21:
        return CastSummon(0xA4);
    case 2:
    case 3:
    case 4:
        if (sCooldown) {
            return 6;
        }
        return CastLightning(sMiracle);
    case 9:
        return CastRevive();
    case 10:
        return CastBox(0x69);
    case 11:
        return CastBox(0x6A);
    case 12:
        return CastBox(0x6B);
    case 13:
        return CastBox(0x6C);
    case 1:
        return CastWhisper();
    default:
        HANG();
    }
}

// The target menu (MenuGodTargetSelectStrategy.cpp, built on RelMenu.h,
// which this unit can't include; only its constructor is needed here).
class MenuGodTargetSelect {
public:
    static void* operator new(unsigned long size) { return fn_80013694(size); }
    MenuGodTargetSelect(MenuStack* stack, const char* text);
    u8 unk0[0x1C];
};

void AskTarget(MenuStack* stack, const char* text) {
    new MenuGodTargetSelect(*(MenuStack**)((u8*)stack + 4), text);
}

int OnYesNo(void* user, int choice, MenuRingYesNo* menu);

void AskYesNo(MenuStack* stack) {
    MenuPoint center;
    center.x = 0x140;
    center.y = 0xF0;
    MenuPoint offset;
    offset.x = 0x78;
    offset.y = 0x8C;
    char cost[0x64];
    fn_8001B56C(MiracleCost(sMiracle), cost);
    sprintf(sQuestion, lbl_4_rodata_263A8, MiracleName(sMiracle), cost);
    if (strlen(sQuestion) >= 0x64) {
        HANG();
    }
    new MenuRingYesNo(center, stack, *(MenuStack**)((u8*)stack + 4), OnYesNo, 1, 1, offset, sQuestion);
}

int UnlockOption(int i);

int OnYesNo(void* user, int choice, MenuRingYesNo* menu) {
    if (choice == 1) {
        UnlockOption(sMiracle - 0x16);
        PayMiracle();
    }
    return 1;
}

// A blessing on the picked player.
int CastBless() {
    SCreature* c = gActingList.CurrentPicked();
    if (c == 0 || c->mZone == 0) {
        return 7;
    }
    SCreature* player = (c->mType & 0x10) ? c : 0;
    if (player == 0) {
        return 7;
    }
    if (!CanPay(sMiracle)) {
        return 0xE;
    }
    if (!CanTarget(sMiracle)) {
        return 2;
    }
    fn_4_2BFD8(player);
    Vec2 at = c->mPos;
    StartEffect(9, &at);
    fn_80029A78(0x214, 0x64, 0x40, 0, 0, 0);
    return 1;
}

// A monster of a kind at the cursor.
int CastSummon(int kind) {
    GodState* s = (GodState*)gActingList.mState;
    ScreenPos cur;
    s->GetCursor(&cur);
    Vec2 pos;
    pos.x = cur.x;
    pos.y = cur.y;
    SZone* zone = (SZone*)((GodStateDetailView*)s)->Zone();
    if (zone == 0) {
        return 9;
    }
    if (!zone->HasEvent()) {
        return 9;
    }
    if (((GodZone*)zone)->m524 != 0) {
        return 0x12;
    }
    if (gActingList.CurrentPicked() != 0) {
        return 9;
    }
    bool free;
    {
        Zone copy = *zone;
        free = ((SZone*)&copy)->IsFreeSpot(&pos, 0, GetModelSize(kind));
    }
    if (!free) {
        return 9;
    }
    if (!CanPay(sMiracle)) {
        return 0xE;
    }
    if (!CanTarget(sMiracle)) {
        return 2;
    }
    ScriptClass* cls = (ScriptClass*)FindScriptClass(zone->ScriptImage(), "MonsterSummonedGolem");
    if (cls == 0) {
        return 0xD;
    }
    SCreature* c = zone->Spawn(cls, kind, 0, 9, cur.x, cur.y);
    if (c == 0) {
        return 0xD;
    }
    Vec2 at = c->mPos;
    StartEffect(8, &at);
    fn_80029A78(0x21B, 0x64, 0x40, 0, 0, 0);
    return 1;
}

// A monster of the zone's event near the cursor.
int CastMonster() {
    GodState* s = (GodState*)gActingList.mState;
    SZone* zone = (SZone*)((GodStateDetailView*)s)->Zone();
    if (zone == 0) {
        return 9;
    }
    if (!zone->HasEvent()) {
        return 9;
    }
    if (((GodZone*)zone)->m524 != 0) {
        return 0x12;
    }
    if (gActingList.CurrentPicked() != 0) {
        return 9;
    }
    if (zone->IsFull()) {
        return 0xD;
    }
    int points = gActingList.mPoints;
    if (zone->EventAverage() > points) {
        return 0xE;
    }
    if (!CanTarget(sMiracle)) {
        return 2;
    }
    ScreenPos cur;
    s->GetCursor(&cur);
    Vec2 pos;
    pos.x = cur.x;
    pos.y = cur.y;
    SCreature* c = zone->SpawnRandom(&pos, 9);
    if (c == 0) {
        return 0xD;
    }
    Vec2 at = c->mPos;
    StartEffect(8, &at);
    fn_80029A78(0x21B, 0x64, 0x40, 0, 0, 0);
    gActingList.AddPoints(zone->EventAverage() * -1);
    return 1;
}

// A box at the cursor.
#pragma push
#pragma opt_propagation off
int CastBox(s16 kind) {
    GodState* s = (GodState*)gActingList.mState;
    ScreenPos cur;
    s->GetCursor(&cur);
    SZone* zone = (SZone*)((GodStateDetailView*)s)->Zone();
    if (zone == 0) {
        return 2;
    }
    if (((GodZone*)zone)->m524 != 0) {
        return 2;
    }
    if (zone->IsFull()) {
        return 0xA;
    }
    Vec2 pos;
    pos.x = cur.x;
    pos.y = cur.y;
    bool free;
    {
        Zone copy = *zone;
        free = ((SZone*)&copy)->IsFreeSpot(&pos, 0, GetModelSize(0x256));
    }
    if (!free) {
        int r = 0xB;
        if (kind == 0x6B) {
            return 0xC;
        }
        return r;
    }
    if (!CanPay(sMiracle)) {
        return 0xE;
    }
    if (!CanTarget(sMiracle)) {
        return 2;
    }
    if (zone->CreateBox(0, &pos, kind) == 0) {
        return 2;
    }
    Vec2 at = pos;
    StartEffect(6, &at);
    fn_80029A78(0x210, 0x64, 0x40, 0, 0, 0);
    return 1;
}
#pragma pop

// What the creature is doing (StateS.h's ActionStateSCreature; GetId is
// its slot 0x14).
class ActionStateId : public TState<SCreature> {
public:
    virtual int GetId();
};

static inline int ActionId(SCreature* c) {
    ActionStateId* s = (ActionStateId*)c->mActionStates.Cur();
    return s ? s->GetId() : 0;
}

struct LightningKind {
    int mEffect;
    int mBase;
    int mRange;
    int mResult;
};

// Lightning on the picked creature (three strengths).
int CastLightning(int i) {
    SCreature* c;
    int effect;
    int kind;
    LightningKind* k;
    int amount;
    c = gActingList.CurrentPicked();
    if (c == 0 || c->mZone == 0) {
        return 2;
    }
    if (c->mHp <= 0) {
        return 2;
    }
    if (ActionId(c) == 2) {
        return 0x12;
    }
    if (!CanPay(sMiracle)) {
        return 0xE;
    }
    if (!CanTarget(sMiracle)) {
        return 2;
    }
    LightningKind kinds[3] = {
        {0, 0x1E, 0xC, 0x97},
        {1, 0x96, 0x28, 0x98},
        {2, 0x258, 0x50, 0x99},
    };
    if (i - 2 < 0) {
        HANG();
    }
    if (i - 2 >= 3) {
        HANG();
    }
    k = &kinds[i - 2];
    effect = k->mEffect;
    amount = k->mBase + fn_8001AB0C(&lbl_801ACAA4, k->mRange);
    kind = c->unk2;
    PhenomenonLightning p(3, amount, VariantA(0x75, kind) + VariantB(0xA4, kind), 0, AttackInfo(0x384, 1, 0, 0, 0, 0));
    TechniqueMsg msg;
    PhenomenonResult result;
    result.mFlags = 0;
    result.mDamageResult = 0;
    c->Receive(&p, &result, c);
    msg.Add(&result);
    SendTechniqueAs(c, k->mResult, &msg);
    Vec2 at = c->mPos;
    StartEffect(effect, &at);
    if (i == 2) {
        fn_80029A78(0x212, 0x64, 0x40, 0, 0, 0);
    } else {
        fn_80029A78(0x213, 0x64, 0x40, 0, 0, 0);
    }
    sCooldown = 7;
    return 1;
}

static inline int AliveId(SCreature* c) {
    return c->AliveStateId();
}

// Healing the picked creature.
static inline bool SameHp(s16 a, s16 b) { return a == b; }
int CastHeal() {
    SCreature* c = gActingList.CurrentPicked();
    if (c == 0 || c->mZone == 0) {
        return 2;
    }
    if (c->mActive49 != 0 || AliveId(c) == 2) {
        return 2;
    }
    if ((c->mType & 0x40) || (c->mType & 0x100) || (c->mType & 0x80)) {
        return 2;
    }
    u16 hp = c->mHp;
    if (SameHp(c->Base()->GetMaxHp(), hp) && !c->Base()->IsUndead()) {
        return 0xF;
    }
    if (ActionId(c) == 2) {
        return 0x12;
    }
    if (!CanPay(sMiracle)) {
        return 0xE;
    }
    if (!CanTarget(sMiracle)) {
        return 2;
    }
    Phenomenon* p = new PhenomenonHealHp(0x64, VariantB(0xCE, c->unk2));
    TechniqueMsg msg;
    PhenomenonResult result;
    result.mFlags = 0;
    result.mDamageResult = 0;
    c->Receive(p, &result, c);
    msg.Add(&result);
    SendTechniqueAs(c, 0x9B, &msg);
    Vec2 at = c->mPos;
    StartEffect(3, &at);
    fn_80029A78(0x19, 0x64, 0x40, 0, 0, 0);
    delete p;
    sCooldown = 7;
    return 1;
}

// More strength for the picked creature for a while.
int CastStrength() {
    SCreature* c = gActingList.CurrentPicked();
    if (c == 0 || c->mZone == 0) {
        return 2;
    }
    if (c->mActive49 != 0 || AliveId(c) == 2) {
        return 2;
    }
    if (ActionId(c) == 2) {
        return 0x12;
    }
    if (!CanPay(sMiracle)) {
        return 0xE;
    }
    if (!CanTarget(sMiracle)) {
        return 2;
    }
    if (*(s8*)((u8*)c + 0x18E) >= 0x7F) {
        return 0x11;
    }
    PhenomenonTemporaryAddParam* p =
        new PhenomenonTemporaryAddStr(0.25f * (f32)c->Base()->GetBaseForce(),
                                      30.0f * (14.0f + 5.0f * ((f32)(u8)c->Base()->GetMind() / 255.0f)));
    p->mTarget = c;
    int now = *(s8*)((u8*)c + 0x18E);
    if (now < p->GetAmount(1)) {
        TechniqueMsg msg;
        PhenomenonResult result;
        result.mFlags = 0;
        result.mDamageResult = 0;
        c->Receive(p, &result, c);
        msg.Add(&result);
        SendTechniqueAs(c, 0x9A, &msg);
        Vec2 at = c->mPos;
        StartEffect(4, &at);
        fn_80029A78(0x1A, 0x64, 0x40, 0, 0, 0);
        delete p;
    } else {
        delete p;
        return 0x10;
    }
    sCooldown = 7;
    return 1;
}

// Reviving the picked dead creature (the cost grows with its level).
int CastRevive() {
    SCreature* c = gActingList.CurrentPicked();
    if (c == 0 || c->mZone == 0) {
        return 2;
    }
    if (c->mActive49 == 0 || AliveId(c) != 2) {
        return 2;
    }
    if (ActionId(c) == 2) {
        return 0x12;
    }
    if (!CanTarget(sMiracle)) {
        return 2;
    }
    int level = c->unk14;
    s16 cost = 16988.0f * (f32)pow((f32)(level - 1) / 49.0f, 2.3f) + 12.0f;
    if (gActingList.mPoints < cost) {
        return 0xE;
    }
    Phenomenon* p = new PhenomenonRevivalAbsolute(VariantB(0xCE, c->unk2));
    TechniqueMsg msg;
    PhenomenonResult result;
    result.mFlags = 0;
    result.mDamageResult = 0;
    c->Receive(p, &result, c);
    msg.Add(&result);
    SendTechniqueAs(c, 0x9C, &msg);
    Vec2 at = c->mPos;
    StartEffect(5, &at);
    fn_80029A78(0x1B, 0x64, 0x40, 0, 0, 0);
    delete p;
    gActingList.AddPoints(-cost);
    return 1;
}

static void OnWhisperChange();
static void OnWhisperDone();

// Whispering to the picked player: the text is typed on a keyboard.
// The pad's port, read through a call (the address goes straight to the
// argument register).
static inline u8 PadPort(const PlayerPad* pad) {
    return pad->mPort;
}

int CastWhisper() {
    SCreature* c = gActingList.CurrentPicked();
    if (c == 0 || c->mZone == 0) {
        return 2;
    }
    if (c->mType != 0x8011) {
        return 2;
    }
    fn_8001BCF4(0x2A, PadPort(&lbl_4_rodata_29E70), OnWhisperChange, OnWhisperDone, 0, 0, -1, 3);
    sWhisperFrame = new FrameText(0x44, 0x64, 0x15, 2);
    sWhisperTo = c->mId;
    return 5;
}

static void OnWhisperChange() {
    sWhisperFrame->SetWrappedText(fn_8001C28C(), 0x2B);
}

static const u8 sFrameHidden[1] = {0x40};

static void OnWhisperDone() {
    if (strlen(fn_8001C28C()) != 0) {
        char text[0x74];
        char line[0x74];
        fn_4_9CE34(fn_8001C28C(), text);
        if (sWhisperTo != 0xFFFF) {
            SPlayer* p = (SPlayer*)FindPlayer(sWhisperTo);
            if (p != 0) {
                fn_4_138F8(p, lbl_4_rodata_2639C, 0, 1);
                fn_4_138F8(p, text, 0, 0);
                sprintf(line, lbl_4_rodata_263A0, ((SCreature*)p)->GetName());
                fn_4_139B0(line, 0, 0, 1);
                fn_4_139B0(text, 0, 0, 1);
                if (((GodState*)gActingList.mState)->GetId() == 3) {
                    Vec2 at = ((SCreature*)p)->mPos;
                    StartEffect(0xA, &at);
                }
                fn_80029A78(0x216, 0x64, 0x40, 0, 0, 0);
                HostSendEscaped(p);
                if (fn_4_6D3A8(0x2DD)) {
                    lbl_4_bss_55854->Begin(0x13);
                    lbl_4_bss_55854->Byte(0x64);
                    lbl_4_bss_55854->Byte(0);
                    lbl_4_bss_55854->Flag24(0);
                    lbl_4_bss_55854->Flag20(0);
                    fn_4_6D424();
                }
                PayMiracle();
            }
        }
    }
    if (sWhisperFrame != 0) {
        sWhisperFrame->mFlags |= sFrameHidden[0];
    }
    sWhisperFrame = 0;
    fn_8001BF98(lbl_4_rodata_29E70.mPort);
}

int OnChase(void* user, MenuGodTechChase* menu);

static const u8 sChaseBonded[1] = {1};
static const u8 sChaseUndead[1] = {2};

// The players to chase, by name: a menu, or sent to a player.
void ShowChase(u8 send, SPlayer* to) {
    ChaseEntry entries[0x23];
    s16 n = 0;
    for (PoolIter it = PoolIter(gNetObjects, 0, 0x23, 0x8011); it.mIndex < it.mEnd; it.Next()) {
        SCreature* c = (SCreature*)((u8*)*(void**)((u8*)it.mArray + 4) + it.mIndex * *(int*)((u8*)it.mArray + 0xC));
        const char* name = c->GetName();
        ChaseEntry* e = &entries[n];
        strcpy(e->mName, name);
        int flags = 0;
        e->mId = c->mId;
        if (c->V150()) {
            flags = sChaseBonded[0];
        }
        if (c->Base()->IsUndead()) {
            flags |= sChaseUndead[0];
        }
        e->mFlags = flags;
        n++;
        e->mKind = *(s8*)((u8*)c + 0x4C);
    }
    if ((u32)n > 0x23) {
        HANG();
    }
    if (n == 0) {
        fn_4_99890((GodState*)gActingList.mState, lbl_4_rodata_26348);
        return;
    }
    for (int i = 0; i < n; i++) {
        for (int j = i + 1; j < n; j++) {
            if (strcmp(entries[i].mName, entries[j].mName) > 0) {
                ChaseEntry t;
                memcpy(&t, &entries[i], sizeof(ChaseEntry));
                memcpy(&entries[i], &entries[j], sizeof(ChaseEntry));
                memcpy(&entries[j], &t, sizeof(ChaseEntry));
            }
        }
    }
    if (send == 0) {
        MenuPoint at;
        at.x = 0x50;
        at.y = 0x50;
        new MenuGodTechChase(at, 0, (MenuStack*)gActingList.m1BC, entries, n, OnChase);
    } else {
        HostSendEscaped(to);
        mpsStream* s = (mpsStream*)gSManualMsgSender.Begin(0x23E);
        s->WriteS16(((SCreature*)to)->mId);
        s->WriteS16(n);
        for (int i = 0; i < n; i++) {
            s->WriteS16(entries[i].mId);
            s->WriteData(entries[i].mName, 0xD);
            s->WriteS8(entries[i].mKind);
            s->WriteU8(entries[i].mFlags);
        }
        gSManualMsgSender.Send();
    }
}

// A player is chosen: the detail screen of its zone, centered on it.
int OnChase(void* user, MenuGodTechChase* menu) {
    if (menu->mStrategy.SelectedId() == 0xFFFF) {
        return 1;
    }
    SCreature* c = (SCreature*)fn_8001983C(gNetObjects, menu->mStrategy.SelectedId());
    if (c == 0) {
        fn_4_99890((GodState*)gActingList.mState, lbl_4_rodata_26318);
        return 1;
    }
    if (c->mFlags48 != 0) {
        fn_4_99890((GodState*)gActingList.mState, lbl_4_rodata_2631C);
        return 0;
    }
    GodZone* zone = (GodZone*)c->mZone;
    if (zone == 0) {
        fn_4_99890((GodState*)gActingList.mState, lbl_4_rodata_2631C);
        return 0;
    }
    if (zone->mState != 3) {
        fn_4_99890((GodState*)gActingList.mState, lbl_4_rodata_2631C);
        return 0;
    }
    if (GodMapValue(zone->mMap) == 0xFFFFFFFF) {
        fn_4_99890((GodState*)gActingList.mState, lbl_4_rodata_26320);
        return 0;
    }
    GodStateDetailView* s = new (&gActingList) GodStateDetailView;
    s->SetZone(zone->mMap);
    if (((GodState*)gActingList.mState)->GetId() == 3) {
        ((GodStateDetailView*)gActingList.mState)->mC4 = 1;
    }
    GodStateHandler* sys = &gActingList;
    sys->Change(s);
    ScreenPos at;
    at.x = c->mPos.x;
    at.y = c->mPos.y - 0.3;
    s->SetTarget(&at, (int)c);
    fn_80029A78(0x21A, 0x64, 0x40, 0, 0, 0);
    return 1;
}

// Unlocks a god option (announced to everyone).
int UnlockOption(int i) {
    if (i >= 5) {
        HANG();
    }
    if (gActingList.HasFlag(i)) {
        return 2;
    }
    gActingList.SetFlag(i);
    fn_4_139B0(lbl_4_rodata_26374, 0, 0, 1);
    HostAddressAll();
    int size = strlen(lbl_4_rodata_26378) + 1;
    if (fn_4_6D3A8(0x171)) {
        lbl_4_bss_55854->Size(size);
        fn_4_EFD3C(lbl_4_bss_55854, lbl_4_rodata_26378, size, 0, 2);
        lbl_4_bss_55854->Begin(0);
        fn_4_6D424();
    }
    return 0;
}

void CloseWhisper() {
    if (sWhisperFrame != 0) {
        sWhisperFrame->mFlags |= sFrameHidden[0];
    }
    sWhisperFrame = 0;
    fn_8001BFB8();
}
