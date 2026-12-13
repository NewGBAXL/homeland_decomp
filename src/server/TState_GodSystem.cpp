// The god system's screen machine (server TState_GodSystem; gActingList,
// a GodStateHandler): the world, dungeon and detail screens it switches
// between, the countdown to the world's shutdown (announced every few
// hundred frames, then a save), the autosave, the god's flags and points
// (saved with the world), and the calls it forwards to the current screen
// and to the detail screen's creatures. TState<GodSystem>'s base virtuals
// are here. Names are placeholders.
// NONMATCHING: TickShutdown/StartShutdown/StartRestart (86-91%): register
// allocation. The handler's implicit destructor (96%) has one null check
// fewer than the original's (whose gActingList may be a class holding a
// GodStateHandler as its first member).
#include "types.h"
#include "game/common.h"
#include "game/GodState.h"
#include "game/main/CellArray.h"

#define HANG() while (true) {}

class SZone;
class mpsStream {
public:
    void WriteData(void* data, u32 size);
    void WriteU32(u32 v);
    void ReadU32(u32* v);
};


// The announcer (slot 0x28: the seconds left).
class GodAnnouncer {
public:
    virtual void V08();
    virtual void V0C();
    virtual void V10();
    virtual void V14();
    virtual void V18();
    virtual void V1C();
    virtual void V20();
    virtual void V24();
    virtual void Countdown(int seconds);
};

GodStateHandler gActingList;

extern "C" {
int fn_80015538(int a);
void fn_8000C980(void* a);
u8 fn_4_6D3A8(int a);
void fn_4_6D424(void);
void fn_8001B56C(int value, char* out);
int sprintf(char* out, const char* fmt, ...);
void fn_4_139B0(const char* text, int a, int b, int c);
void fn_4_EB2E8(void* clients);
u8 fn_4_132E8(void);
void fn_80029D50(int screen);
int fn_4_14688(void);
void fn_4_6564C(void); // SSocketMS.cpp
void fn_8001878C(mpsStream* s, void* data, u32 size);
void* fn_8001983C(void* objects, u16 id);
void fn_8000586C(int a, int b);
void fn_4_99890(GodState* s, const char* text); // shows a message
void fn_4_956A4(GodStateHandler* h);
void fn_4_95890(void);
void fn_4_96490(GodStateHandler* h, mpsStream* s);
void fn_4_964F0(GodStateHandler* h, mpsStream* s);
}
void HostAddressAll();
void CloseWhisper(); // unk_09E528
// Sends the god's log to a player (unk_09D27C).
class SAccountPlayer;
struct GodLogSender {
    void Start(SAccountPlayer* player);
    void Tick();
    u8 unk0[8];
};
extern GodLogSender gGodLogSender;
int HostSay(const char* text, bool a, int b);
void HostA0390(int a);
void StartSave(void (*done)(int result));
void GodCursorScreenPos(ScreenPos* out);

extern void* lbl_804D6FB8;
extern int lbl_804D7984;
extern GodAnnouncer* lbl_4_bss_55854;
extern const char lbl_8017CCB0[];
class mpsPlayerServerSystem;
extern mpsPlayerServerSystem* gClientsActive; // SNetStartupTask.cpp
extern const char* lbl_804D96A8;
extern u8 gNetObjects[];
extern const int lbl_4_rodata_266A0[]; // each map's world (0x4D: none)
extern const char* const lbl_4_rodata_2632C[];
extern const char* const lbl_4_rodata_2636C; // (unk_094DC4's texts)
extern const char* const lbl_4_rodata_26370;
extern CellArray sZones;

void fn_4_956A4(GodStateHandler* h) {
    gActingList.m1BC = fn_80015538(0);
    for (int i = 9; i >= 0; i--) {
        h->mGodFlags[i] = 0;
    }
    h->mOptions = 0;
    h->mPoints = 0;
    h->mOwner = (GodSystem*)&gActingList;
    h->mState = 0;
}

// Opens the world map.
void GodStateHandler::ToWorldView() {
    Change(new (&gActingList) GodStateWorldView);
    mCountdown = 0;
    mDelay = 0;
    mPhase = 0;
    mSaveAtEnd = 0;
    mAutoSave = 0x4650;
    fn_8000C980(lbl_804D6FB8);
}

void TState<GodSystem>::Enter(GodSystem* owner) {
}

void TState<GodSystem>::Exit(GodSystem* owner) {
}

void GodStateHandler::Shutdown() {
    if (mState != 0) {
        mState->Exit((GodSystem*)&gActingList);
    }
    if (mState != 0) {
        mState->Exit(mOwner);
    }
    mState = 0;
    CloseWhisper();
}

// A frame of the god system (a task).
void fn_4_95890(void) {
    gGodLogSender.Tick();
    if (lbl_804D7984 == 0 && !gActingList.TickShutdown()) {
        gActingList.AutoSave();
        if (gActingList.mState != 0) {
            gActingList.mState->Update((GodSystem*)&gActingList);
        }
    }
}

static void OnShutdownSaved(int result);
static void OnShutdownFaded(int a, int b, void* data);

// The shutdown countdown (true: the screens stop).
u8 GodStateHandler::TickShutdown() {
    int phase;
    do {
    phase = mPhase;
    switch (phase) {
    case 1: {
        if (AnyEventZone()) {
            CancelShutdown();
            return 1;
        }
        switch (mCountdown) {
        case 150:
        case 300:
        case 600:
        case 900:
        case 1200:
        case 1500:
        case 1800: {
            u32 seconds = (u32)mCountdown / 30;
            HostAddressAll();
            if (fn_4_6D3A8(0x176)) {
                lbl_4_bss_55854->Countdown(seconds);
                fn_4_6D424();
            }
            char num[0x64];
            char text[0xC8];
            fn_8001B56C(seconds, num);
            sprintf(text, "\x82\xa0\x82\xc6 %s\x82\xd1\x82\xe5\x82\xa4\x82\xc5 \x82\xbf\x82\xe3\x82\xa4\x82\xbe\x82\xf1\x82\xb5\x82\xdc\x82\xb7\x81\x42", num, lbl_8017CCB0);
            fn_4_139B0(text, 0, 0, 1);
            break;
        }
        }
        if (mCountdown > 0) {
            mCountdown--;
            if (mCountdown == 0) {
                fn_4_EB2E8(gClientsActive);
                if (mSaveAtEnd) {
                    mPhase = 4;
                } else {
                    mPhase = 8;
                }
            }
        }
        return 1;
    }
    case 4:
        if (fn_4_132E8()) {
            StartSave(OnShutdownSaved);
            mPhase = 5;
        }
        return 1;
    case 5:
        return 1;
    case 6:
        fn_80029D50(0x21C);
        mPhase = 7;
        mDelay = 0x1E;
        return 1;
    case 7:
        mDelay--;
        if (mDelay == 0) {
            ((GodState*)gActingList.mState)->FadeOut(OnShutdownFaded);
            mPhase = 8;
        }
        return 1;
    case 8:
        return 0;
    }
    } while (mPhase != phase);
    return 0;
}

void GodStateHandler::Draw() {
    if (gActingList.mState != 0) {
        ((GodState*)gActingList.mState)->UpdateTexts();
    }
}

// A zone of the server starts: the god learns of its world (a message the
// first time), and the screen hears of it; the event zones open the detail
// screen.
static inline bool GodFlagGet(GodStateHandler* h, u32 i) {
    if (i >= 0x4C) {
        HANG();
    }
    return ((1 << (i & 7)) & (s8)h->mGodFlags[i >> 3]) != 0;
}
static inline bool GodFlagOn(GodStateHandler* h, u32 i) {
    if (i >= 0x4C) {
        HANG();
    }
    return GodFlagGet(h, i);
}
static inline void GodFlagSet(GodStateHandler* h, u32 i) {
    if (i >= 0x4C) {
        HANG();
    }
    h->mGodFlags[i >> 3] |= 1 << (i & 7);
}
// Identity inline: passing a value through it changes MWCC's register allocation (docs/permuter.md).
template <class T> static inline T ReadRef(T& v) { return v; }
void GodStateHandler::AddZone(SZone* zone) {
    GodZone* z = (GodZone*)zone;
    int map = ReadRef(z->mMap);
    int world = lbl_4_rodata_266A0[map];
    if (world != 0x4D) {
        bool on = GodFlagOn(this, world);
        if (!on) {
            const GodAreaInfo* info = GodMapArea(map);
            int m = z->mMap;
            if (m != 0x13 && m != 0xBF && info->mName[0] != 0) {
                char text[0x64];
                sprintf(text, lbl_4_rodata_2632C[0], info->mName);
                fn_4_139B0(text, 0, 0, 1);
            }
        }
        GodFlagSet(this, world);
    }
    if (mState != 0) {
        ((GodState*)mState)->OnZoneAdded(zone);
        int m = z->mMap;
        if (m == 0x104 || m == 0x105) {
            GodStateDetailView* s = new (&gActingList) GodStateDetailView;
            if (s != 0 && s->SetZone(z->mMap)) {
                GodStateHandler* h = &gActingList;
                h->Change(s);
            }
        }
    }
}

void GodStateHandler::RemoveZone(SZone* zone) {
    if (mState != 0) {
        ((GodState*)mState)->OnZoneRemoved(zone);
    }
}

void GodStateHandler::Forward0(SCreature* player) {
    if (mState != 0) {
        ((GodState*)mState)->OnPlayerJoined(player);
    }
}

void GodStateHandler::Forward1(SCreature* player) {
    if (mState != 0) {
        ((GodState*)mState)->OnPlayerLeft(player);
    }
}

void GodStateHandler::Forward2() {
    if (mState != 0) {
        ((GodState*)mState)->MenusOn2();
    }
}

void GodStateHandler::Forward3() {
    if (mState != 0) {
        ((GodState*)mState)->MenusOff3();
    }
}

void GodStateHandler::Forward4() {
    if (mState != 0) {
        ((GodState*)mState)->MenusOn4();
    }
}

void GodStateHandler::Forward5() {
    if (mState != 0) {
        ((GodState*)mState)->MenusOff5();
    }
}

void GodStateHandler::Forward6() {
    if (mState != 0) {
        ((GodState*)mState)->MenusOn6();
    }
}

void GodStateHandler::Forward7() {
    if (mState != 0) {
        ((GodState*)mState)->MenusOff7();
    }
}

void GodStateHandler::GetCursor(ScreenPos* out) {
    if (mState == 0) {
        out->x = 0x140;
        out->y = 0xF0;
        return;
    }
    ((GodState*)mState)->GetCursor(out);
}

void GodStateHandler::GetScreenCursor(ScreenPos* out) {
    if (mState == 0) {
        out->x = 0x140;
        out->y = 0xF0;
        return;
    }
    if (((GodState*)mState)->GetId() == 3) {
        GodCursorScreenPos(out);
        return;
    }
    ((GodState*)mState)->GetCursor(out);
}

int GodState::GetId() {
    return 0;
}

GodZone* GodStateHandler::CurrentZone() {
    GodStateDetailView* s = (GodStateDetailView*)Find(3);
    if (s != 0) {
        return s->Zone();
    }
    return 0;
}

SCreature* GodStateHandler::CurrentPicked() {
    GodStateDetailView* s = (GodStateDetailView*)Find(3);
    if (s != 0) {
        return (SCreature*)s->PickedValue();
    }
    return 0;
}

// The world shuts down (with a save at the end).
void GodStateHandler::StartShutdown() {
    if (AnyEventZone()) {
        fn_4_99890((GodState*)mState, lbl_4_rodata_26370);
        return;
    }
    mPhase = 1;
    mSaveAtEnd = 1;
    HostA0390(4);
    if (fn_4_14688()) {
        mCountdown = 0x708;
    } else {
        mCountdown = 0x96;
    }
    mAutoSave = -1;
    if (((GodState*)gActingList.mState)->GetId() != 1) {
        GodStateHandler* h = &gActingList;
        h->Change(new (h) GodStateWorldView);
    }
}

void GodStateHandler::CancelShutdown() {
    if (mPhase == 1) {
        mPhase = 0;
        mCountdown = 0;
        HostAddressAll();
        if (fn_4_6D3A8(0x177)) {
            fn_4_6D424();
        }
        HostSay(lbl_804D96A8, 1, 0);
    }
}

void GodStateHandler::ResetShutdown() {
    mPhase = 0;
    mCountdown = 0;
}

// Whether a zone has an event going on.
s8 GodStateHandler::AnyEventZone() {
    for (CellArrayIterator3 it = CellArrayIterator3(&sZones); !it.IsEnd(); it.Next()) {
        if (((GodZone*)it.Get())->m524 != 0) {
            return 1;
        }
    }
    return 0;
}

// The world restarts (no save).
void GodStateHandler::StartRestart() {
    mPhase = 1;
    mSaveAtEnd = 0;
    mCountdown = 0x96;
    mAutoSave = -1;
    fn_4_6564C();
    if (((GodState*)gActingList.mState)->GetId() != 1) {
        GodStateHandler* h = &gActingList;
        h->Change(new (h) GodStateWorldView);
    }
}

static void OnShutdownSaved(int result) {
    gActingList.mPhase = 6;
}

void GodStateHandler::ClearAutoSave() {
    mAutoSave = 0;
}

static void OnAutoSaved(int result);

void GodStateHandler::AutoSave() {
    if (mAutoSave > 0) {
        mAutoSave--;
    }
    if (mAutoSave == 0 && fn_4_132E8()) {
        ((GodState*)mState)->CloseMenus();
        StartSave(OnAutoSaved);
        mAutoSave = 0x4650;
    }
}

static void OnAutoSaved(int result) {
}

static void OnShutdownFaded(int a, int b, void* data) {
    fn_8000586C(0xB, 0);
}

void fn_4_96490(GodStateHandler* h, mpsStream* s) {
    s->WriteData(&h->mOptions, 1);
    s->WriteU32(h->mPoints);
    s->WriteData(h->mGodFlags, 0xA);
}

void fn_4_964F0(GodStateHandler* h, mpsStream* s) {
    fn_8001878C(s, &h->mOptions, 1);
    s->ReadU32((u32*)&h->mPoints);
    fn_8001878C(s, h->mGodFlags, 0xA);
}

void GodStateHandler::SetFlag(s16 i) {
    if ((u32)i >= 5) {
        HANG();
    }
    (&mOptions)[(u32)i >> 3] |= 1 << (i & 7);
}

void GodStateHandler::ClearFlag(s16 i) {
    if ((u32)i >= 5) {
        HANG();
    }
    (&mOptions)[(u32)i >> 3] &= ~(1 << (i & 7));
}

bool GodStateHandler::HasFlag(s16 i) {
    if ((u32)i >= 5) {
        HANG();
    }
    return ((1 << (i & 7)) & (&mOptions)[(u32)i >> 3]) != 0;
}

void GodStateHandler::SaveNow() {
    if (fn_4_132E8()) {
        StartSave(OnAutoSaved);
        return;
    }
    fn_4_99890((GodState*)mState, lbl_4_rodata_2636C);
}

int GodStateHandler::AddPoints(int n) {
    mPoints += n;
    if (mPoints > 100000) {
        mPoints = 100000;
    } else if (mPoints < 0) {
        mPoints = 0;
    }
    return mPoints;
}

void* GodState::operator new(u32 size, GodStateHandler* handler) {
    if (size > 200) {
        HANG();
    }
    u8* buf = handler->mBuffers[0];
    if ((u8*)handler->mState == buf) {
        return handler->mBuffers[1];
    }
    return buf;
}

// Whether the detail screen shows the zone a net object is in.
bool GodStateHandler::IsDetailOf(u16 id) {
    if (mState == 0) {
        return 0;
    }
    if (((GodState*)mState)->GetId() != 3) {
        return 0;
    }
    u8* obj = (u8*)fn_8001983C(gNetObjects, id);
    if (obj == 0) {
        return 0;
    }
    GodStateDetailView* s = (GodStateDetailView*)Find(3);
    if (s == 0) {
        return 0;
    }
    GodZone* zone = s->Zone();
    if (zone == 0) {
        return 0;
    }
    GodZone* at = *(GodZone**)(obj + 0x110);
    if (at == 0) {
        return 0;
    }
    return zone->mMap == at->mMap;
}

void GodStateHandler::CreatureCall0(int a, int b, u16 id) {
    if (IsDetailOf(id)) {
        GodCreature* c = FindCreaturePanel(id);
        if (c != 0) {
            c->Say((const void*)a, b);
        }
    }
}

void GodStateHandler::CreatureCall1(int a, u16 id) {
    if (IsDetailOf(id)) {
        GodCreature* c = FindCreaturePanel(id);
        if (c != 0) {
            c->SetIcons((const u16*)a);
        }
    }
}

void GodStateHandler::CreatureCall2(u16 id) {
    if (IsDetailOf(id)) {
        GodCreature* c = FindCreaturePanel(id);
        if (c != 0) {
            c->Balloon8FC8();
        }
    }
}

void GodStateHandler::CreatureCall3(int a, int b, int c2, u16 id) {
    if (IsDetailOf(id)) {
        GodCreature* c = FindCreaturePanel(id);
        if (c != 0) {
            c->Show((const void*)a, b, c2);
        }
    }
}

void GodStateHandler::CreatureCall4(u16 id) {
    if (IsDetailOf(id)) {
        GodCreature* c = FindCreaturePanel(id);
        if (c != 0) {
            c->Open();
        }
    }
}

void GodStateHandler::CreatureCall5(u16 id) {
    if (IsDetailOf(id)) {
        GodCreature* c = FindCreaturePanel(id);
        if (c != 0) {
            c->Balloon923C();
        }
    }
}

void GodStateHandler::CreatureCall6(u16 id) {
    if (IsDetailOf(id)) {
        GodCreature* c = FindCreaturePanel(id);
        if (c != 0) {
            c->Balloon9270();
        }
    }
}

void GodStateHandler::CreatureCall7(u16 id) {
    if (IsDetailOf(id)) {
        GodCreature* c = FindCreaturePanel(id);
        if (c != 0) {
            c->Balloon93F4();
        }
    }
}

void GodStateHandler::Remove(u16 id) {
    if (IsDetailOf(id)) {
        GodCreature* c = FindCreaturePanel(id);
        if (c != 0) {
            c->Close();
        }
    }
}

void GodStateHandler::CreatureCall9(u16 id) {
    if (IsDetailOf(id)) {
        GodCreature* c = FindCreaturePanel(id);
        if (c != 0) {
            c->ClearTimer();
        }
    }
}

void GodStateHandler::CreatureCall10(u16 id) {
    if (IsDetailOf(id)) {
        GodCreature* c = FindCreaturePanel(id);
        if (c != 0) {
            c->Clear();
        }
    }
}

void TState<GodSystem>::Update(GodSystem* owner) {
}
