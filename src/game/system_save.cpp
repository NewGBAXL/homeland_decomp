// main.dol 0x80005D38-0x8000713C: the system save data: the player's name,
// options, money, the current world, the game and server settings, the
// stat log, the network settings, play time and the flag sets of unlocked
// figures and accessories, with their memory card save and load. Everything
// is global (the REL code reads it all), so the address names are kept.
#include "game/main/mpsStream.h"

// The memory card's write cursor (msg_writer.cpp; ManualMsgSender.h has the
// full class). The copy constructor is user-declared: an implicit one would
// move its callers to the end of the file.
class MsgWriter {
public:
    MsgWriter(const MsgWriter& o) : mBegin(o.mBegin), mCur(o.mCur), mEnd(o.mEnd) {}
    ~MsgWriter();

    /* 0x0 */ u8* mBegin;
    /* 0x4 */ u8* mCur;
    /* 0x8 */ u8* mEnd;
};

typedef void (*CardCallback)(int result);

int GetModeIndex(); // mode_loop.cpp

extern "C" {
void* memset(void* dst, int c, unsigned long n);
char* strcpy(char* dst, const char* src);
s32 EXIGetType(s32 chan, u32 dev, u32* type);
void fn_8001C0D4();
void fn_8001C70C(mpsStream* s); // KtieEditor data
void fn_8001C750(mpsStream* s);
u32 fn_8001AC88(void* rng);
s8 fn_800214EC();
void fn_80028354();
void fn_8002836C(char* name);
// Reads size raw bytes (MemReader.cpp).
void fn_8001878C(mpsStream* s, void* out, u32 size);
void fn_800187B8(mpsStream* s, void* out, u32 size);
// Memory card front end (memory_card.cpp).
MsgWriter fn_80025028(const char* title, const char* name);
void fn_80025064(const char* name, void (*cb)(int));
MsgWriter fn_800250F0(const char* title, const char* name);
void fn_800251F4(const char* name, void (*cb)(int));
void fn_80025260(const char* name, int slot, void (*cb)(int, mpsStream*));
void fn_80025450(void (*cb)(int, int));
// Save data chunks (memory_card_driver.cpp).
void fn_80026330(mpsStream* s, const char* name);
void fn_80026350(mpsStream* s);
void fn_80026390(mpsStream* s, const char* name);
u8 fn_800263B0(mpsStream* s);

extern const char lbl_800F4360[]; // the save file's title
extern u8 lbl_801ACAA4[];         // the game's random generator
extern s8 lbl_804D79DC;           // memory card busy
}

// A world entry (world_entry.cpp).
class WorldEntry {
public:
    WorldEntry() { Clear(); }
    void Clear() {
        mName[0] = 0;
        m10 = -1;
        mOwner[0] = 0;
        m24 = 0;
        m2C = 0;
        m2E = 0xFF;
        m2F = 0;
    }
    void Write(mpsStream* stream);
    void Read(mpsStream* stream);

    /* 0x00 */ char mName[0x10];
    /* 0x10 */ s32 m10;
    /* 0x14 */ char mOwner[0x10];
    /* 0x24 */ u32 m24;
    /* 0x28 */ u8 _28[4];
    /* 0x2C */ u16 m2C;
    /* 0x2E */ u8 m2E;
    /* 0x2F */ s8 m2F;
};

// A pending master-server request (ms_pending_request.cpp).
struct PendingRequest;
extern "C" {
void fn_80007390(PendingRequest* p, WorldEntry* src);
void fn_800073A4(PendingRequest* p);
void fn_800073B8(PendingRequest* p, mpsStream* stream);
void fn_80007408(PendingRequest* p, mpsStream* stream);
}
struct PendingRequest {
    PendingRequest() { fn_800073A4(this); }

    /* 0x0 */ s32 mId;
    /* 0x4 */ u16 mValue;
};

// settings_block.cpp.
class GameSettings {
public:
    GameSettings();
    void Clear();
    void Write(mpsStream* stream);
    void Read(mpsStream* stream);

    /* 0x00 */ u8 mBlock[0x80];
    /* 0x80 */ s8 m80;
    /* 0x81 */ s8 m81;
};

// stat_log.cpp.
class StatLog {
public:
    StatLog();
    void Write(mpsStream* stream);
    void Read(mpsStream* stream);

    /* 0x000 */ u8 _000[0x124];
};
extern "C" void fn_8000777C(StatLog* log); // clear

// random_id.cpp.
class GameId {
public:
    GameId() { Clear(); }
    void Clear();
    void Generate();
    void ClearCount();
    void Write(mpsStream* stream);
    void Read(mpsStream* stream);

    /* 0x0 */ u32 mId;
    /* 0x4 */ u32 mCount;
};

// net_settings.cpp.
class NetSettings {
public:
    NetSettings();
    void Clear();
    void Load(int a);

    /* 0x000 */ u8 _000[0x428];
};

// play_time.cpp.
class PlayTime {
public:
    PlayTime();
    void Reset();
    void Read(mpsStream* stream);
    void Write(mpsStream* stream);

    /* 0x00 */ u8 _00[0x18];
};

// Unknown (0x28 bytes, saved as a block).
struct SaveBlock28 {
    void Reset() {
        m00 = 0;
        m04 = 0;
        m08 = 0;
        m0C = 0;
        m10 = 0;
        m14 = fn_800214EC();
        m18 = 0;
        m1A = 0;
    }

    /* 0x00 */ u32 m00;
    /* 0x04 */ u32 m04;
    /* 0x08 */ u32 m08;
    /* 0x0C */ u32 m0C;
    /* 0x10 */ u32 m10;
    /* 0x14 */ int m14;
    /* 0x18 */ u16 m18;
    /* 0x1A */ u8 m1A;
    /* 0x1B */ u8 _1B[0x28 - 0x1B];
};

// Sets of flags (a template would move every function using them to the
// end of the file).
#define FLAG_SET(Name, N)                                                     \
    struct Name {                                                             \
        Name() { Clear(); }                                                   \
        void Clear() {                                                        \
            for (int i = sizeof(mBits) - 1; i >= 0; i--) {                    \
                mBits[i] = 0;                                                 \
            }                                                                 \
        }                                                                     \
        int Test(u32 i) {                                                     \
            if (i >= N) {                                                     \
                while (true) {}                                               \
            }                                                                 \
            return ((1 << (i & 7)) & mBits[i >> 3]) ? 1 : 0;                  \
        }                                                                     \
        void Set(u32 i) {                                                     \
            if (i >= N) {                                                     \
                while (true) {}                                               \
            }                                                                 \
            mBits[i >> 3] |= 1 << (i & 7);                                    \
        }                                                                     \
                                                                              \
        s8 mBits[(N + 7) / 8];                                                \
    };

FLAG_SET(FlagSet15, 15)
FLAG_SET(FlagSet24, 24)
FLAG_SET(FlagSet60, 60)

static u8 sUnused[0x24];

extern "C" {
u16 lbl_804D6DA0;
// Offline; volatile: every read reloads it (fn_80006BE8, and
// FrameSystemMessage::Draw in FrameSystemMessage.cpp).
volatile int lbl_804D6DA4;
u8 lbl_804D6DA8;
u8 lbl_804D6DA9;
int lbl_804D6DAC;
int lbl_804D6DB0; // money
int lbl_804D6DB4; // most money held
int lbl_804D6DB8;
int lbl_804D6DBC; // the saved account ID
u32 lbl_804D6DC0;
WorldEntry lbl_8017C660;
PendingRequest lbl_804D6DC4;
u8 lbl_804D6DCC; // direct IP mode
GameSettings lbl_8017C690;
StatLog lbl_8017C714;
GameId lbl_804D6DD0;
int lbl_804D6DD8;
int lbl_8017C838[4];
NetSettings lbl_8017C848;
PlayTime lbl_8017CC70;
SaveBlock28 lbl_8017CC88;
char lbl_8017CCB0[0x20]; // the save file name
char lbl_8017CCD0[0x10]; // the player's name
u8 lbl_8017CCE0[0x10];
FlagSet24 lbl_804D6DDC;
FlagSet60 lbl_804D6DE0;
FlagSet60 lbl_804D6DE8;
FlagSet15 lbl_804D6DF0;
FlagSet15 lbl_804D6DF4;
s8 lbl_804D6DF6;
s8 lbl_804D6DF7;
u8 lbl_804D6DF8;
u8 lbl_804D6DF9;
u8 lbl_804D6DFA;
s8 lbl_804D6DFB;
u8 lbl_804D6DFC;
s8 lbl_804D6DFD;
s8 lbl_804D6DFE;
s8 lbl_804D6DFF;
u8 lbl_804D6E00;
u8 lbl_804D6E01;
u8 lbl_804D6E02;
CardCallback lbl_804D6E04;

void fn_80005D38();
void fn_80005D5C();
void fn_80005F60();
void fn_80005F84();
void fn_80005F90();
s32 fn_80005F9C();
void fn_80005FE0(int direct);
void fn_80006060();
void fn_800060D8(int a, int b, int c, int d, int e);
void fn_800061A4(const char* name, CardCallback cb);
void fn_8000626C(int result);
void fn_800062A4(CardCallback cb);
void fn_800062F0(int result, mpsStream* s);
void fn_80006350(CardCallback cb);
void fn_80006418(int result);
void fn_80006450(mpsStream* s);
u8 fn_80006728(mpsStream* s);
void fn_80006A3C(int money);
void fn_80006A80(int delta);
void fn_80006AC8(int delta);
void fn_80006AFC(const char* name);
void fn_80006B28(const char* name);
WorldEntry* fn_80006B54();
void fn_80006B9C(const char* name);
int fn_80006BD0();
void fn_80006BE8();
void fn_80006C14();
int fn_80006C40(u32 i);
void fn_80006C78(u32 i);
int fn_80006CA8(u32 i);
void fn_80006CE0(int i);
int fn_80006D30(u32 i);
void fn_80006D68(u32 i);
int fn_80006D98(u32 i);
void fn_80006DD0(int i);
int fn_80006E08(u32 i);
void fn_80006E40(u32 i);
int fn_80006E70();
void fn_80006EC4(CardCallback cb);
void fn_80006EFC(int result, int a);
}

static inline int IsDirectIPMode() {
    return lbl_804D6DCC;
}

static inline void ClearWorld() {
    lbl_8017C660.Clear();
    fn_800073A4(&lbl_804D6DC4);
    lbl_8017C690.Clear();
    fn_8000777C(&lbl_8017C714);
}

extern "C" void fn_80005D38() {
    fn_80005D5C();
    fn_80028354();
}

extern "C" void fn_80005D5C() {
    lbl_8017CCB0[0] = 0;
    lbl_8017CCD0[0] = 0;
    lbl_804D6DF6 = 0;
    lbl_804D6DA0 = 0;
    lbl_804D6DA4 = 1;
    lbl_804D6DA8 = 0;
    lbl_804D6DA9 = 0;
    lbl_804D6DAC = 0xFF;
    lbl_804D6DF7 = 0;
    lbl_804D6DF8 = 0;
    lbl_804D6DF9 = 0;
    lbl_804D6E04 = 0;
    lbl_804D6DB0 = 0;
    lbl_804D6DB4 = 0;
    lbl_804D6DB8 = 0;
    lbl_804D6DBC = -1;
    memset(lbl_8017CCE0, 0, sizeof(lbl_8017CCE0));
    lbl_804D6DC0 = 0;
    ClearWorld();
    lbl_804D6DFA = 0xFF;
    lbl_804D6DCC = 0;
    lbl_804D6DD0.ClearCount();
    lbl_804D6DF0.Clear();
    fn_80006C14();
    lbl_804D6DE0.Clear();
    lbl_804D6DE8.Clear();
    lbl_804D6DF4.Clear();
    lbl_804D6DDC.Clear();
    lbl_8017C848.Clear();
    lbl_804D6DFE = 1;
    lbl_804D6DFF = 0;
    lbl_804D6E00 = 80;
    lbl_804D6E01 = 80;
    lbl_804D6E02 = 0;
    lbl_804D6DFB = 1;
    lbl_804D6DFC = 80;
    lbl_804D6DFD = 1;
    lbl_8017CC70.Reset();
    lbl_8017CC88.Reset();
}

extern "C" void fn_80005F60() {
    fn_80005D5C();
    fn_8001C0D4();
}

extern "C" void fn_80005F84() {
    lbl_804D6DA4 = 1;
}

extern "C" void fn_80005F90() {
    lbl_804D6DA4 = 0;
}

extern "C" s32 fn_80005F9C() {
    if (GetModeIndex() == 1) {
        return 0;
    }
    return !IsDirectIPMode() ? lbl_804D6DBC : lbl_804D6DD0.mId;
}

extern "C" void fn_80005FE0(int direct) {
    if (lbl_804D6DCC != direct) {
        lbl_804D6DCC = direct;
        ClearWorld();
    }
}

extern "C" void fn_80006060() {
    if (!lbl_8017C660.mName[0]) {
        while (true) {}
    }
    if (IsDirectIPMode() == 0) {
        fn_80007390(&lbl_804D6DC4, &lbl_8017C660);
    }
    lbl_8017C660.Clear();
}

extern "C" void fn_800060D8(int a, int b, int c, int d, int e) {
    if (!(a == 1 || a == 2)) {
        while (true) {}
    }
    if (b == 0 || b == 14) {
        lbl_804D6DF8 = 100;
    }
    fn_80006A80(c);
    if (a == 1) {
        lbl_804D6DA9 = 0;
        lbl_804D6DAC = 0xFF;
    } else {
        lbl_8017C660.Clear();
        fn_800073A4(&lbl_804D6DC4);
    }
    fn_80006DD0(d);
    fn_80006CE0(e);
}

extern "C" void fn_800061A4(const char* name, CardCallback cb) {
    MsgWriter w = fn_80025028(lbl_800F4360, lbl_8017CCD0);
    fn_80006450((mpsStream*)&w);
    fn_80025064(name, fn_8000626C);
    lbl_804D6E04 = cb;
    lbl_804D79DC = 1;
    lbl_804D6DC0 = fn_8001AC88(lbl_801ACAA4);
    lbl_804D6DD0.Generate();
    lbl_8017CC70.Reset();
}

extern "C" void fn_8000626C(int result) {
    if (lbl_804D6E04) {
        lbl_804D6E04(result);
        lbl_804D6E04 = 0;
    }
}

extern "C" void fn_800062A4(CardCallback cb) {
    fn_80025260(lbl_8017CCB0, 0, fn_800062F0);
    lbl_804D6E04 = cb;
    lbl_804D79DC = 1;
}

extern "C" void fn_800062F0(int result, mpsStream* s) {
    if (result == 0 && !fn_80006728(s)) {
        result = -0x7F;
    }
    if (lbl_804D6E04) {
        lbl_804D6E04(result);
        lbl_804D6E04 = 0;
    }
}

extern "C" void fn_80006350(CardCallback cb) {
    if (lbl_8017C660.mName[0] && lbl_8017C660.m2F) {
        while (true) {}
    }
    MsgWriter w = fn_800250F0(lbl_800F4360, lbl_8017CCD0);
    fn_80006450((mpsStream*)&w);
    if (cb) {
        lbl_804D79DC = 1;
    }
    fn_800251F4(lbl_8017CCB0, fn_80006418);
    lbl_804D6E04 = cb;
}

extern "C" void fn_80006418(int result) {
    if (lbl_804D6E04) {
        lbl_804D6E04(result);
        lbl_804D6E04 = 0;
    }
}

extern "C" void fn_80006450(mpsStream* s) {
    fn_8002836C(lbl_8017CCD0);
    fn_80026330(s, "System");
    s->WriteData(lbl_8017CCD0, 13);
    s->WriteS8(lbl_804D6DF6);
    s->WriteS16(lbl_804D6DA0);
    s->WriteU8(lbl_804D6DA4);
    s->WriteS8(lbl_804D6DA8);
    s->WriteS8(lbl_804D6DA9);
    s->WriteU8(lbl_804D6DAC);
    s->WriteS8(lbl_804D6DF7);
    s->WriteU8(lbl_804D6DF8);
    s->WriteU8(lbl_804D6DF9);
    s->WriteU32(lbl_804D6DB0);
    s->WriteU32(lbl_804D6DB4);
    s->WriteU32(lbl_804D6DB8);
    s->WriteU32(lbl_804D6DBC);
    s->WriteData(lbl_8017CCE0, 0x10);
    s->WriteU32(lbl_804D6DC0);
    s->WriteData(&lbl_8017CC88, sizeof(lbl_8017CC88));
    fn_80026350(s);
    fn_80026330(s, "ClientPlay");
    lbl_8017C660.Write(s);
    fn_800073B8(&lbl_804D6DC4, s);
    fn_80026350(s);
    fn_80026330(s, "ServerPlay");
    lbl_8017C690.Write(s);
    lbl_8017C714.Write(s);
    s->WriteU8(lbl_804D6DFA);
    fn_80026350(s);
    fn_80026330(s, "OnlineConnect");
    s->WriteU8(lbl_804D6DCC);
    lbl_804D6DD0.Write(s);
    fn_80026350(s);
    fn_80026330(s, "KtieEditor");
    fn_8001C750(s);
    fn_80026350(s);
    fn_80026330(s, "FiguresAccessories");
    s->WriteData(&lbl_804D6DF0, sizeof(lbl_804D6DF0));
    s->WriteData(&lbl_804D6DE0, sizeof(lbl_804D6DE0));
    s->WriteData(&lbl_804D6DF4, sizeof(lbl_804D6DF4));
    s->WriteData(&lbl_804D6DE8, sizeof(lbl_804D6DE8));
    s->WriteData(&lbl_804D6DDC, sizeof(lbl_804D6DDC));
    fn_80026350(s);
    fn_80026330(s, "Config");
    s->WriteS8(lbl_804D6DFE);
    s->WriteS8(lbl_804D6DFF);
    s->WriteU8(lbl_804D6E00);
    s->WriteU8(lbl_804D6E01);
    s->WriteU8(lbl_804D6E02);
    s->WriteS8(lbl_804D6DFB);
    s->WriteU8(lbl_804D6DFC);
    s->WriteS8(lbl_804D6DFD);
    lbl_8017CC70.Write(s);
    fn_80026350(s);
}

extern "C" u8 fn_80006728(mpsStream* s) {
    fn_80026390(s, "System");
    fn_8001878C(s, lbl_8017CCD0, 13);
    s->ReadS8(&lbl_804D6DF6);
    s->ReadU16(&lbl_804D6DA0);
    u8 offline;
    s->ReadU8(&offline);
    lbl_804D6DA4 = offline;
    s->ReadS8((s8*)&lbl_804D6DA8);
    s->ReadS8((s8*)&lbl_804D6DA9);
    u8 v;
    s->ReadU8(&v);
    lbl_804D6DAC = v;
    s->ReadS8(&lbl_804D6DF7);
    s->ReadU8(&lbl_804D6DF8);
    s->ReadU8(&lbl_804D6DF9);
    s->ReadU32((u32*)&lbl_804D6DB0);
    s->ReadU32((u32*)&lbl_804D6DB4);
    s->ReadU32((u32*)&lbl_804D6DB8);
    s->ReadU32((u32*)&lbl_804D6DBC);
    fn_800187B8(s, lbl_8017CCE0, 0x10);
    s->ReadU32(&lbl_804D6DC0);
    fn_8001878C(s, &lbl_8017CC88, sizeof(lbl_8017CC88));
    if (!fn_800263B0(s)) {
        return 0;
    }
    fn_80026390(s, "ClientPlay");
    lbl_8017C660.Read(s);
    fn_80007408(&lbl_804D6DC4, s);
    fn_800263B0(s);
    fn_80026390(s, "ServerPlay");
    lbl_8017C690.Read(s);
    lbl_8017C714.Read(s);
    s->ReadU8(&lbl_804D6DFA);
    fn_800263B0(s);
    fn_80026390(s, "OnlineConnect");
    s->ReadU8(&lbl_804D6DCC);
    lbl_804D6DD0.Read(s);
    fn_800263B0(s);
    fn_80026390(s, "KtieEditor");
    fn_8001C70C(s);
    if (!fn_800263B0(s)) {
        return 0;
    }
    fn_80026390(s, "FiguresAccessories");
    fn_8001878C(s, &lbl_804D6DF0, sizeof(lbl_804D6DF0));
    fn_8001878C(s, &lbl_804D6DE0, sizeof(lbl_804D6DE0));
    fn_8001878C(s, &lbl_804D6DF4, sizeof(lbl_804D6DF4));
    fn_8001878C(s, &lbl_804D6DE8, sizeof(lbl_804D6DE8));
    fn_8001878C(s, &lbl_804D6DDC, sizeof(lbl_804D6DDC));
    if (!fn_800263B0(s)) {
        return 0;
    }
    fn_80026390(s, "Config");
    s->ReadS8(&lbl_804D6DFE);
    s->ReadS8(&lbl_804D6DFF);
    s->ReadU8(&lbl_804D6E00);
    s->ReadU8(&lbl_804D6E01);
    s->ReadU8(&lbl_804D6E02);
    s->ReadS8(&lbl_804D6DFB);
    s->ReadU8(&lbl_804D6DFC);
    s->ReadS8(&lbl_804D6DFD);
    lbl_8017CC70.Read(s);
    if (!fn_800263B0(s)) {
        return 0;
    }
    fn_8002836C(lbl_8017CCD0);
    return 1;
}

extern "C" void fn_80006A3C(int money) {
    lbl_804D6DB0 = money;
    if (money < 0) {
        lbl_804D6DB0 = 0;
    }
    if (lbl_804D6DB0 > 999999) {
        lbl_804D6DB0 = 999999;
    }
    if (lbl_804D6DB4 < lbl_804D6DB0) {
        lbl_804D6DB4 = lbl_804D6DB0;
    }
}

extern "C" void fn_80006A80(int delta) {
    lbl_804D6DB0 += delta;
    if (lbl_804D6DB0 < 0) {
        lbl_804D6DB0 = 0;
    }
    if (lbl_804D6DB0 > 999999) {
        lbl_804D6DB0 = 999999;
    }
    if (lbl_804D6DB4 < lbl_804D6DB0) {
        lbl_804D6DB4 = lbl_804D6DB0;
    }
}

extern "C" void fn_80006AC8(int delta) {
    lbl_804D6DB8 += delta;
    if (lbl_804D6DB8 < 0) {
        lbl_804D6DB8 = 0;
    } else if (lbl_804D6DB8 > 99999) {
        lbl_804D6DB8 = 99999;
    }
}

extern "C" void fn_80006AFC(const char* name) {
    strcpy(lbl_8017CCB0, name);
}

extern "C" void fn_80006B28(const char* name) {
    strcpy(lbl_8017CCD0, name);
}

extern "C" WorldEntry* fn_80006B54() {
    if (!lbl_8017C660.mName[0]) {
        while (true) {}
    }
    if (GetModeIndex() != 2) {
        while (true) {}
    }
    return &lbl_8017C660;
}

extern "C" void fn_80006B9C(const char* name) {
    strcpy(lbl_8017CCD0, name);
    lbl_804D6DF6 = 1;
}

extern "C" int fn_80006BD0() {
    int n = 15;
    if (lbl_804D6DA0 == 15) {
        n = 16;
    }
    return n;
}

extern "C" void fn_80006BE8() {
    if (lbl_804D6DA4 == 0) {
        lbl_804D6DA8 = 1;
    }
    if (lbl_804D6DA4 != 0) {
        lbl_804D6DA9 = 1;
    }
}

extern "C" void fn_80006C14() {
    lbl_804D6DD8 = 0xFF;
    for (int i = 0; i < 4; i++) {
        lbl_8017C838[i] = 0xFF;
    }
}

extern "C" int fn_80006C40(u32 i) {
    return lbl_804D6DE0.Test(i);
}

extern "C" void fn_80006C78(u32 i) {
    lbl_804D6DE0.Set(i);
}

extern "C" int fn_80006CA8(u32 i) {
    return lbl_804D6DE8.Test(i);
}

extern "C" void fn_80006CE0(int i) {
    if (i == 0xFF) {
        return;
    }
    lbl_804D6DE8.Set(i);
    lbl_804D6DE0.Set(i);
}

extern "C" int fn_80006D30(u32 i) {
    return lbl_804D6DF0.Test(i);
}

extern "C" void fn_80006D68(u32 i) {
    lbl_804D6DF0.Set(i);
}

extern "C" int fn_80006D98(u32 i) {
    return lbl_804D6DF4.Test(i);
}

extern "C" void fn_80006DD0(int i) {
    if (i == 0xFF) {
        return;
    }
    lbl_804D6DF4.Set(i);
}

extern "C" int fn_80006E08(u32 i) {
    return lbl_804D6DDC.Test(i);
}

extern "C" void fn_80006E40(u32 i) {
    lbl_804D6DDC.Set(i);
}

extern "C" int fn_80006E70() {
    u32 type;
    if (EXIGetType(0, 2, &type)) {
        return type == 0x04020200 ? 1 : 0;
    }
    return 0;
}

extern "C" void fn_80006EC4(CardCallback cb) {
    fn_80025450(fn_80006EFC);
    lbl_804D6E04 = cb;
}

extern "C" void fn_80006EFC(int result, int a) {
    if (result == 0) {
        lbl_8017C848.Load(a);
    } else {
        lbl_8017C848.Clear();
    }
    if (lbl_804D6E04) {
        lbl_804D6E04(result);
        lbl_804D6E04 = 0;
    }
}
