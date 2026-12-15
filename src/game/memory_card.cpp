// main.dol 0x80024F80-0x800255B4: the memory card front end. Each request
// constructs its MemoryCardState in the one state buffer and records which
// operation is running (lbl_804D7984); fn_800252E0 steps it. Also the save
// slot table and writers over a slot of the save data buffer. The RELs and
// other units call these by address; names are guesses.
#include "game/main/MemoryCard.h"
#include "game/ManualMsgSender.h"

extern "C" {
typedef s64 OSTime;
OSTime OSGetTime(void);
void* memset(void* dst, int c, unsigned long n);
extern u8 lbl_8031CF80[]; // the save data buffer (save_buffer.cpp)
extern u8 lbl_804D79DC;   // memory_card_driver.cpp
void fn_800255B4(void);
void fn_80025F34(int a, int b, u8* save);
void fn_80028368(int slot);
}

u8* SaveGetSlot(int slot);

enum {
    OP_NONE,
    OP_FIND,
    OP_CREATE,
    OP_REMOVE,
    OP_SAVE,
    OP_LOAD,
    OP_FORMAT,
    OP_NET_CONFIG_LOAD,
};

// The save file's identification (padded to 16 bytes, which gives the
// original's 8-byte alignment), and where each slot lives in it.
extern const char lbl_800F4340[0x10] = "VER0.65.OO";
extern const char lbl_800F4350[0x10] = "HomeLand";
extern const char lbl_800F4360[0x20] = "\x83\x7A\x81\x5B\x83\x80\x83\x89\x83\x93\x83\x68"; // ホームランド
struct SlotArea {
    u32 mOffset;
    u32 mSize;
};
extern const SlotArea lbl_800F4380[4] = {
    {0x6000, 0x6000},
    {0xC000, 0x4000},
    {0x10000, 0x4000},
    {0x14000, 0xC000},
};

static u8 sStateBuffer[0x1D4];
static int sSlot;
int lbl_804D7984; // the running operation (OP_*)
int lbl_804D7988; // the card channel
s8 lbl_804D798C;  // a card is in use
static OSTime sStartTime;

#define REQUIRE_IDLE()           \
    if (lbl_804D7984 != OP_NONE) { \
        while (true) {           \
        }                        \
    }

extern "C" {
void fn_80024F80(void);
void* fn_80024FBC(void);
void fn_80024FF0(void* p);
void fn_8002501C(void);
MsgWriter fn_80025028(int a, int b);
void fn_80025064(const char* name, MemoryCardStateCreate::Callback cb);
void fn_80025084(const char* name, MemoryCardStateCreate::Callback cb);
MsgWriter fn_800250F0(int a, int b);
MsgWriter fn_8002513C(int slot);
MsgWriter fn_8002517C(int slot);
void fn_800251F4(const char* name, MemoryCardStateSave::Callback cb);
void fn_80025260(const char* name, int slot, MemoryCardStateLoad::Callback cb);
void fn_800252E0(void);
void fn_8002531C(const char* name, MemoryCardStateFind::Callback cb);
void fn_8002538C(const char* name, MemoryCardStateRemove::Callback cb);
void fn_800253F8(MemoryCardStateFormat::Callback cb);
void fn_80025450(MemoryCardStateNetConfigLoad::Callback cb);
u32 fn_8002549C(void);
}

extern "C" void fn_80024F80(void) {
    fn_800255B4();
    lbl_804D7988 = 0;
    lbl_804D7984 = OP_NONE;
    lbl_804D798C = 1;
    sStartTime = 0;
}

// MemoryCardState::operator new.
extern "C" void* fn_80024FBC(void) {
    sStartTime = OSGetTime();
    return sStateBuffer;
}

// MemoryCardState::operator delete.
extern "C" void fn_80024FF0(void* p) {
    if (p != sStateBuffer) {
        while (true) {
        }
    }
    lbl_804D7984 = OP_NONE;
    sStartTime = 0;
    lbl_804D79DC = 0;
}

extern "C" void fn_8002501C(void) {
    lbl_804D7984 = OP_NONE;
}

extern "C" MsgWriter fn_80025028(int a, int b) {
    REQUIRE_IDLE();
    return fn_800250F0(a, b);
}

extern "C" void fn_80025064(const char* name, MemoryCardStateCreate::Callback cb) {
    fn_80025084(name, cb);
}

extern "C" void fn_80025084(const char* name, MemoryCardStateCreate::Callback cb) {
    REQUIRE_IDLE();
    new MemoryCardStateCreate(lbl_804D7988, name, cb);
    lbl_804D7984 = OP_CREATE;
}

extern "C" MsgWriter fn_800250F0(int a, int b) {
    fn_80025F34(a, b, lbl_8031CF80);
    return fn_8002513C(0);
}

extern "C" MsgWriter fn_8002513C(int slot) {
    REQUIRE_IDLE();
    sSlot = slot;
    return fn_8002517C(slot);
}

// A writer over the cleared slot area.
extern "C" MsgWriter fn_8002517C(int slot) {
    fn_80028368(slot);
    memset(SaveGetSlot(slot), 0, lbl_800F4380[slot].mSize);
    return MsgWriter(SaveGetSlot(slot), lbl_800F4380[slot].mSize);
}

extern "C" void fn_800251F4(const char* name, MemoryCardStateSave::Callback cb) {
    REQUIRE_IDLE();
    new MemoryCardStateSave(lbl_804D7988, name, cb);
    lbl_804D7984 = OP_SAVE;
}

extern "C" void fn_80025260(const char* name, int slot, MemoryCardStateLoad::Callback cb) {
    REQUIRE_IDLE();
    fn_80028368(slot);
    sSlot = slot;
    new MemoryCardStateLoad(lbl_804D7988, name, slot, cb);
    lbl_804D7984 = OP_LOAD;
}

extern "C" void fn_800252E0(void) {
    if (lbl_804D7984 != OP_NONE) {
        ((MemoryCardState*)sStateBuffer)->Update();
    }
}

extern "C" void fn_8002531C(const char* name, MemoryCardStateFind::Callback cb) {
    REQUIRE_IDLE();
    new MemoryCardStateFind(lbl_804D7988, name, cb, 0);
    lbl_804D7984 = OP_FIND;
}

extern "C" void fn_8002538C(const char* name, MemoryCardStateRemove::Callback cb) {
    REQUIRE_IDLE();
    new MemoryCardStateRemove(lbl_804D7988, name, cb);
    lbl_804D7984 = OP_REMOVE;
}

extern "C" void fn_800253F8(MemoryCardStateFormat::Callback cb) {
    REQUIRE_IDLE();
    new MemoryCardStateFormat(cb);
    lbl_804D7984 = OP_FORMAT;
}

extern "C" void fn_80025450(MemoryCardStateNetConfigLoad::Callback cb) {
    new MemoryCardStateNetConfigLoad(lbl_804D7988, cb);
    lbl_804D7984 = OP_NET_CONFIG_LOAD;
}

// Seconds since the running operation started.
extern "C" u32 fn_8002549C(void) {
    if (lbl_804D7984 == OP_NONE) {
        return 0;
    }
    return ((u32)OSGetTime() - (u32)sStartTime) / (*(u32*)0x800000F8 / 4);
}
