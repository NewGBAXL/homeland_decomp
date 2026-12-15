// main.dol 0x800287C0-0x8002A3F8: the sound system on MusyX: the sound
// groups (pushed and popped as a stack, their sample data streamed from the
// disc through a 256 KiB window), the two background music channels (tunes
// named in sBgmNames, each with its own volume) and 64 sound effect slots
// (delayed starts, fades). An alarm runs the fades every 50 ms. Everything is
// called by address (the RELs too), so the address names are kept.
// NONMATCHING: fn_80028AA8 (99.8%): with state/c/i declared up front only
// &sGroups's register differs (the original takes r28, ours reuses the
// statics base r29); the 24 declaration orders, a named sGroups pointer
// (top or late), and for/do-while/!= forms of the pop loop don't change it.
// fn_80029A78 (99.65%): `exact` and s->mDelay swap r12/r31; s32/u8/int
// exact, in-place `d +=`, d up front and autowrap --pairs didn't help, and a
// 15-minute permuter run (harness exact) found nothing.

extern "C" {
void* memcpy(void* dst, const void* src, unsigned long n);
void DCStoreRange(void* addr, u32 n);
void OSYieldThread();
s64 OSGetTime();
int OSGetSoundMode();
void AIInit(u8* stack);

struct OSAlarm {
    u8 _00[0x28];
};
typedef void (*OSAlarmHandler)(OSAlarm* alarm, void* context);
void OSCreateAlarm(OSAlarm* alarm);
void OSSetPeriodicAlarm(OSAlarm* alarm, s64 start, s64 period, OSAlarmHandler handler);
void OSCancelAlarm(OSAlarm* alarm);

struct SND_HOOKS {
    void* (*malloc)(u32 size);
    void (*free)(void* p);
};
void sndSetHooks(SND_HOOKS* hooks);
int sndInit(u8 voices, u8 music, u8 sfx, u8 studios, u32 flags, u32 aramSize);
void sndQuit();
void sndSetSampleDataUploadCallback(void* (*callback)(u32 offset, u32 bytes), u32 chunkSize);
void sndOutputMode(int mode);
void sndVolume(u8 volume, u16 time, u8 volGroup);
void sndMasterVolume(u8 volume, u16 time, u8 music, u8 fx);
bool sndPushGroup(void* prj, u16 gid, void* samples, void* sdir, void* pool);
bool sndPopGroup();
u32 sndFXStartEx(u16 fid, u8 vol, u8 pan, u8 studio);
u32 sndFXCheck(u32 vid);
bool sndFXKeyOff(u32 vid);
bool sndFXCtrl(u32 vid, u8 ctrl, u8 value);

// The heaps (heaps.cpp).
void* fn_800182A8(int heap, u32 size);
void fn_80018378(void* p);
// The interrupt lock (interrupt_lock.cpp).
void fn_8001B364();
void fn_8001B3A4();
// The disc (unk_800231B0).
void fn_800232C8(); // lock
u32 fn_80023394(int file); // size
void* fn_80023480(int file, int a);
void fn_8002350C(int file, int a, void* dst, u32 size, u32 offset);
void fn_800235D0(int file, int a, void* dst, u32 size, u32 offset);
void fn_80023A14(); // unlock
void fn_80023A8C();
u8 fn_80023DD4();
// The streamed file cache (stream_cache.cpp) and the DSP streams (bgm_stream.cpp).
void fn_8002BF6C();
void fn_8002C020();
void fn_8002C168(const char* name, int index);
void fn_8002BD14();
}

// A value moving linearly to a target (ramp.cpp).
struct IntTween {
    /* 0x00 */ s32 mValue;
    /* 0x04 */ s32 mDelta;
    /* 0x08 */ s32 mTarget;
    /* 0x0C */ s32 mSteps;
    /* 0x10 */ u32 mLeft;

    void Set(s32 v) {
        mValue = mTarget = v;
        mLeft = 0;
    }
};

// One channel's DSP stream (bgm_stream.cpp).
struct BgmStream {
    BgmStream() { m118 = 0; }

    /* 0x000 */ u8 _000[0x118];
    /* 0x118 */ int m118;
    /* 0x11C */ u8 _11C[0x140 - 0x11C];
};

// A tune player (bgm_player.cpp).
struct Bgm {
    /* 0x000 */ u32 mId;
    /* 0x004 */ u8 _004[0x20 - 0x4];
    /* 0x020 */ BgmStream mLeft;
    /* 0x160 */ BgmStream mRight;
    /* 0x2A0 */ u8 _2A0[0x340 - 0x2A0];
    /* 0x340 */ int mState; // 0: idle
    /* 0x344 */ int m344;
};

// A background music channel.
struct BgmChannel {
    /* 0x000 */ int mId; // the tune (0xFF: free)
    /* 0x004 */ u8 _004[0x20 - 0x4];
    /* 0x020 */ Bgm mBgm;
    /* 0x368 */ u8 _368[0x380 - 0x368];
    /* 0x380 */ u8 mVolume;
    /* 0x381 */ u8 _381[0x3A0 - 0x381];
};

// A sound group on the stack.
struct SoundGroup {
    /* 0x0 */ int mId;
    /* 0x4 */ void* mProject;
    /* 0x8 */ void* mPool;
    /* 0xC */ void* mSampleDir;
};

struct SoundGroupStack {
    SoundGroupStack() : mCount(0) {}

    void Push(SoundGroup g) {
        if (mCount >= sizeof(mGroups) / sizeof(mGroups[0])) {
            while (true) {}
        }
        mGroups[mCount++] = g;
    }
    SoundGroup Pop() {
        if (mCount <= 0) {
            while (true) {}
        }
        return mGroups[--mCount];
    }

    /* 0x000 */ SoundGroup mGroups[20];
    /* 0x140 */ int mCount;
};

// A sound effect slot.
struct SoundSlot {
    SoundSlot() {}

    /* 0x00 */ int mDelay; // counts up to 0, then the sound starts
    /* 0x04 */ int mSound; // -1: free
    /* 0x08 */ u32 mVoice; // -1: none
    /* 0x0C */ u8 mVolume;
    /* 0x0D */ u8 mPan;
    /* 0x0E */ s8 mForce;
    /* 0x10 */ int mFade;
    /* 0x14 */ IntTween mTween;
};

extern "C" {
void fn_8002A8CC(const char* name, char* left, char* right);
void fn_8002A94C(Bgm* bgm, u32 id);
void fn_8002A9C8(Bgm* bgm);
void fn_8002AA00(Bgm* bgm, const char* name, u8 volume);
void fn_8002AA24(Bgm* bgm);
void fn_8002AA4C(Bgm* bgm, u8 volume);
void fn_8002AAF4(Bgm* bgm, u8 volume, int fade);
void fn_8002AB70(Bgm* bgm, const char* name, u8 volume, int fade);
void fn_8002AB90(Bgm* bgm, int fade);
void fn_8002ABD0(Bgm* bgm);
void fn_8002CA60(IntTween* t, s32 target, u32 steps);
s32 fn_8002CA8C(IntTween* t);

void* fn_800287C0(u32 size);
void fn_800287E8(void* p);
void fn_80028808();
void fn_80028840();
u16 fn_80028868(int group);
u16 fn_8002888C(int sound);
void fn_800288B4();
void fn_80028AA8();
void fn_80028B70(SoundSlot* s);
void fn_80028B98();
void fn_80028BB8(OSAlarm* alarm, void* context);
int fn_80028CC0(int group);
void fn_80028CE0(int volume);
u8 fn_80028D6C(int id, int volume);
void fn_80028DB4(int volume);
u8 fn_80028E04(int volume);
const char* fn_80028E1C(int id);
void fn_80028E48(int id, int slot);
u8 fn_80028EC4(int group);
void fn_80028F58(int group, int mode);
void fn_800291DC();
void fn_80029294(int group);
void fn_800292FC(int count, const int* groups);
void fn_80029400();
void fn_80029430(int count, const int* groups, int mode);
void fn_80029490(int count, const int* groups);
void fn_800294E4();
void fn_80029510();
void fn_8002953C();
void fn_80029564();
void fn_80029594();
void fn_800295C0(u8 mute);
void fn_800295EC(int id, u8 volume, u8 force);
void fn_800296E8(int id);
void fn_80029764();
void fn_800297D8(int id, u8 volume, int fade);
void fn_80029868(int id, u8 volume, int fade, u8 force);
void fn_8002998C(int id, int fade);
void fn_80029A04(int fade);
SoundSlot* fn_80029A78(int sound, u8 volume, u8 pan, int delay, int fade, s8 force);
int fn_80029B98(int sound, u8 volume, u8 pan, u8 force);
void fn_80029C20();
void fn_80029D18(int sound);
void fn_80029D50(int sound);
void fn_80029DE0();
void fn_80029E70(u8 mute);
int fn_80029ED0(int id);
int fn_80029F28();
int fn_80029F90(SoundSlot* s);
void fn_8002A048(int sound, u8 volume, int fade);
void fn_8002A0E8(int sound, int fade);
void* fn_8002A110(u32 offset, u32 bytes);
SoundGroup fn_8002A228(SoundGroupStack* st, int i);
SoundGroup fn_8002A274(SoundGroupStack* st, int i);
}

static const int sGroupIds[29] = {
    0x392D, 0x3931, 0x3935, 0x3939, 0x393D, 0x3941, 0x3945, 0x3949, 0x394D, 0x3951,
    0x3955, 0x3959, 0x395D, 0x3961, 0x3965, 0x3969, 0x396D, 0x3971, 0x3975, 0x3979,
    0x397D, 0x3981, 0x3985, 0x3989, 0x398D, 0x3991, 0x3995, 0x3999, 0x399D,
};

static const u8 sBgmVolumes[120] = {
    75, 85, 80, 80, 80, 80, 80, 70, 80, 100, 75, 75, 70, 66, 80,
    70, 75, 75, 70, 70, 72, 75, 75, 65, 70, 67, 75, 75, 65, 75,
    70, 67, 67, 65, 70, 70, 67, 75, 68, 80, 85, 75, 60, 80, 75,
    70, 75, 85, 65, 75, 85, 70, 85, 70, 65, 80, 75, 60, 70, 65,
    70, 82, 70, 65, 73, 80, 80, 70, 90, 80, 100, 70, 100, 100, 110,
    100, 100, 100, 100, 100, 100, 100, 90, 100, 100, 100, 100, 100, 100, 100,
    100, 100, 100, 100, 100, 90, 90, 90, 85, 60, 60, 60, 70, 70, 70,
    85, 95, 80, 80, 80, 80, 80, 80, 80, 80, 80, 80, 80, 80, 100,
};

static const int sStageGroups[6] = {1, 2, 3, 4, 5, 6};

static const char* sBgmNames[120] = {
    "2nd_event_dungeon_collapse",
    "2nd_event_yumemino_fue",
    "JK11_kamisama",
    "JK12_sad_situation",
    "JK13_inside_boss",
    "JK14_bright_situation",
    "JK15_general",
    "JK16_sad_scene",
    "JK17_dark_room",
    "JK18_yumedamari",
    "JK19_sound_of_lava",
    "JK20_yumedamari_fue_plus",
    "JK21_neru_voice",
    "M02_system",
    "M03_school",
    "M04_home",
    "M05_croats",
    "M06_field_01",
    "M07_battle_def",
    "M08_kaneltown",
    "M09_dungeon_iseki",
    "M10_dungeon_kousyo",
    "M11_dungeon_doukutu",
    "M12_dungeon_comical",
    "M13_book_01",
    "M14_ilmina",
    "M15_seadungeon",
    "M16_kiro",
    "M17_apricant",
    "M18_palmalla",
    "M19_field_02",
    "M20a_valktown",
    "M20b_valktown",
    "M21_valk",
    "M22_eggshelltown",
    "M23_kasarina",
    "M24_rao",
    "M25_battle_middle",
    "M26_comical2",
    "M27_dungeon_last",
    "M28_battle_boss",
    "M29_event_epilogue",
    "M30_ending_first",
    "M31_steward",
    "M32_field09",
    "M33_polkatown",
    "M34_romsite",
    "M35_master_play",
    "M36_polka_forest",
    "M37_event_comical",
    "M38_event_serious",
    "M39_event_sadly",
    "M40_event_tension",
    "M41_event_memory",
    "M42_event_alone",
    "M43_event_happy",
    "M44_baddie",
    "M45_tetunagi_field",
    "M46_tetunagi_dungeon",
    "M47_quiet_town",
    "M48_battle_wizard",
    "M49_tetunagi_town_softly",
    "M50_battle_02",
    "M51_gameover",
    "M52_suspension",
    "M53_event_festa",
    "box0_event_2nd_warp_1st",
    "box1_event_donsaku",
    "box1_event_ido_uwabami",
    "box1_event_uru_takara",
    "box2_event_polka_daichi",
    "box2_event_polka_flute",
    "box2_polkanonoroitoku",
    "box3_event_110",
    "box3_event_devil",
    "box3_event_elza_appear",
    "box3_event_elza_dooropen",
    "box3_event_fuurinmix",
    "box3_event_key_drumrool",
    "box3_event_kujira_appear",
    "box3_event_kujira_horagai",
    "box3_event_motion_enigma",
    "box3_event_romsite_appear",
    "box3_event_yumedamari_enter",
    "box3_maou_ball",
    "box4_event_alien_boss_grow",
    "box4_event_bohyo_01",
    "box4_event_bohyo_02",
    "box4_event_boxopen",
    "box4_event_capsule",
    "box4_event_effect_golem",
    "box4_event_fanfare",
    "box4_event_land_capsule_break",
    "box4_event_uru_stairs",
    "box4_land_capsule_light",
    "effect_sentinel_be_white_camera",
    "effect_sentinel_event_camera02",
    "effect_sentinel_event_camera03",
    "effect_sentinel_event_camera04",
    "j01_quest",
    "j04_fellow",
    "j07_item",
    "kk01_space_ship",
    "kk02_lab",
    "kk03_forest",
    "kk04_dark_cloud",
    "kk05_kobito_magic",
    "ma_01_jumps_to_a_hole",
    "ma_02_rainbow",
    "ma_03_enigma",
    "ma_04_continent_movement",
    "ma_05_oasis_revival",
    "ma_06_takarabako",
    "ma_07_madousi",
    "ma_08_sadra_revival",
    "ma_09_goodbye_maou",
    "ma_10_last_takarabako",
    "ma_11_ruki_siromaou",
    "ma_12_graveyard_of_wish",
    "st_sentinel_emergence",
};

// OSMillisecondsToTicks(50).
#define TICKS_50MS ((u32)((*(u32*)0x800000F8 / 4 / 1000) * 50))

static u8 sUnused[0x24];
static BgmChannel sChannels[2] __attribute__((aligned(32)));
static OSAlarm sAlarm;
static SoundGroupStack sGroups;
static SoundSlot sSlots[64];

extern "C" {
u8 lbl_804D5C58 = 1; // sound enabled
u8 lbl_804D5C59 = 1; // system sounds enabled

int lbl_804D7B60; // the last channel used
int lbl_804D7B64; // groups pushed by fn_800292FC
u8 lbl_804D7B68;  // initialized
u8 lbl_804D7B69;  // sound effects muted
u8 lbl_804D7B6A;  // all muted
int lbl_804D7B6C; // music volume (percent)
int lbl_804D7B70; // effects volume (0-127)
int lbl_804D7B74;
u8 lbl_804D7B78;
void* lbl_804D7B7C; // the group/sound id table file
u16* lbl_804D7B80;
u16* lbl_804D7B84;
u32 lbl_804D7B88; // the sample window's offset
u32 lbl_804D7B8C; // the sample file's size
int lbl_804D7B90;
int lbl_804D7B94; // how the samples are read
int lbl_804D7B98 = lbl_804D7B90; // the sample file
void* lbl_804D7B9C; // the sample window
}

static const int sGroup0[1] = {0};
static const int sGroup1[2] = {0x1B, 0x1C};

extern "C" void* fn_800287C0(u32 size) {
    return fn_800182A8(1, size);
}

extern "C" void fn_800287E8(void* p) {
    fn_80018378(p);
}

extern "C" void fn_80028808() {
    fn_800232C8();
    lbl_804D7B7C = fn_80023480(0x392C, 0);
    fn_80023A14();
    fn_80028840();
}

extern "C" void fn_80028840() {
    u16* p = (u16*)lbl_804D7B7C;
    if (*p++ != 29) {
        while (true) {}
    }
    lbl_804D7B80 = p;
    lbl_804D7B84 = p + 30;
}

extern "C" u16 fn_80028868(int group) {
    if (group < 0 || group >= 29) {
        while (true) {}
    }
    return lbl_804D7B80[group];
}

extern "C" u16 fn_8002888C(int sound) {
    if (sound < 0 || sound >= 0x21D) {
        return 0;
    }
    return lbl_804D7B84[sound];
}

extern "C" void fn_800288B4() {
    AIInit(0);
    if (lbl_804D5C58) {
        SND_HOOKS hooks = {fn_800287C0, fn_800287E8};
        sndSetHooks(&hooks);
        sndInit(0x40, 0x10, 0x30, 1, 0, 0x900000);
        sndSetSampleDataUploadCallback(fn_8002A110, 0x40000);
        lbl_804D7B88 = 0;
        switch (OSGetSoundMode()) {
        case 0:
            sndOutputMode(0);
            break;
        case 1:
        default:
            sndOutputMode(1);
            break;
        }
        lbl_804D7B6C = 80;
        lbl_804D7B70 = 101;
        lbl_804D7B74 = 0xFF;
        lbl_804D7B78 = 100;
        fn_8002BF6C();
        fn_8002BD14();
        for (int i = 0; i < 2; i++) {
            sChannels[i].mId = 0xFF;
            fn_8002A94C(&sChannels[i].mBgm, i);
        }
        lbl_804D7B60 = 0;
        sGroups.mCount = 0;
        lbl_804D7B64 = 0;
        lbl_804D7B68 = 1;
        lbl_804D7B69 = 0;
        lbl_804D7B6A = 0;
        fn_80028808();
        fn_800294E4();
        sndMasterVolume(0x7F, 50, 1, 1);
        sndVolume(0x7F, 50, 0xFF);
        sndVolume(lbl_804D7B70, 50, 0xFE);
        lbl_804D5C59 = 1;
        for (int i = 0; i < 64; i++) {
            fn_80028B70(&sSlots[i]);
        }
        OSCreateAlarm(&sAlarm);
        OSSetPeriodicAlarm(&sAlarm, OSGetTime() + TICKS_50MS, TICKS_50MS, fn_80028BB8);
    }
}

extern "C" void fn_80028AA8() {
    if (lbl_804D7B68) {
        OSCancelAlarm(&sAlarm);
        fn_80029764();
        int* state;
        BgmChannel* c;
        int i;
        for (i = 0; i < 2; i++) {
            c = &sChannels[i];
            state = &c->mBgm.mState;
            while (*state != 0) {
                if (fn_80023DD4()) {
                    break;
                }
                OSYieldThread();
            }
            fn_8002A9C8(&c->mBgm);
            c->mId = 0xFF;
        }
        fn_8002C020();
        while (sGroups.mCount > 0) {
            fn_800291DC();
        }
        sndQuit();
        lbl_804D7B68 = 0;
    }
}

extern "C" void fn_80028B70(SoundSlot* s) {
    s->mSound = -1;
    s->mVoice = -1;
    s->mVolume = 0;
    s->mFade = 0;
    s->mTween.Set(0);
}

extern "C" void fn_80028B98() {
    fn_80029C20();
}

extern "C" void fn_80028BB8(OSAlarm* alarm, void* context) {
    for (int i = 0; i < 2; i++) {
        fn_8002ABD0(&sChannels[i].mBgm);
    }
    for (int i = 0; i < 64; i++) {
        SoundSlot* s = &sSlots[i];
        if (s->mSound == -1 || s->mVoice == -1 || s->mDelay <= 0 || s->mFade <= 0) {
            continue;
        }
        if (s->mTween.mLeft == 0) {
            s->mFade = 0;
            s32 v = s->mTween.mValue;
            s->mVolume = v;
            if (v == 0) {
                sndFXKeyOff(s->mVoice);
                s->mSound = -1;
                s->mVoice = -1;
            }
        } else {
            fn_8002CA8C(&s->mTween);
            sndFXCtrl(s->mVoice, 7, s->mTween.mValue);
        }
    }
}

extern "C" int fn_80028CC0(int group) {
    if (group >= 29) {
        while (true) {}
    }
    return sGroupIds[group];
}

extern "C" void fn_80028CE0(int volume) {
    if (volume < 0 || volume > 100) {
        while (true) {}
    }
    lbl_804D7B6C = volume;
    BgmChannel* c;
    for (int i = 0; i < 2; i++) {
        c = &sChannels[i];
        if (c->mId != 0xFF) {
            fn_8002AAF4(&c->mBgm, fn_80028D6C(c->mId, c->mVolume), 20);
        }
    }
}

extern "C" u8 fn_80028D6C(int id, int volume) {
    if (id >= 120) {
        return 0;
    }
    int v = volume * sBgmVolumes[id] / 100;
    v = v * lbl_804D7B6C / 100;
    if (v > 0x7F) {
        v = 0x7F;
    }
    return v;
}

extern "C" void fn_80028DB4(int volume) {
    if (volume < 0 || volume > 100) {
        while (true) {}
    }
    lbl_804D7B70 = volume * 0x7F / 100;
    sndVolume(lbl_804D7B70, 20, 0xFE);
}

extern "C" u8 fn_80028E04(int volume) {
    return volume * lbl_804D7B70 / 100;
}

extern "C" const char* fn_80028E1C(int id) {
    if (id < 0 || id >= 120) {
        return 0;
    }
    return sBgmNames[id];
}

extern "C" void fn_80028E48(int id, int slot) {
    if (id == 0xFF) {
        return;
    }
    if (slot < 0 || slot >= 4) {
        while (true) {}
    }
    char buf[2][0x40];
    fn_8002A8CC(fn_80028E1C(id), buf[0], buf[1]);
    fn_8002C168(buf[0], slot * 2);
    fn_8002C168(buf[1], slot * 2 + 1);
}

extern "C" u8 fn_80028EC4(int group) {
    int count = sGroups.mCount;
    for (int i = 0; i < count; i++) {
        SoundGroup g = fn_8002A274(&sGroups, i);
        if (g.mId == group) {
            return 1;
        }
    }
    return 0;
}

extern "C" void fn_80028F58(int group, int mode) {
    if (!lbl_804D7B68) {
        return;
    }
    if (fn_80028EC4(group)) {
        return;
    }
    switch (mode) {
    case 1:
        lbl_804D7B9C = fn_800182A8(3, 0x40000);
        break;
    case 0:
    case 2:
        lbl_804D7B9C = fn_800182A8(4, 0x40000);
        break;
    default:
        while (true) {}
    }
    void* pool;
    void* sdir;
    void* project;
    int file = fn_80028CC0(group);
    u16 gid = fn_80028868(group);
    SoundGroup g;
    g.mId = group;
    fn_800232C8();
    g.mPool = fn_80023480(file, 0);
    g.mProject = fn_80023480(file + 1, 0);
    g.mSampleDir = fn_80023480(file + 2, 0);
    u32 total = lbl_804D7B8C = fn_80023394(file + 3);
    u32 size = total < 0x40000 ? total : 0x40000;
    switch (mode) {
    case 1:
        fn_8002350C(file + 3, 0, lbl_804D7B9C, size, 0);
        break;
    case 0:
    case 2:
        fn_800235D0(file + 3, 0, lbl_804D7B9C, size, 0);
        break;
    default:
        while (true) {}
    }
    pool = g.mPool;
    if (!pool || !(project = g.mProject) || !(sdir = g.mSampleDir)) {
        fn_80023A14();
        if (g.mSampleDir) {
            fn_80018378(g.mSampleDir);
        }
        if (g.mProject) {
            fn_80018378(g.mProject);
        }
        if (pool) {
            fn_80018378(pool);
        }
        fn_80018378(lbl_804D7B9C);
        return;
    }
    fn_80023A8C();
    lbl_804D7B94 = mode;
    lbl_804D7B98 = file + 3;
    lbl_804D7B88 = 0;
    bool ok = sndPushGroup(project, gid, 0, sdir, pool);
    lbl_804D7B98 = lbl_804D7B90;
    if (lbl_804D7B9C) {
        fn_80018378(lbl_804D7B9C);
        lbl_804D7B9C = 0;
    }
    sGroups.Push(g);
    if (!ok) {
        while (true) {}
    }
}

extern "C" void fn_800291DC() {
    if (!lbl_804D7B68) {
        return;
    }
    if (sGroups.mCount < 1) {
        return;
    }
    SoundGroup g = sGroups.Pop();
    sndPopGroup();
    fn_80018378(g.mSampleDir);
    fn_80018378(g.mPool);
    fn_80018378(g.mProject);
    if (lbl_804D7B64 > 0) {
        lbl_804D7B64--;
    }
}

extern "C" void fn_80029294(int group) {
    SoundGroup g = fn_8002A228(&sGroups, 0);
    if (g.mId == group) {
        fn_800291DC();
    }
}

extern "C" void fn_800292FC(int count, const int* groups) {
    int depth = lbl_804D7B64;
    int i = 0;
    int k = depth - 1;
    while (depth > 0 && count > 0) {
        if (groups[i] != fn_8002A228(&sGroups, k).mId) {
            break;
        }
        depth--;
        count--;
        i++;
        k--;
    }
    while (depth-- > 0) {
        fn_800291DC();
    }
    while (count-- > 0) {
        int g = groups[i++];
        if (g < 0 || g >= 29) {
            while (true) {}
        }
        if (!fn_80028EC4(g)) {
            fn_80028F58(g, 2);
            lbl_804D7B64++;
        }
    }
}

extern "C" void fn_80029400() {
    while (lbl_804D7B64 > 0) {
        fn_800291DC();
    }
}

extern "C" void fn_80029430(int count, const int* groups, int mode) {
    for (int i = 0; i < count; i++) {
        fn_80028F58(groups[i], mode);
    }
}

extern "C" void fn_80029490(int count, const int* groups) {
    for (int i = count - 1; i >= 0; i--) {
        fn_80029294(groups[i]);
    }
}

extern "C" void fn_800294E4() {
    fn_80029430(1, sGroup0, 0);
}

extern "C" void fn_80029510() {
    fn_80029430(2, sGroup1, 1);
}

extern "C" void fn_8002953C() {
    fn_80029490(2, sGroup1);
}

extern "C" void fn_80029564() {
    fn_80029430(6, sStageGroups, 2);
}

extern "C" void fn_80029594() {
    fn_80029490(6, sStageGroups);
}

extern "C" void fn_800295C0(u8 mute) {
    lbl_804D7B69 = mute;
    if (mute) {
        fn_80029DE0();
    }
}

extern "C" void fn_800295EC(int id, u8 volume, u8 force) {
    if (!lbl_804D7B68) {
        return;
    }
    if (lbl_804D7B69 && !force) {
        return;
    }
    int ch = fn_80029ED0(id);
    if (ch >= 0) {
        fn_8002AA4C(&sChannels[ch].mBgm, fn_80028D6C(id, volume));
        lbl_804D7B60 = ch;
        sChannels[ch].mVolume = volume;
    } else {
        ch = fn_80029F28();
        fn_8002AA00(&sChannels[ch].mBgm, fn_80028E1C(id), fn_80028D6C(id, volume));
        sChannels[ch].mId = id;
        lbl_804D7B60 = ch;
        sChannels[ch].mVolume = volume;
    }
}

extern "C" void fn_800296E8(int id) {
    if (!lbl_804D7B68) {
        return;
    }
    int ch;
    while ((ch = fn_80029ED0(id)) >= 0) {
        fn_8002AA24(&sChannels[ch].mBgm);
        sChannels[ch].mVolume = 0;
        sChannels[ch].mId = 0xFF;
    }
}

extern "C" void fn_80029764() {
    if (lbl_804D7B68) {
        for (int i = 0; i < 2; i++) {
            fn_8002AA24(&sChannels[i].mBgm);
            sChannels[i].mVolume = 0;
            sChannels[i].mId = 0xFF;
        }
    }
}

extern "C" void fn_800297D8(int id, u8 volume, int fade) {
    if (!lbl_804D7B68) {
        return;
    }
    int ch = fn_80029ED0(id);
    if (ch >= 0) {
        fn_8002AAF4(&sChannels[ch].mBgm, fn_80028D6C(id, volume), fade);
        lbl_804D7B60 = ch;
        sChannels[ch].mVolume = volume;
    }
}

extern "C" void fn_80029868(int id, u8 volume, int fade, u8 force) {
    if (lbl_804D7B69 && !force) {
        return;
    }
    if (fade <= 0) {
        fn_800295EC(id, volume, force);
        return;
    }
    if (!lbl_804D7B68) {
        return;
    }
    int ch = fn_80029ED0(id);
    if (ch >= 0) {
        sChannels[ch].mVolume = volume;
        fn_8002AAF4(&sChannels[ch].mBgm, fn_80028D6C(id, volume), fade);
        lbl_804D7B60 = ch;
    } else {
        ch = fn_80029F28();
        fn_8002AB70(&sChannels[ch].mBgm, fn_80028E1C(id), fn_80028D6C(id, volume), fade);
        sChannels[ch].mId = id;
        lbl_804D7B60 = ch;
        sChannels[ch].mVolume = volume;
    }
}

extern "C" void fn_8002998C(int id, int fade) {
    if (!lbl_804D7B68) {
        return;
    }
    int ch = fn_80029ED0(id);
    if (ch >= 0) {
        fn_8002AB90(&sChannels[ch].mBgm, fade);
        sChannels[ch].mVolume = 0;
    }
}

extern "C" void fn_80029A04(int fade) {
    if (lbl_804D7B68) {
        for (int i = 0; i < 2; i++) {
            fn_8002AB90(&sChannels[i].mBgm, fade);
            sChannels[i].mVolume = 0;
        }
    }
}

extern "C" SoundSlot* fn_80029A78(int sound, u8 volume, u8 pan, int delay, int fade, s8 force) {
    bool exact = sound == 19;
    SoundSlot* free = 0;
    for (int i = 0; i < 64; i++) {
        SoundSlot* s = &sSlots[i];
        if (s->mSound == -1) {
            if (!free) {
                free = s;
            }
            continue;
        }
        if (s->mSound != sound) {
            continue;
        }
        int d = delay + s->mDelay;
        if (exact) {
            if (d != 0) {
                continue;
            }
        } else if (d < -1 || d > 1) {
            continue;
        }
        if (fade != s->mFade) {
            continue;
        }
        if (s->mVolume >= volume) {
            return 0;
        }
        if (s->mDelay > 0) {
            continue;
        }
        s->mVolume = volume;
        s->mPan = pan;
        s->mFade = fade;
        s->mForce = force;
        return s;
    }
    if (!free) {
        return 0;
    }
    free->mSound = sound;
    free->mVolume = volume;
    free->mPan = pan;
    free->mForce = force;
    free->mFade = fade;
    free->mDelay = -delay;
    return free;
}

extern "C" int fn_80029B98(int sound, u8 volume, u8 pan, u8 force) {
    if (!lbl_804D7B68) {
        return -1;
    }
    if (lbl_804D7B69 && !force) {
        return -1;
    }
    if (!volume) {
        return -1;
    }
    return sndFXStartEx(fn_8002888C(sound), volume, pan, 0);
}

extern "C" void fn_80029C20() {
    fn_8001B364();
    for (int i = 0; i < 64; i++) {
        SoundSlot* s = &sSlots[i];
        if (s->mSound == -1) {
            continue;
        }
        if (s->mDelay++ == 0) {
            u32 voice;
            if (s->mFade > 0) {
                voice = fn_80029F90(s);
            } else {
                voice = fn_80029B98(s->mSound, s->mVolume, s->mPan, s->mForce != 0);
            }
            s->mVoice = voice;
            if (voice == -1) {
                s->mSound = -1;
            }
        } else if (s->mDelay > 2) {
            if (sndFXCheck(s->mVoice) == -1) {
                fn_80028B70(s);
            }
        }
    }
    fn_8001B3A4();
}

extern "C" void fn_80029D18(int sound) {
    if (lbl_804D5C59) {
        fn_80029B98(sound, 100, 64, 1);
    }
}

extern "C" void fn_80029D50(int sound) {
    if (!lbl_804D7B68) {
        return;
    }
    if (sound == -1) {
        return;
    }
    for (int i = 0; i < 64; i++) {
        SoundSlot* s = &sSlots[i];
        if (s->mSound == sound) {
            if (s->mDelay > 0 && s->mVoice != -1) {
                sndFXKeyOff(s->mVoice);
            }
            fn_80028B70(s);
            return;
        }
    }
}

extern "C" void fn_80029DE0() {
    if (lbl_804D7B68) {
        for (int i = 0; i < 64; i++) {
            SoundSlot* s = &sSlots[i];
            if (s->mSound != -1 && s->mDelay > 0 && s->mVoice != -1) {
                sndFXKeyOff(s->mVoice);
            }
            fn_80028B70(s);
        }
    }
}

extern "C" void fn_80029E70(u8 mute) {
    if (!lbl_804D7B68) {
        return;
    }
    lbl_804D7B6A = mute;
    if (mute) {
        sndMasterVolume(0, 20, 1, 1);
    } else {
        sndMasterVolume(0x7F, 100, 1, 1);
    }
}

extern "C" int fn_80029ED0(int id) {
    BgmChannel* c;
    for (int i = 0; i < 2; i++) {
        c = &sChannels[i];
        if (id == c->mId) {
            if (c->mBgm.mState != 0) {
                return i;
            }
            c->mId = 0xFF;
        }
    }
    return -1;
}

extern "C" int fn_80029F28() {
    for (int i = 0; i < 2; i++) {
        BgmChannel* c = &sChannels[i];
        if (c->mId == 0xFF) {
            return i;
        }
        if (c->mBgm.mState == 0) {
            c->mId = 0xFF;
            return i;
        }
    }
    return (lbl_804D7B60 + 1) % 2;
}

extern "C" int fn_80029F90(SoundSlot* s) {
    if (s->mSound == -1) {
        return -1;
    }
    u32 voice = fn_80029B98(s->mSound, 0x7F, s->mPan, s->mForce != 0);
    s->mVoice = voice;
    if (voice == -1) {
        return -1;
    }
    sndFXCtrl(voice, 7, 0);
    s->mTween.Set(0);
    fn_8002CA60(&s->mTween, fn_80028E04(s->mVolume), s->mFade);
    return voice;
}

extern "C" void fn_8002A048(int sound, u8 volume, int fade) {
    for (int i = 0; i < 64; i++) {
        SoundSlot* s = &sSlots[i];
        if (s->mSound == sound) {
            s->mFade = fade;
            s->mTween.Set(fn_80028E04(s->mVolume));
            fn_8002CA60(&s->mTween, fn_80028E04(volume), fade);
        }
    }
}

extern "C" void fn_8002A0E8(int sound, int fade) {
    fn_8002A048(sound, 0, fade);
}

// Streams the sample data through the 256 KiB window as MusyX uploads it.
extern "C" void* fn_8002A110(u32 offset, u32 bytes) {
    u32 end = lbl_804D7B88 + 0x40000;
    if (offset + bytes > end && end < lbl_804D7B8C) {
        u32 kept = end - offset;
        memcpy(lbl_804D7B9C, (u8*)lbl_804D7B9C + 0x40000 - kept, kept);
        DCStoreRange(lbl_804D7B9C, kept);
        u32 pos = offset + kept;
        u32 size = 0x40000 - kept;
        lbl_804D7B88 = offset;
        if (pos + size > lbl_804D7B8C) {
            size = lbl_804D7B8C - pos;
        }
        fn_800232C8();
        u8* dst = (u8*)lbl_804D7B9C + kept;
        switch (lbl_804D7B94) {
        case 1:
            fn_8002350C(lbl_804D7B98, 0, dst, size, pos);
            break;
        case 0:
        case 2:
            fn_800235D0(lbl_804D7B98, 0, dst, size, pos);
            break;
        default:
            while (true) {}
        }
        fn_80023A14();
        return lbl_804D7B9C;
    }
    return (u8*)lbl_804D7B9C + offset - lbl_804D7B88;
}

// The group i places below the top.
extern "C" SoundGroup fn_8002A228(SoundGroupStack* st, int i) {
    if (i < 0) {
        while (true) {}
    }
    if (i >= st->mCount) {
        while (true) {}
    }
    return st->mGroups[st->mCount - i - 1];
}

extern "C" SoundGroup fn_8002A274(SoundGroupStack* st, int i) {
    if (i < 0) {
        while (true) {}
    }
    if (i >= st->mCount) {
        while (true) {}
    }
    return st->mGroups[i];
}
