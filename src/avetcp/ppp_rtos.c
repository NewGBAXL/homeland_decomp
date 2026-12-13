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

void AT_PPP_RTOS_Term(void) {
    TimerTask* t = &lbl_804A1FE8;
    void** thread;
    AT_WaitSemaphore(t->mLock);
    thread = &t->mThread;
    AT_TerminateTask(t->mThread);
    AT_DeleteTask(*thread);
    AT_SignalSemaphore(t->mLock);
    AT_DeleteSemaphore(t->mLock);
}



void AT_PPP_RTOS_Init(void) {
    if (AT_CreateSemaphore(&lbl_804A1FE8.mLock) < 0 || AT_CreateTask(AT_PppTimerTaskFunc, &lbl_804A1FE8.mThread) < 0) {
        return;
    }
    AT_StartTask(lbl_804A1FE8.mThread);
}
