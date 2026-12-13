/* AVE-TCP: at_stdlib (m2c draft; see docs/avetcp.md).
 * NONMATCHING: m2c draft. */
#include "avetcp/avetcp.h"

/* still largely m2c output: fields are reached by offset */
#define FIELD(expr, type_ptr, offset) (((type_ptr)(expr))[(offset) / sizeof(*(type_ptr)0)])
#define FIELD_B(expr, type_ptr, offset) (*(type_ptr)((s8*)(expr) + (offset)))

extern s16 ipv6cp_negotiate;
extern s32 gTaskPri;
extern u16 lbl_804D8B38;
extern u16 lbl_804D8B40;
extern u32 pDebugBufferStart;
extern u32 pPdumpBufferEnd;
extern u8 * lbl_804D8B3C;
extern u8 * lbl_804D8B44;
extern u8 * AT_GC_DebugBufferCurrent;
extern u8 * AT_GC_DebugBufferDisplay;
extern u8 * PdumpOverrideFlag;
extern u8 ipv6cp_reject[];
extern u8 ipv6cp_nak[];
extern u8 ipv6cp_ack[];
extern u8 ipv6cp_request[];
extern u8 ipv6cp_makereq[];
extern u8 ipv6cp_default[];
extern u8 AlarmInfo[];
extern u8 SemInfo[];
extern u8 MboxInfo[];
extern u8 lbl_804A06A0[];
extern const char lbl_804D9F08[8]; // (.sdata2)

s32 OSCancelAlarm();
s32 OSCancelThread();
s32 OSCreateAlarm();
s32 OSCreateThread();
s32 OSDisableInterrupts();
s32 OSGetCurrentThread();
s32 OSGetTick();
s64 OSGetTime(void);
s32 OSInitMessageQueue();
s32 OSInitMutex();
s32 OSIsThreadTerminated();
s32 OSLockMutex();
s32 OSReceiveMessage();
s32 OSRestoreInterrupts();
s32 OSResumeThread();
s32 OSSendMessage();
void OSSetAlarm(u8 *alarm, s64 tick, void (*handler)(u8 *));
s32 OSSuspendThread();
s32 OSUnlockMutex();
s32 OSYieldThread();
u64 __div2i();
s32 ppp_is_abort();
s32 PP_fsm_init();
s32 PP_stop_timer();
s32 AT_GC_BufferTerm();
s16 AT_GC_BufferInit();
s32 pppoe_disp();
s16 pppoe_init();
s32 sp_skip();
s16 AT_GC_DebugInit();
s32 islower();
s32 memcmp(const void* a, const void* b, u32 n);
void* memcpy(void* dst, const void* src, u32 n);
s32 memmove();
void* memset(void* dst, s32 c, u32 n);
s32 strcat();
s32 strcmp();
s32 strcpy();
s32 strlen();
s32 strncmp();
s32 toupper();

u8 *AT_SetRtosBuff(u8 *arg0, u8 *arg1, u8 *arg2);
s32 AT_GetRtosBuffSize(u8 *arg0);
void AT_Free(u32 arg0);
s32 AT_Malloc(s32 arg0);
s32 AT_TerminateRTOS(void);
s32 AT_InitializeRTOS(void);
void AT_GetCurrentSec(u8 *arg0);
void AT_GetCurrentMiliSec(u8 *arg0);
void AT_GetCounter(u8 *arg0);
void AT_ReceiveMessage(u32 arg0, s32 arg1, s32 arg2);
void AT_SendMessage(u32 arg0);
void AT_DeleteMessageBox(u32 arg0);
s32 AT_CreateMessageBox(s32 *id);
void AT_SignalSemaphore(void);
void AT_WaitSemaphore(void);
void AT_DeleteSemaphore(u32 arg0);
s32 AT_CreateSemaphore(s32 *id);
void AT_GetTaskId(u8 *arg0);
void AT_WaitTaskWithMiliSec(s32 arg0);
void alarmHandler(u8 *arg0);
void AT_YieldExecution(void);
void AT_WakeUpTask(void);
void AT_SleepTask(void);
void AT_TerminateTask(s32 arg0);
void AT_StartTask(void);
void AT_DeleteTask(u32 arg0);
s32 AT_CreateTask(s32 arg0, s32 *id);
s32 entryPoint(void);
void AT_strcat(void);
s32 AT_strnicmp(u8 *arg0, u8 *arg1, u32 arg2);
void AT_strncmp(void);
void AT_strcmp(void);
void AT_strcpy(void);
void AT_strlen(void);
void AT_memmove(void);
s32 AT_memcmp(const void* a, const void* b, u32 n);
void AT_memset(void* dst, s32 c, u32 n);
s32 PP_ipv6cp_monitor(u8 *arg0);
void PP_ipv6cp_init(u8 *arg0);
s32 PP_doipv6cp_compress(u8 *arg0, u8 *arg1);
s32 PP_doipv6cp_address(u8 *arg0, s32 arg1);
void ipv6cp_free(void);
void ipv6cp_starting(u8 *arg0);
void ipv6cp_opening(u8 *arg0);
void ipv6cp_closing(void);
void ipv6cp_stopping(s32 arg0);
void ipv6cp_reset(u8 *arg0);

typedef struct SleepSlot {
    u8 mAlarm[0x28];   /* an OSAlarm */
    s32 mThread;       /* 0x28 */
    s32 mUsed;         /* 0x2C */
} SleepSlot;

/* A buffer block (0x330 bytes): a list head at its start. */
typedef struct AveBlk {
    /* 0x0 */ u32 mHead;
    /* 0x4 */ u32 *mTail;
    /* 0x8 */ u32 mFirst;
    /* 0xC */ u8 unkC[0x330 - 0xC];
} AveBlk;

/* A queue (0x20 bytes): its head and a pointer to the last link. */
typedef struct AveQueue {
    /* 0x00 */ u32 mHead;
    /* 0x04 */ u32 *mTail;
    /* 0x08 */ u32 mFirst;
    /* 0x0C */ u8 unkC[0x14];
} AveQueue;

/* The stack's pools (AlarmInfo). */
typedef struct AvePools {
    /* 0x0000 */ struct { u8 unk0[0x2C]; u32 m2C; } mSlots[64];
    /* 0x0C00 */ AveQueue mQueues[9];
    /* 0x0D20 */ u8 unkD20[0x10A8 - 0xD20];
    /* 0x10A8 */ AveQueue mFree;
} AvePools;

static __inline void QueueInit(AveQueue *q) {
    q->mHead = 0;
    q->mTail = &q->mFirst;
}

/* A message box (0x3A8 bytes, two of them at the pools' 0xD00): in use,
 * its id, an OSMessageQueue and the queue's 32 slots. */
typedef struct MsgBox {
    s32 mUsed;
    s32 mId;
    u8 mQueue[0x20];
    u8 unk28[0x300];
    u32 mMsgs[0x20];   /* 0x328 */
} MsgBox;

typedef struct MsgPools {
    u8 unk0[0xD00];
    MsgBox mBoxes[2];  /* 0xD00 */
} MsgPools;

/* The first free box of two (2: none). */
static inline s32 MsgFindFree(MsgBox *b) {
    s32 n = 0;

    if (b[0].mUsed != 0) {
        n = 1;
        if (b[1].mUsed != 0) {
            n = 2;
        }
    }
    return n;
}

/* A stack lock (0x20 bytes, over the pool queues at 0xC00). */
typedef struct AveLock {
    /* 0x00 */ s32 mUsed;
    /* 0x04 */ s32 mId;
    /* 0x08 */ u8 mMutex[0x18];  /* an OSMutex */
} AveLock;

typedef struct AveLocks {
    /* 0x000 */ u8 unk0[0xC00];
    /* 0xC00 */ AveLock mLocks[8];
} AveLocks;

typedef struct AveThreadHolder {
    u8 pad0[0x28];
    s32 mThread;
    s32 mActive;
} AveThreadHolder;

/* A thread slot of the stack (0x330 bytes). */
typedef struct AveThreadSlot {
    s32 mUsed;
    u32 mThread;
    u8 unk8[0x320 - 8];
    s32 (*mFunc)(void *);
    u8 unk324[0x330 - 0x324];
} AveThreadSlot;

typedef struct AveTask {
    /* 0x000 */ s32 mUsed;
    /* 0x004 */ s32 mId;
    /* 0x008 */ u8 mThread[0x318];   /* an OSThread */
    /* 0x320 */ s32 mArg;
    /* 0x324 */ s32 mStackSize;
    /* 0x328 */ s32 mStack;
    /* 0x32C */ u8 unk32C[4];
} AveTask;

void AT_strcat(void) {
    strcat();
}



s32 AT_strnicmp(u8 *arg0, u8 *arg1, u32 arg2) {
    s16 i;
    s32 c1;
    s32 c2;

    for (i = 0; (u32)i < arg2 && *arg0 != 0 && *arg1 != 0; i++, arg0++, arg1++) {
        c1 = *arg0;
        c2 = *arg1;
        if (islower(c1)) {
            c1 = toupper(c1);
        }
        if (islower(c2)) {
            c2 = toupper(c2);
        }
        if (c1 != c2) {
            return c1 - c2;
        }
    }
    if (*arg0 == 0 && *arg1 == 0) {
        return 0;
    }
    if ((u32)i == arg2) {
        return 0;
    }
    return 1;
}



void AT_strncmp(void) {
    strncmp();
}



void AT_strcmp(void) {
    strcmp();
}



void AT_strcpy(void) {
    strcpy();
}



void AT_strlen(void) {
    strlen();
}



void AT_memmove(void) {
    memmove();
}



s32 AT_memcmp(const void* a, const void* b, u32 n) {
    return memcmp(a, b, n);
}



void AT_memset(void* dst, s32 c, u32 n) {
    memset(dst, c, n);
}




void AT_memcpy(void* dst, const void* src, u32 size) {
    memcpy(dst, src, size);
}
