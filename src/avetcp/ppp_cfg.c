/* AVE-TCP: a name-to-value lookup over a null-terminated table, plus two
 * stubs. */
#include "types.h"

typedef struct NamedEntry {
    const char* name;
    void* value;
} NamedEntry;

extern NamedEntry at_ppp_auth_db[];
int AT_strcmp(const char* a, const char* b); /* compares two names (0: equal) */

/* AVE-TCP: the default configuration tables (buffer pools and their sizes
 * carved out of one static area) and small accessors. */
#include "types.h"

extern u8 lbl_80488848[];        /* the static pool area */
extern u8 lbl_804898DC[];
extern u16 AT_GC_PppCfgFlag;
extern u16 at_ppp_auth_message_len;
extern u8 lbl_804D8AD4[8];
extern u8 lbl_804D8ADC[8];
extern const char lbl_804D9EC0[5];
extern const char lbl_804D9EC8[5];
extern const char lbl_804D9ED0[4];
extern const char lbl_804D9ED4[3];
extern const char lbl_804D9ED8[8];
extern const char lbl_804D9EE0[5];
extern const char lbl_804D9EE8[6];
extern const char lbl_804D9EF0[8];
extern const char lbl_804D9EF8[5];
extern const u8 lbl_800F5338[];

typedef struct PoolConfig10 {
    u8* mPools[10];
    u16 mSizes[10];
    u8 mA;
    u8 mB;
    u16 mC;
} PoolConfig10;

typedef struct PoolConfig3 {
    u8* mPools[3];
    u16 mSizes[3];
    u8 mA;
    u8 mB;
    u16 mC;
} PoolConfig3;

typedef struct NameConfig {
    u16 m0;
    u16 m2;
    u16 m4;
    u16 m6;
    u16 m8;
    const char* mNames[8];
    const u8* m2C;
    const u8* m30;
    const char* m34;
    u8 m38;
    const u8* m3C;
    const u8* m40;
    void* m44;
} NameConfig;

typedef struct BufConfig {
    u8* m0;
    u16 m4;
    u8* m8;
    u16 mC;
    u16 mE;
    u8* m10;
    u16 m14;
    void* m18;
    u16 m1C;
    u8* m20[7];
    u16 m3C[7];
    NameConfig* m4C;
} BufConfig;

typedef struct LinkConfig {
    u8 unk0[0xC];
    void* mC;
    u8* m10;
    u16 m14;
    u16 m16;
} LinkConfig;

typedef struct PoolConfig6 {
    u32 m0;
    u8* m4;
    u16 m8;
    u16 mA;
    u8* mC;
    u8* m10;
    u8* m14;
    u8* m18;
    u8* m1C;
    u16 m20;
    u16 m22;
    u16 m24;
    u16 m26;
    u16 m28;
} PoolConfig6;

typedef struct TimerTask {
    void* mLock;
    void* mThread;
    u8 unk8[8];
} TimerTask;

extern TimerTask lbl_804A1FE8;

void AT_memset(void* p, int c, u32 n);
void AT_WaitSemaphore(void* lock);
void AT_SignalSemaphore(void* lock);
void AT_DeleteSemaphore(void* lock);
void AT_TerminateTask(void* thread);
void AT_DeleteTask(void* thread);
s16 AT_CreateSemaphore(void* lock);
s16 AT_CreateTask(void (*entry)(void), void* thread);
void AT_StartTask(void* thread);
void AT_PppTimerTaskFunc(void);

void AT_PPP_CHAP_UnAssign(void) {
}

void AT_PPP_CHAP_Assign(PoolConfig10* c) {
    c->mPools[0] = lbl_80488848 + 0x90C;
    c->mPools[1] = lbl_80488848 + 0x88C;
    c->mPools[2] = lbl_80488848 + 0x80C;
    c->mPools[3] = lbl_80488848 + 0x70C;
    c->mPools[4] = lbl_80488848 + 0x60C;
    c->mPools[5] = lbl_80488848 + 0x488;
    c->mPools[6] = lbl_80488848 + 0x304;
    c->mPools[7] = lbl_80488848 + 0x204;
    c->mPools[8] = lbl_80488848 + 0x104;
    c->mPools[9] = lbl_80488848;
    c->mSizes[0] = 0x80;
    c->mSizes[1] = 0x80;
    c->mSizes[2] = 0x80;
    c->mSizes[3] = 0x100;
    c->mSizes[4] = 0x100;
    c->mSizes[5] = 0x181;
    c->mSizes[6] = 0x181;
    c->mSizes[7] = 0x100;
    c->mSizes[8] = 0x100;
    c->mSizes[9] = 0x100;
    c->mA = 10;
    c->mB = 5;
    c->mC = 3;
}



void AT_PPP_PAP_UnAssign(void) {
}



void AT_PPP_PAP_Assign(PoolConfig3* c) {
    c->mPools[0] = lbl_80488848 + 0xA0C;
    c->mPools[1] = lbl_80488848 + 0x98C;
    c->mPools[2] = lbl_80488848;
    c->mSizes[0] = 0x80;
    c->mSizes[1] = 0x80;
    c->mSizes[2] = 0x100;
    c->mA = 10;
    c->mB = 5;
    c->mC = 3;
}



void AT_PPP_AUTH_SetMessageLen(u16 v) {
    at_ppp_auth_message_len = v;
}



void AT_PPP_AUTH_MessageInit(void) {
    AT_memset(lbl_80488848, 0, 0x101);
    at_ppp_auth_message_len = 0;
}



void AT_PPP_DIAL_UnAssign(void) {
}



void AT_PPP_DIAL_Assign(BufConfig* c) {
    u8 *gb = (u8 *)lbl_800F5338;
    c->m0 = lbl_80488848 + 0x107C;
    c->m4 = 6;
    c->m8 = lbl_80488848 + 0xE7C;
    c->mC = 4;
    c->mE = 0x80;
    c->m10 = lbl_80488848 + 0xE6C;
    c->m14 = 4;
    c->m18 = lbl_804D8AD4;
    c->m1C = 4;
    c->m20[0] = lbl_80488848 + 0xDEC;
    c->m20[1] = lbl_80488848 + 0xD6C;
    c->m20[2] = lbl_80488848 + 0xCEC;
    c->m20[3] = lbl_80488848 + 0xC6C;
    c->m20[4] = lbl_80488848 + 0xBEC;
    c->m20[5] = lbl_80488848 + 0xB6C;
    c->m20[6] = lbl_80488848 + 0xAEC;
    c->m3C[0] = 0x80;
    c->m3C[1] = 0x80;
    c->m3C[2] = 0x80;
    c->m3C[3] = 0x80;
    c->m3C[4] = 0x80;
    c->m3C[5] = 0x80;
    c->m3C[6] = 0x80;
    c->m4C = (NameConfig*)(lbl_80488848 + 0xA8C);
    c->m4C->m0 = 1;
    c->m4C->m2 = 1;
    c->m4C->m4 = 1;
    c->m4C->m6 = 0;
    c->m4C->m8 = 1;
    c->m4C->mNames[0] = lbl_804D9EC0;
    c->m4C->mNames[1] = lbl_804D9EC8;
    c->m4C->mNames[2] = lbl_804D9ED0;
    c->m4C->mNames[3] = lbl_804D9ED4;
    c->m4C->mNames[4] = lbl_804D9ED8;
    c->m4C->mNames[5] = lbl_804D9EE0;
    c->m4C->mNames[6] = lbl_804D9EE8;
    c->m4C->mNames[7] = lbl_804D9EF0;
    c->m4C->m2C = gb;
    c->m4C->m30 = gb + 0xC;
    c->m4C->m34 = lbl_804D9EF8;
    c->m4C->m38 = 0xD;
    c->m4C->m3C = gb + 0x18;
    c->m4C->m40 = gb + 0x9C;
    c->m4C->m44 = 0;
}



void AT_PPP_DL_UnAssign(void) {
    AT_GC_PppCfgFlag = 0;
}



void AT_PPP_DL_Assign(LinkConfig* c) {
    c->mC = lbl_804D8ADC;
    c->m10 = lbl_804898DC;
    c->m16 = 4;
    c->m14 = 0x5DC;
    AT_GC_PppCfgFlag = 1;
}



void AT_PPP_TASK_UnAssign(void) {
}



void AT_PPP_TASK_Assign(LinkConfig* c) {
    *(u16*)((u8*)c + 8) = 0x28;
}



void AT_PPP_MBUF_UnAssign(void) {
}



void AT_PPP_MBUF_Assign(PoolConfig6* c) {
    c->m4 = lbl_80488848 + 0x4B7C;
    c->m8 = 2;
    c->mA = 0x226;
    c->mC = lbl_80488848 + 0x4A64;
    c->m10 = lbl_80488848 + 0x3A4C;
    c->m14 = lbl_80488848 + 0x31B4;
    c->m18 = lbl_80488848 + 0x291C;
    c->m1C = lbl_80488848 + 0x2804;
    c->m0 = 0x18;
    c->m20 = 0x46;
    c->m22 = 0x406;
    c->m24 = 0x226;
    c->m26 = 0x226;
    c->m28 = 0x46;
}



void AT_GC_SetPppCfgFlag(s16 v) {
    AT_GC_PppCfgFlag = v;
}



s16 AT_GC_CheckPppCfgFlag(void) {
    return AT_GC_PppCfgFlag;
}
