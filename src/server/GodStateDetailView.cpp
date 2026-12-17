// The god view's detail screen of a zone (GodState id 3): the zone's map
// scrolled after the cursor (or a picked creature), the creatures marked on
// it, a count of the players there, and the way back to the world or
// dungeon map. Names are placeholders.
// NONMATCHING: PickNext (95%): register allocation only. The original
// colours this/sound into r30/r31 (ours: r23/r24, the rest shifted up) and
// the slot walk's pointer into r3. Declaring sc/v at the top fixes the
// volatile registers but adds two pool registers; reordering the locals,
// the sound test or the if/switch does not move this/sound.
#include "types.h"
#include "game/common.h"
#include "game/GodState.h"
#include "game/main/Frame.h"
#include "game/SCreature.h"
#include "game/main/Pad.h"

#define HANG() while (true) {}

// Unreferenced in this unit; kept as in the original (see HostRodata.h).
static const u32 sGodRodataMask[2] = {0xEC8B445E, 0xABAFAFB0};
static const u32 sRodataHead[2] = {0, 0};
static const u32 sRodataHead6[2] = {6, 0};

// The host units' unreferenced file statics (as in SerLoaderLinear).
static u32 sRed = 0xA40025FF;
static u32 sYellow = 0xFFD63FFF;
static u32 sGreen = 0x67CC67FF;
static u8 sUnkC = 1;
static f64 sUnk10 = 3.0;
static f64 sUnk18 = 0.5;

// The god view's map (unk_0A4860).
struct GodView {
    f32 mScaleX;
    f32 mScaleY;
    s16 mMinX;
    s16 mMinY;
    s16 mMaxX;
    s16 mMaxY;
    f32 mWidth;
    f32 mHeight;
    int mMap;
};
extern GodView lbl_4_bss_69588;
extern ScreenPos lbl_4_bss_695A4; // the scroll

static Vec2 sCursor(0.0f, 0.0f); // the cursor on the zone's map
static Vec2 sTarget;             // where to go back to
static s8 sHasTarget;

extern PlayerPad lbl_4_rodata_29E70; // the god's pad (previous unit)
extern const int lbl_4_rodata_266A0[]; // each map's world
struct MapInfo {
    u8 unk0[0xC];
    u32 mFile;
};
extern const MapInfo lbl_4_rodata_28930[];
extern int lbl_4_bss_5A158;


extern "C" {
u8 fn_80023CDC(void);
void fn_800232C8(void);
void fn_80023694(int file, void (*done)(int a, int b, void* data));
void fn_8002EA54(int slot, void* data);
void fn_8002EAC8(int slot);
void fn_80031268(void);
void fn_80031240(int a);
void fn_80030E50(int a, int b, int c);
u32 fn_80015A68(int a);
void fn_80021EEC(int a, PlayerPad* pad);

void fn_80029A78(int screen, int a, int b, int c, int d, int e);
void fn_8001B56C(int value, char* out);
GodZone* fn_4_57FA4(int zone);
#define fn_4_E6C7C ZonePlayerCount__FP4Zone
int fn_4_E6C7C(GodZone* zone); // its player count
}
extern "C" char* strcpy(char* dst, const char* src);
extern "C" char* strcat(char* dst, const char* src);
extern "C" u32 strlen(const char* s);
extern "C" int memcmp(const void* a, const void* b, u32 n);
extern "C" void* memcpy(void* dst, const void* src, u32 n);
void GodShowMap(int map);
void GodHide();
void EffectTick();
extern "C" void fn_4_A5CDC(const Vec2* pos, ScreenPos* out);

void GodStateDetailView::Enter(GodSystem* owner) {
    mPhase = 0;
    mNext = 0;
    sHasTarget = 0;
    mC4 = 0;
    mWarnText = 0;
    mCountText = 0;
}

static void OnMapLoaded(int a, int b, void* data);

void GodStateDetailView::Update(GodSystem* owner) {
    switch (mPhase) {
    case 0:
        if (fn_80023CDC()) {
            fn_800232C8();
            fn_80023694(GodMapValue(mZone), OnMapLoaded);
            mPhase = 1;
        }
        break;
    case 1:
        break;
    default:
        Tick();
        Frame1(owner);
        break;
    }
}

// The zone's map file is in.
static void OnMapLoaded(int a, int b, void* data) {
    fn_8002EA54(0x45, data);
    ((GodStateDetailView*)gActingList.mState)->Start();
}

// Keeps the scroll inside the map with the cursor centered.
static inline void ScrollToCursor(GodView* v, ScreenPos* sc) {
    sc->x = sCursor.x - 160.0f * (v->mWidth / v->mScaleX);
    sc->y = sCursor.y - 120.0f * (v->mHeight / v->mScaleY);
    if (sc->x < v->mMinX) {
        sc->x = v->mMinX;
    }
    if (sc->y < v->mMinY) {
        sc->y = v->mMinY;
    }
    f32 kx = 2.0f * v->mScaleX;
    f32 ky = 2.0f * v->mScaleY;
    f32 w = 640.0f * v->mWidth / kx;
    if ((f32)sc->x + w > (f32)v->mMaxX) {
        sc->x = (f32)v->mMaxX - w;
    }
    f32 h = 480.0f * v->mHeight / ky;
    if ((f32)sc->y + h > (f32)v->mMaxY) {
        sc->y = (f32)v->mMaxY - h;
    }
}

void GodStateDetailView::Start() {
    mPhase = 2;
    GodPanelsInit();
    GodState::Enter((GodSystem*)&gActingList);
    GodShowMap(mZone);
    fn_80031268();
    fn_80030E50(0, 1, 5);
    for (int i = 0; i < 0x41; i++) {
        mMarks[i] = 0xFFFF;
    }
    UpdateMarks(mMarks);
    mPicked = 0;
    ScreenPos* sc = &lbl_4_bss_695A4;
    GodView* v = &lbl_4_bss_69588;
    if (sHasTarget) {
        sCursor = sTarget;
        FocusOn(mFocus);
        sHasTarget = 0;
    } else {
        sCursor.x = (f32)v->mMinX + v->mWidth / 2.0f;
        sCursor.y = (f32)v->mMinY + v->mHeight / 2.0f;
        PickNext(0);
    }
    ScrollToCursor(v, sc);
    mFollowing = 0;
}

static const u8 sFrameHidden[1] = {0x20};

// A frame of the screen.
void GodStateDetailView::Frame1(GodSystem* owner) {
    if (TickFade()) {
        return;
    }
    GodZone* zone = fn_4_57FA4(mZone);
    if (zone == 0 || zone->mState != 3) {
        Cancel();
        return;
    }
    UpdateMarks(mMarks);
    if (!mFollowing) {
        if (Scroll(owner, &lbl_4_rodata_29E70)) {
            return;
        }
    } else {
        u8 b;
        if (fn_80022DE0(&lbl_4_rodata_29E70)) {
            b = (lbl_8030A138[lbl_4_rodata_29E70.mPort].mButtons >> 10) & 1;
        } else {
            b = 0;
        }
        if (b) {
            PickNext(1);
        }
    }
    if (fn_80015A68(*(int*)((u8*)owner + 0x1BC)) == 0 && !mFollowing && zone->mMap != 0x104) {
        HandleShortcuts();
    }
    UpdatePanels();
    EffectTick();
    if (mPicked != 0 && mPicked->Label() && mPickedId == mPicked->GetId()) {
        Vec2 pos;
        pos.x = mPicked->mPos.x;
        pos.y = mPicked->mPos.y;
        ScreenPos sp;
        fn_4_A5CDC(&pos, &sp);
        ShowLabel(mPicked->Label(), sp);
        *(int*)((u8*)mFrame + 0x120) = (int)mPicked->mCreature;
        return;
    }
    mFrame->mFlags |= sFrameHidden[0];
    *(int*)((u8*)mFrame + 0x120) = 0;
}

static inline s8 PadX(PlayerPad* pad) {
    return fn_80022DE0(pad) ? (u8)lbl_8030A138[pad->mPort].mStickX : 0;
}

static inline s8 PadY(PlayerPad* pad) {
    return fn_80022DE0(pad) ? (u8)lbl_8030A138[pad->mPort].mStickY : 0;
}

static inline u8 PadButton(PlayerPad* pad, int bit) {
    return fn_80022DE0(pad) ? (lbl_8030A138[pad->mPort].mButtons >> bit) & 1 : 0;
}

// A creature's position and last step, by value (the original reads each
// coordinate from its own returned copy: a dead store to the stack shows it).
static inline Vec2 PosOf(GodCreature* c) {
    return c->mPos;
}

static inline Vec2 DeltaOf(GodCreature* c) {
    return c->mDelta;
}

// Moves the cursor with the stick (the scroll follows it to the edges) and
// picks the creature under it.
u8 GodStateDetailView::Scroll(GodSystem* owner, PlayerPad* pad) {
    s16 ox;
    s16 oy;
    u8 keep = 0;
    int owner1BC = *(int*)((u8*)owner + 0x1BC);
    if (fn_80015A68(owner1BC) == 0 || mFollowing) {
        ox = sCursor.x;
        oy = sCursor.y;
        if (fn_80015A68(*(int*)((u8*)owner + 0x1BC)) == 0) {
            fn_80021EEC(1, pad);
        }
        fn_80022DE0(pad);
        f32 dx = 0.05f * (f32)PadX(pad);
        f32 dy = 0.05f * (f32)PadY(pad);
        if (0.0f == dx && 0.0f == dy) {
            if (mPicked != 0) {
                keep = 1;
            }
        } else {
            sCursor.x += dx;
            sCursor.y -= dy;
        }
    } else if (mPicked != 0) {
        keep = 1;
    }
    ScreenPos* sc = &lbl_4_bss_695A4;
    GodView* v = &lbl_4_bss_69588;
    f32 kx = 2.0f * v->mScaleX;
    f32 ky = 2.0f * v->mScaleY;
    s16 sx = kx * (sCursor.x - (f32)sc->x) / v->mWidth;
    s16 sy = ky * (sCursor.y - (f32)sc->y) / v->mHeight;
    if ((f32)sx <= 64.0f) {
        sc->x = (f32)sc->x - v->mWidth * (64.0f - (f32)sx) / kx;
        if (sc->x < v->mMinX) {
            sc->x = v->mMinX;
            if (sx < 0) {
                sCursor.x = ox;
            }
        }
    }
    if ((f32)sy <= 64.0f) {
        sc->y = (f32)sc->y - v->mHeight * (64.0f - (f32)sy) / ky;
        if (sc->y < v->mMinY) {
            sc->y = v->mMinY;
            if (sy < 0) {
                sCursor.y = oy;
            }
        }
    }
    if ((f32)sx >= 576.0f) {
        sc->x = (f32)sc->x + v->mWidth * ((f32)sx - 576.0f) / kx;
        f32 w = 640.0f * v->mWidth / kx;
        if ((f32)sc->x + w > (f32)v->mMaxX) {
            sc->x = (f32)v->mMaxX - w;
            if ((f32)sx > 640.0f) {
                sCursor.x = ox;
            }
        }
    }
    if ((f32)sy >= 416.0f) {
        sc->y = (f32)sc->y + v->mHeight * ((f32)sy - 416.0f) / ky;
        f32 h = 480.0f * v->mHeight / ky;
        if ((f32)sc->y + h > (f32)v->mMaxY) {
            sc->y = (f32)v->mMaxY - h;
            if ((f32)sy > 480.0f) {
                sCursor.y = oy;
            }
        }
    }
    if (fn_80015A68(*(int*)((u8*)owner + 0x1BC)) == 0) {
        fn_80021EEC(1, pad);
        if (PadButton(pad, 8)) {
            if (Zone()->mMap != 0x104) {
                OpenCommandMenu();
            }
        } else if (PadButton(pad, 10)) {
            PickNext(1);
        }
    }
    if (!keep) {
        ScreenPos p;
        p.x = sCursor.x;
        p.y = sCursor.y;
        mPicked = (GodCreature*)PanelAt(&p);
        if (mPicked != 0) {
            mPickedId = mPicked->GetId();
            ShowPanel(mPicked);
        } else {
            mPickedId = 0xFFFF;
        }
    } else if (mPicked != 0) {
        if (mPickedId == mPicked->GetId()) {
            sCursor.x += DeltaOf(mPicked).x;
            sCursor.y += DeltaOf(mPicked).y;
        } else {
            mPicked = 0;
        }
    }
    return 0;
}

void OnCancelDone(int a, int b, void* data);

// Back to the map the zone is on.
void GodStateDetailView::Cancel() {
    FadeOut(OnCancelDone);
    fn_80031240(5);
    mNext = 5;
}

void OnCancelDone(int a, int b, void* data) {
    GodStateHandler* sys = &gActingList;
    GodStateDetailView* self = (GodStateDetailView*)sys->mState;
    GodZone* zone = fn_4_57FA4(self->mZone);
    if (zone != 0 && GodMapKind(self->mZone) == 2) {
        GodStateDungeonView* s = new (sys) GodStateDungeonView;
        lbl_4_bss_5A158 = lbl_4_rodata_266A0[zone->mMap];
        sys->Change(s);
    } else {
        sys->Change(new (sys) GodStateWorldView);
    }
}

static const u8 sFrameHidden2[1] = {0x40};

void GodStateDetailView::Exit(GodSystem* owner) {
    fn_8002EAC8(0x45);
    GodHide();
    GodState::Exit(owner);
    GodPanelsRelease();
    if (mCountText != 0) {
        mCountText->mFlags |= sFrameHidden2[0];
    }
    if (mWarnText != 0) {
        mWarnText->mFlags |= sFrameHidden2[0];
    }
}

// (Shift-JIS) "hitori", "futari", "nin", " (are here).", "event".
#define sTextOne "\x82\xd0\x82\xc6\x82\xe8"
#define sTextTwo "\x82\xd3\x82\xbd\x82\xe8"
#define sTextMany "\x82\xc9\x82\xf1"
#define sTextHere " \x82\xa9\x82\xad\x82\xea\x82\xc4\x82\xa2\x82\xdc\x82\xb7\x81\x42"
#define sTextWarn "\x83\x43\x83\x78\x83\x93\x83\x67\x92\x86"

// The count of the players in the zone's world, and a warning.
void GodStateDetailView::UpdateTexts() {
    GodZone* zone = fn_4_57FA4(mZone);
    if (zone == 0) {
        return;
    }
    DrawPanels();
    int map = zone->mMap;
    int count = 0;
    int world = lbl_4_rodata_266A0[map];
    if (GodMapKind(map) != 2) {
        for (int i = 0; i < 0x146; i++) {
            if (world == lbl_4_rodata_266A0[i]) {
                GodZone* z = fn_4_57FA4(i);
                if (z != 0) {
                    if (z == zone) {
                        fn_4_E6C7C(z);
                    } else {
                        count += fn_4_E6C7C(z);
                    }
                }
            }
        }
        char text[0x64];
        if (count != 0) {
            if (count == 1) {
                strcpy(text, sTextOne);
            } else if (count == 2) {
                strcpy(text, sTextTwo);
            } else {
                fn_8001B56C(count, text);
                strcat(text, sTextMany);
            }
            strcat(text, sTextHere);
            if (strlen(text) >= 0x64) {
                HANG();
            }
            if (mCountText != 0) {
                mCountText->SetCode((int)text);
            } else {
                mCountText = new FrameText(0x1A4, 0x172, text);
            }
            mCountText->Move(0x26C - (mCountText->mRight - mCountText->mX), 0x172);
        } else if (mCountText != 0) {
            mCountText->mFlags |= sFrameHidden2[0];
            mCountText = 0;
        }
    }
    if (zone->m524 != 0) {
        if (mWarnText != 0) {
            mWarnText->SetCode((int)sTextWarn);
            return;
        }
        mWarnText = new FrameText(0x50, 0x50, sTextWarn);
        return;
    }
    if (mWarnText != 0) {
        mWarnText->mFlags |= sFrameHidden2[0];
        mWarnText = 0;
    }
}

// The zone's creatures' slots, in table order (placeholder name). The
// original reads the table through a pointer: it re-adds the end from it.
struct SlotIter {
    ZoneTable* t;
    void** p;
    SlotIter(ZoneTable* table) {
        t = table;
        p = table->mSlots;
        if (*p == 0) {
            Next();
        }
    }
    u8 More() { return p < t->mSlots + 0x41; }
    void Next() {
        while (*++p == 0 && p < t->mSlots + 0x41) {
        }
    }
};

// The marks of the zone's creatures that show (their ids): the ones gone
// lose their mark, the new ones get one.
void GodStateDetailView::UpdateMarks(u16* marks) {
    int i;
    u16 now[0x41];
    for (i = 0; i < 0x41; i++) {
        now[i] = 0xFFFF;
    }
    int n = 0;
    GodZone* zone = fn_4_57FA4(mZone);
    if (zone != 0) {
        ZoneTable t = ((SZone*)zone)->Collect(0, 0);
        for (SlotIter it(&t); it.More(); it.Next()) {
            u8* c = (u8*)*it.p;
            if (*(void**)(c + 0x110) == 0) {
                HANG();
            }
            u32 flags = *(u16*)(c + 4);
            if ((flags & 0x20) || (flags & 0x10) || (flags & 0x40) || (flags & 0x80)) {
                now[n++] = *(u16*)c;
            }
        }
    }
    if (n > 0x41) {
        HANG();
    }
    if (memcmp(marks, now, sizeof(now)) == 0) {
        return;
    }
    for (i = 0; i < n; i++) {
        int j;
        for (j = 0; j < 0x41; j++) {
            if (now[i] == marks[j]) {
                marks[j] = 0xFFFF;
                break;
            }
        }
        if (j == 0x41) {
            ShowCreature(((SZone*)zone)->Find(now[i]));
        }
    }
    for (i = 0; i < 0x41; i++) {
        if (marks[i] != 0xFFFF) {
            if (mPickedId == marks[i]) {
                mPicked = 0;
            }
            delete FindCreaturePanel(marks[i]);
        }
    }
    memcpy(marks, now, sizeof(now));
}

GodZone* GodStateDetailView::Zone() {
    return fn_4_57FA4(mZone);
}

int GodStateDetailView::PickedValue() {
    if (mPicked != 0) {
        return (int)mPicked->mCreature;
    }
    return 0;
}

#pragma push
#pragma optimization_level 0
u8 GodStateDetailView::SetZone(int zone) {
    if (lbl_4_rodata_28930[zone].mFile == 0xFFFFFFFF) {
        return 0;
    }
    mZone = zone;
    return 1;
}
#pragma pop

void GodStateDetailView::FocusOn(u16* id) {
    ShowPanel(FindCreaturePanel(*id));
}

void GodStateDetailView::SetTarget(ScreenPos* pos, int value) {
    sTarget.x = pos->x;
    sTarget.y = pos->y;
    mFocus = (u16*)value;
    sHasTarget = 1;
}

// Picks the next marked creature after the picked one and centers on it.
void GodStateDetailView::PickNext(u8 sound) {
    GodCreature* old = mPicked;
    GodZone* zone = fn_4_57FA4(mZone);
    if (zone == 0) {
        return;
    }
    switch (zone->mState) {
    case 3: {
    u16 cur = 0xFFFF;
    if (mPicked != 0) {
        cur = mPicked->GetId();
    }
    u16* first = 0;
    u8 found = 0;
    u8 passed = 0;
    ZoneTable t = ((SZone*)zone)->Collect(0, 0);
    for (SlotIter it(&t); it.More(); it.Next()) {
        u8* c = (u8*)*it.p;
        if (*(void**)(c + 0x110) == 0) {
            HANG();
        }
        if ((*(u16*)(c + 4) & 0x10) && !((((s8*)c)[0x21] >> 4) & 1) && !(((s8*)c)[0x21] & 0x20) && !(((s8*)c)[0x21] & 0x40)) {
            if (first == 0) {
                first = (u16*)c;
            }
            if (cur == 0xFFFF) {
                mPicked = FindCreaturePanel(*(u16*)c);
                found = 1;
                break;
            }
            if (passed) {
                mPicked = FindCreaturePanel(*(u16*)c);
                found = 1;
                break;
            }
            if (cur == *(u16*)c) {
                passed = 1;
            }
        }
    }
    if (!found && first != 0) {
        mPicked = FindCreaturePanel(*first);
    }
    if (mPicked != 0) {
        const Vec2& at = PosOf(mPicked);
        ScreenPos p;
        p.x = at.x;
        p.y = at.y - 0.3;
        SetTarget(&p, PickedValue());
        ScreenPos* sc = &lbl_4_bss_695A4;
        GodView* v = &lbl_4_bss_69588;
        sHasTarget = 1;
        sCursor = sTarget;
        FocusOn(mFocus);
        sHasTarget = 0;
        ScrollToCursor(v, sc);
        if (sound && old != mPicked) {
            fn_80029A78(0x21A, 0x64, 0x40, 0, 0, 0);
        }
    }
        break;
    }
    }
}

void GodStateDetailView::GetCursor(ScreenPos* out) {
    out->x = sCursor.x;
    out->y = sCursor.y;
}

void GodStateDetailView::SetCursor(ScreenPos* pos) {
    sCursor.x = pos->x;
    sCursor.y = pos->y;
}

int GodStateDetailView::GetId() {
    return 3;
}
