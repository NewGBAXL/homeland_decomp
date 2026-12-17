// Shared by client/CSocketPS.cpp and alone/CSocketPS.cpp (see there).
#include "types.h"
#include "game/CSocket.h"
#include "game/NetMessage.h"
#include "game/NetMsg.h"

#define HANG() while (true) {}
#define OS_TIMER_CLOCK (*(u32*)0x800000F8 / 4)
#define OSTicksToMilliseconds(ticks) ((ticks) / (OS_TIMER_CLOCK / 1000))

typedef void (*PsReader)(u8* msg);
typedef void (*PsHandler)(void* target, void* msg);

// One entry of the incoming-message table (index = id - 0x16B).
struct PsMessageEntry {
    u8 kind;          // selects the common header reader (sPsKindReaders)
    PsReader reader;  // copies the fields into CSocketPS+0x150
    PsHandler handler;
};

struct ModeHeader {
    int mId;
};

extern "C" {
extern const int lbl_804D9658;   // socket error code
extern const int lbl_804D9574;   // keepalive interval, s
extern const int lbl_804D9578;   // reply timeout, s
extern const int lbl_804D957C;
extern int lbl_8017C838[4];
extern u8 lbl_804D6DCC;          // direct-IP mode
extern void* lbl_804D6FB8;       // message window
extern const char* PS_SYSTEM_TEXTS[];
extern const int PS_WAIT_FRAME_TIME;
extern char lbl_8017CCB0[];      // player name
extern ModeHeader* gCurrentMode;
s64 OSGetTime();
int fn_80023E2C();
int fn_8002549C();
void* PS_FIND_OBJECT(u16 id);        // game object by network ID
int PS_GET_NET_STATE(CSocket* socket);
void fn_8000C7D8(void* window, u8* text, int len, int);
void fn_8000C728(void* window, const char* text, int);
void fn_8000C980(void* window);
void fn_8001B56C(s32 value, char* out);
void PS_ON_MODE11();
void* memset(void* p, int c, u32 n);
int sprintf(char* buf, const char* fmt, ...);
}

f32 NormalizeAngle(f32 angle);

inline int IsDirectIPMode() {
    return lbl_804D6DCC;
}

// The message being dispatched: a global, as CManualMsgRecver reads it too.
#ifdef MODULE_ALONE
#define sCurMsg lbl_2_bss_47CCC
#else
#define sCurMsg lbl_3_bss_58044
#endif
NetMessage* sCurMsg;

// Read n consecutive values into dst (the readers' counted loops).
static inline void ReadArrayU8(u8* dst, u32 n) {
    while (n--) {
        sCurMsg->ReadU8(dst);
        dst++;
    }
}
static inline void ReadArrayS8(s8* dst, u32 n) {
    while (n--) {
        sCurMsg->ReadS8(dst);
        dst++;
    }
}
static inline void ReadArrayU16(u16* dst, u32 n) {
    while (n--) {
        sCurMsg->ReadU16(dst);
        dst++;
    }
}
static inline void ReadArrayS16(s16* dst, u32 n) {
    while (n--) {
        sCurMsg->ReadS16(dst);
        dst++;
    }
}
static inline void ReadArrayS32(s32* dst, u32 n) {
    while (n--) {
        sCurMsg->ReadS32(dst);
        dst++;
    }
}
static inline void ReadArrayU32(u32* dst, u32 n) {
    while (n--) {
        sCurMsg->ReadU32(dst);
        dst++;
    }
}

static inline void ReadArrayAngle(f32* dst, u32 n) {
    while (n--) {
        f32 angle;
        sCurMsg->ReadF32(&angle);
        *dst = NormalizeAngle(angle);
        dst++;
    }
}

void PsHandlerStub0(u8* p) {}
void PsHandlerStub1(u8* p) {}
void PsHandlerStub2(u8* p) {}

void PsOn_016E(CSocketPS* self, u8* msg);
void PsOn_016F(CSocketPS* self, u8* msg);
void PsOn_0170(CSocketPS* self, u8* msg);
void PsOn_0171(CSocketPS* self, u8* msg);
void PsOn_0172(CSocketPS* self, u8* msg);
void PsOn_0173(CSocketPS* self, u8* msg);
void PsOn_0174(CSocketPS* self, u8* msg);
void PsOn_0175(CSocketPS* self, u8* msg);
void PsOn_0176(CSocketPS* self, u8* msg);
void PsOn_0177(CSocketPS* self, u8* msg);
void PsOn_0178(CSocketPS* self, u8* msg);
void PsOn_0179(CSocketPS* self, u8* msg);
void PsOn_017A(CSocketPS* self, u8* msg);
void PsOn_017B(CSocketPS* self, u8* msg);

