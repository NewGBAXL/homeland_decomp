// Writing a saved game (alone unk_14B41C, server unk_0DFBB8), the
// counterpart of SaveLoad14A8CC.cpp: the same sections, then the players
// (alone: the account player and its fellows and the party; with two
// players or on the server, every account player, padded with a dummy to
// the player count), then the card write. Callees without stable names go
// through game/ScriptBuiltinCallees.h. Names are placeholders.
#include "types.h"
#include "game/common.h"
#include "game/ManualMsgSender.h"
#include "game/ScriptBuiltinCallees.h"

#define HANG() while (true) {}

#ifdef MODULE_SERVER
#define PLAYER_MAX 0x23
#else
#define PLAYER_MAX 0x12
#endif

class mpsStream {
public:
    void WriteS8(s8 value);
    void WriteS16(s16 value);
    void WriteU32(u32 value);
    void WriteFloat(f32 value);
    void WriteData(void* data, u32 size);
};

// The host creature, only as far as its vtable (at +0x54, after the
// Creature base's fields): the deleting destructor at slot 0x8, the look
// (slot 0x154) and the save writer (slot 0x178). The other slots are
// placeholders (game/SCreature.h has the real ones).
#define SLOT(n) virtual void S##n();
class SCreature {
public:
    u8 mBase[0x54];
    virtual ~SCreature();
    SLOT(C) SLOT(10) SLOT(14) SLOT(18) SLOT(1C) SLOT(20) SLOT(24) SLOT(28) SLOT(2C) SLOT(30) SLOT(34) SLOT(38) SLOT(3C) SLOT(40) SLOT(44) SLOT(48) SLOT(4C) SLOT(50) SLOT(54) SLOT(58) SLOT(5C) SLOT(60) SLOT(64) SLOT(68) SLOT(6C) SLOT(70) SLOT(74) SLOT(78) SLOT(7C) SLOT(80) SLOT(84) SLOT(88) SLOT(8C) SLOT(90) SLOT(94) SLOT(98) SLOT(9C) SLOT(A0) SLOT(A4) SLOT(A8) SLOT(AC) SLOT(B0) SLOT(B4) SLOT(B8) SLOT(BC) SLOT(C0) SLOT(C4) SLOT(C8) SLOT(CC) SLOT(D0) SLOT(D4) SLOT(D8) SLOT(DC) SLOT(E0) SLOT(E4) SLOT(E8) SLOT(EC) SLOT(F0) SLOT(F4) SLOT(F8) SLOT(FC) SLOT(100) SLOT(104) SLOT(108) SLOT(10C) SLOT(110) SLOT(114) SLOT(118) SLOT(11C) SLOT(120) SLOT(124) SLOT(128) SLOT(12C) SLOT(130) SLOT(134) SLOT(138) SLOT(13C) SLOT(140) SLOT(144) SLOT(148) SLOT(14C) SLOT(150)
    virtual void GetLook(u8* out); // slot 0x154
    SLOT(158) SLOT(15C) SLOT(160) SLOT(164) SLOT(168) SLOT(16C) SLOT(170) SLOT(174)
    virtual void Save(mpsStream* s); // slot 0x178
};
#undef SLOT

SCreature* FirstAccountPlayer();
SCreature* ToAccountPlayer(SCreature* c);
SCreature* WorldAccountPlayer(void* c);
SCreature* ResolveFirst(SCreature* c);
void SaveItemFlags(mpsStream* s);
void WriteState(mpsStream* s);
void Host119AD0(void* s);
void Host115B1C(void* s);

extern "C" {
void fn_80026330(mpsStream* s, const char* tag); // a section starts
void fn_80026350(mpsStream* s);                  // a section ends
MsgWriter fn_8002517C(int slot);                 // a writer over the slot
void fn_80006350(void* done);                    // writes the card
#ifdef MODULE_SERVER
void fn_80017490(void* p, mpsStream* s);
#else
void fn_80006BE8(void);
#endif
}
extern s32 lbl_804D6DA4; // nonzero: a two-player save
extern s32 lbl_804D6D48;
extern u8 gNetObjects[];
#ifdef MODULE_SERVER
extern "C" void fn_4_96490(void* list, mpsStream* s); // GodStateHandler save (TState_GodSystem.cpp)
extern u8 gGodChargeSheet[]; // the god charge sheet (server GodChargeSheet.cpp)
extern u8 gActingList[];
extern s32 lbl_4_bss_53FAC;
extern u8 lbl_8017C690[];
#else
extern "C" void SetHomePoint__14SAccountPlayerFv(SCreature* c);
#endif

struct PoolView {
    u8 unk0[4];
    u8* mCells;
    u8 unk8[4];
    int mCellSize;
};

// Net objects of one kind.
struct PoolIter {
    PoolIter(void* array, int start, int count, int kind);
    void Next();
    void* Get() { return mArray->mCells + mIndex * mArray->mCellSize; }

    PoolView* mArray;
    int unk4;
    int unk8;
    int mEnd;
    int mIndex;
};

// All net objects.
struct CellIter {
    CellIter(void* array, int start, int count);
    void Next();
    void* Get() { return mArray->mCells + mIndex * mArray->mCellSize; }

    PoolView* mArray;
    int unk4;
    int mEnd;
    int mIndex;
};

// The hand-connected chain from the account player.
struct SlotA {
    void Set(void* p);
    void* Get();

    void* mPtr;
};
struct CreatureRef {
    void Refresh();
    void* mCreature;
};

// A loaded player (SaveLoad14A8CC.cpp); its constructor is here.
struct SaveEntry {
    SaveEntry();
};

SaveEntry::SaveEntry() {}

// Unreferenced file statics (as in SaveLoad14A8CC).
static u32 sRed = 0xA40025FF;
static u32 sYellow = 0xFFD63FFF;
static u32 sGreen = 0x67CC67FF;
static u8 sUnkC = 1;
static f64 sUnk10 = 3.0;
static f64 sUnk18 = 0.5;

typedef void (*SaveCallback)(int err);

static int sWriteState; // 2: written, 1: on the card
static SaveCallback sWriteDone;

void ClearSaveWrite();
void WriteToCard();
void WriteSave(mpsStream* s);
void WriteAccountPlayer(SCreature* c, mpsStream* s);
#ifndef MODULE_SERVER
void WriteFellow(SCreature* c, mpsStream* s);
void WriteParty(mpsStream* s);
#endif

void ResetSaveWrite() {
    ClearSaveWrite();
}

void StartSave(SaveCallback done) {
    if (sWriteDone != 0) {
        HANG();
    }
    if (lbl_804D6D48 == 0xB) {
        HANG();
    }
#ifdef MODULE_SERVER
    if (lbl_4_bss_53FAC != 0 && lbl_4_bss_53FAC != 6) {
        HANG();
    }
    MsgWriter w = fn_8002517C(3);
#else
    if (lbl_804D6DA4 == 0) {
        SetHomePoint__14SAccountPlayerFv(FirstAccountPlayer());
    } else {
        PoolIter it = PoolIter(gNetObjects, 0, PLAYER_MAX, 0x8011);
        for (; it.mIndex < it.mEnd; it.Next()) {
            SetHomePoint__14SAccountPlayerFv((SCreature*)it.Get());
        }
    }
    int mode = 1;
    if (lbl_804D6DA4 != 0) {
        mode = 2;
    }
    MsgWriter w = fn_8002517C(mode);
#endif
    WriteSave((mpsStream*)&w);
    sWriteDone = done;
    sWriteState = 2;
}

void UpdateSaveWrite() {
    switch (sWriteState) {
    case 2:
        WriteToCard();
        break;
    }
}

void ClearSaveWrite() {
    sWriteState = 0;
    sWriteDone = 0;
}

void SaveWritten(int err);

void WriteToCard() {
#ifdef MODULE_SERVER
    lbl_8017C690[0x80] = 1;
    lbl_8017C690[0x81] = 1;
#else
    fn_80006BE8();
#endif
    fn_80006350((void*)SaveWritten);
    sWriteState = 1;
}

void SaveWritten(int err) {
    sWriteDone(err);
    ClearSaveWrite();
}

static inline void FinishPlayer(mpsStream* s) {
    ((MsgWriter*)s)->Finish();
}

void WriteSave(mpsStream* s) {
    fn_80026330(s, "SSystem");
    SBC_A0604(s);
    fn_80026350(s);
    fn_80026330(s, "SZoneManager");
    SBC_101C5C(s);
    fn_80026350(s);
    fn_80026330(s, "Item");
    SaveItemFlags(s);
    fn_80026350(s);
    fn_80026330(s, "AmeGlobal");
    SBC_147604(s);
    fn_80026350(s);
    fn_80026330(s, "BoxStable");
    SBC_A76E0(s);
    fn_80026350(s);
    fn_80026330(s, "Jailbreak");
    WriteState(s);
    fn_80026350(s);
    fn_80026330(s, "Devil");
    Host119AD0(s);
    fn_80026350(s);
    fn_80026330(s, "Podium");
    Host115B1C(s);
    fn_80026350(s);
    fn_80026330(s, "SSound");
    SBC_116830(s);
    fn_80026350(s);
#ifdef MODULE_SERVER
    fn_80026330(s, "GodChargeSheet");
    fn_80017490(gGodChargeSheet, s);
    fn_80026350(s);
    fn_80026330(s, "GodSystem");
    fn_4_96490(gActingList, s);
    fn_80026350(s);
#endif
    SCreature* players[PLAYER_MAX];
    int n = 0;
    int i;
    CellIter it = CellIter(gNetObjects, 0, PLAYER_MAX);
#ifndef MODULE_SERVER
    if (lbl_804D6DA4 == 0) {
        players[0] = FirstAccountPlayer();
        n = 1;
        for (; it.mIndex < it.mEnd; it.Next()) {
            SCreature* c = (SCreature*)it.Get();
            if (*(u16*)((u8*)c + 4) == 0x8014) {
                players[n++] = c;
            }
        }
        s->WriteU32(n);
        WriteAccountPlayer(ToAccountPlayer(players[0]), s);
        for (i = 1; i < n; i++) {
            WriteFellow(WorldAccountPlayer(players[i]), s);
        }
        WriteParty(s);
        return;
    }
#else
    if (lbl_804D6DA4 == 0) {
        return;
    }
#endif
    for (; it.mIndex < it.mEnd; it.Next()) {
        SCreature* c = (SCreature*)it.Get();
        if (*(u16*)((u8*)c + 4) == 0x8011) {
            players[n++] = c;
        }
    }
    s->WriteU32(n);
    for (int m = 0; m < n; m++) {
        WriteAccountPlayer(ToAccountPlayer(players[m]), s);
        FinishPlayer(s);
    }
#ifndef MODULE_SERVER
    WriteParty(s);
#endif
    if ((u32)n < PLAYER_MAX) {
        SCreature* dummy = (SCreature*)SBC_C9030(1, 0, -1, "\x83\x5F\x83\x7E\x81\x5B");
        for (u32 j = n; j < PLAYER_MAX; j++) {
            WriteAccountPlayer(ToAccountPlayer(dummy), s);
            FinishPlayer(s);
        }
        delete dummy;
    }
}

void WriteAccountPlayer(SCreature* c, mpsStream* s) {
    u8 look[4];
    fn_80026330(s, "SAccountPlayer-Header");
    c->GetLook(look);
    s->WriteS16(*(u16*)((u8*)c + 0));
    s->WriteS16(*(u16*)((u8*)c + 2));
    s->WriteData(look, 4);
    s->WriteS16(*(s16*)((u8*)c + 0x610));
    s->WriteFloat(*(f32*)((u8*)c + 0x614));
    s->WriteFloat(*(f32*)((u8*)c + 0x618));
    s->WriteS8(*(int*)((u8*)c + 0x500) != 0);
    fn_80026350(s);
    fn_80026330(s, "SAccountPlayer");
    c->Save(s);
    fn_80026350(s);
}

#ifndef MODULE_SERVER
void WriteFellow(SCreature* c, mpsStream* s) {
    fn_80026330(s, "SFellow-Header");
    ResolveFirst(c);
    s->WriteS16(*(u16*)((u8*)c + 0));
    s->WriteS16(*(u16*)((u8*)c + 2));
    s->WriteFloat(*(f32*)((u8*)c + 0x28));
    s->WriteFloat(*(f32*)((u8*)c + 0x2C));
    s->WriteS8(*(int*)((u8*)c + 0x500) != 0);
    fn_80026350(s);
    fn_80026330(s, "SFellow");
    c->Save(s);
    fn_80026350(s);
}

// The party (SaveLoad14A8CC.cpp's SaveParty): ids along the hand chain.
struct SavePartyOut {
    s8 mCount;
    u8 unk1;
    u16 mIds[PLAYER_MAX];
};

void WriteParty(mpsStream* s) {
    SavePartyOut party;
    SlotA slot;
    party.mCount = 0;
    slot.Set(FirstAccountPlayer());
    while (slot.mPtr != 0) {
        u8* c = (u8*)slot.Get();
        u16 kind = *(u16*)(c + 4);
        if (kind != 0x8011 && kind != 0x8014) {
            break;
        }
        party.mIds[party.mCount] = *(u16*)c;
        party.mCount++;
        ((CreatureRef*)&slot)->Refresh();
    }
    s->WriteData(&party, sizeof(party));
}
#else
// Stripped from the server module, but its strings stayed in .data.
static char sFellowHeaderTag[] = "SFellow-Header";
static char sFellowTag[] = "SFellow";
#endif
