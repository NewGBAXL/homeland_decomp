/* AVE-TCP: at_rtos (m2c draft; see docs/avetcp.md).
 * NONMATCHING: m2c draft. */
#include "avetcp/avetcp.h"

/* still largely m2c output: fields are reached by offset */
#define FIELD(expr, type_ptr, offset) (((type_ptr)(expr))[(offset) / sizeof(*(type_ptr)0)])
#define FIELD_B(expr, type_ptr, offset) (*(type_ptr)((s8*)(expr) + (offset)))

extern s16 lbl_804D6AE0;
extern s32 lbl_804D6AD8;
extern u16 lbl_804D8B38;
extern u16 lbl_804D8B40;
extern u32 lbl_804D8D00;
extern u32 lbl_804D8D20;
extern u8 * lbl_804D8B3C;
extern u8 * lbl_804D8B44;
extern u8 * lbl_804D8CF8;
extern u8 * lbl_804D8CFC;
extern u8 * lbl_804D8D1C;
extern u8 ipv6cp_reject[];
extern u8 ipv6cp_nak[];
extern u8 ipv6cp_ack[];
extern u8 ipv6cp_request[];
extern u8 ipv6cp_makereq[];
extern u8 lbl_80175F68[];
extern u8 lbl_8049F250[];
extern u8 lbl_8049FE50[];
extern u8 lbl_8049FF50[];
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

u8 *AT_SetRtosBuff(u8 *arg0, u8 *arg1, u8 *arg2) {
    u16 var_ctr;
    u16 var_ctr_2;
    u32 temp_r0;
    u32 temp_r0_2;
    u8 *temp_r7;
    u8 *var_r4;
    u8 *var_r6;
    u8 *var_r7;
    u8 *var_r7_2;

    lbl_804D8B40 = 2;
    lbl_804D8B38 = (FIELD(arg0, u16 *, 6) * 2) & 0xFFFE;
    if ((s16) FIELD(arg0, s16 *, 0) != 0) {
        lbl_804D8B40 += 1;
    }
    if ((s16) FIELD(arg0, s16 *, 2) != 0) {
        lbl_804D8B40 += 2;
    }
    lbl_804D8B3C = arg1;
    if ((var_r7_2 = arg1 + (lbl_804D8B38 * 0xC)) > arg2) {
        return NULL;
    }
    var_ctr = lbl_804D8B38;
    var_r6 = lbl_804D8B3C;
    if ((s32) lbl_804D8B38 > 0) {
loop_7:
        FIELD(var_r6, s32 *, 0) = 0;
        FIELD(var_r6, s32 *, 4) = (s32) FIELD(arg0, s32 *, 8);
        FIELD(var_r6, u8 **, 8) = var_r7_2;
        var_r7_2 += FIELD(arg0, s32 *, 8);
        if (var_r7_2 > arg2) {
            return NULL;
        }
        var_r6 += 0xC;
        var_ctr -= 1;
        if (var_ctr == 0) {
            goto block_10;
        }
        goto loop_7;
    }
block_10:
    lbl_804D8B44 = var_r7_2;
    if ((var_r7 = var_r7_2 + (lbl_804D8B40 * 0x330)) > arg2) {
        return NULL;
    }
    var_ctr_2 = lbl_804D8B40;
    var_r4 = lbl_804D8B44;
    if ((s32) lbl_804D8B40 > 0) {
loop_13:
        FIELD(var_r4, s32 *, 0x324) = (s32) FIELD(arg0, s32 *, 0xC);
        FIELD(var_r4, u8 **, 0x328) = var_r7;
        var_r7 += FIELD(arg0, s32 *, 0xC);
        if (var_r7 > arg2) {
            return NULL;
        }
        var_r4 += 0x330;
        var_ctr_2 -= 1;
        if (var_ctr_2 == 0) {
            goto block_16;
        }
        goto loop_13;
    }
block_16:
    if ((u32) FIELD(arg0, u32 *, 0x14) != 0U) {
        lbl_804D8CF8 = var_r7;
        if ((temp_r7 = var_r7 + FIELD(arg0, u32 *, 0x14)) > arg2) {
            return NULL;
        }
        lbl_804D8CFC = temp_r7;
        temp_r0 = FIELD(arg0, u32 *, 0x14);
        var_r7 = temp_r7 + temp_r0;
        if (var_r7 > arg2) {
            return NULL;
        }
        lbl_804D8D00 = temp_r0;
        goto block_22;
    }
block_22:
    if ((u32) FIELD(arg0, u32 *, 0x18) != 0U) {
        lbl_804D8D1C = var_r7;
        temp_r0_2 = FIELD(arg0, u32 *, 0x18);
        var_r7 += temp_r0_2;
        if (var_r7 > arg2) {
            return NULL;
        }
        lbl_804D8D20 = temp_r0_2;
        /* Duplicate return node #26. Try simplifying control flow for better match */
        return var_r7;
    }
    return var_r7;
}



s32 AT_GetRtosBuffSize(u8 *arg0) {
    s32 var_r7;
    s32 r;

    var_r7 = 2;
    if ((s16) FIELD(arg0, s16 *, 0) != 0) {
        var_r7 = 3;
    }
    if ((s16) FIELD(arg0, s16 *, 2) != 0) {
        var_r7 += 2;
    }
    r = (FIELD(arg0, s32 *, 0xC) + 0x330) * var_r7;
    r += (FIELD(arg0, s32 *, 8) + 0xC) * FIELD(arg0, u16 *, 6) * 2;
    r += FIELD(arg0, s32 *, 0x14) * 2;
    r += FIELD(arg0, s32 *, 0x18);
    return r;
}



void AT_Free(u32 arg0) {
    u8 *var_r4;
    s32 i;

    var_r4 = lbl_804D8B3C;
    for (i = 0; i < lbl_804D8B38; i++) {
        if (*(u32 *) (var_r4 + 8) == arg0) {
            *(s32 *) var_r4 = 0;
            return;
        }
        var_r4 += 0xC;
    }
}



s32 AT_Malloc(s32 arg0) {
    u8 *var_r4;
    s32 var_r5;
    s32 i;

    var_r4 = lbl_804D8B3C;
    var_r5 = 0;
    for (i = 0; i < lbl_804D8B38; i++) {
        if (*(s32 *) var_r4 == 0 && *(s32 *) (var_r4 + 4) >= arg0) {
            *(s32 *) var_r4 = arg0;
            var_r5 = *(s32 *) (var_r4 + 8);
            break;
        }
        var_r4 += 0xC;
    }
    return var_r5;
}


typedef struct SleepSlot {
    u8 mAlarm[0x28];   /* an OSAlarm */
    s32 mThread;       /* 0x28 */
    s32 mUsed;         /* 0x2C */
} SleepSlot;


/* Shut down: wake every sleeping thread, then close the pools. */
s32 AT_TerminateRTOS(void) {
    SleepSlot *slot;
    s32 i;
    s32 level;

    level = OSDisableInterrupts();
    slot = (SleepSlot *)lbl_8049F250;
    for (i = 0; i < 0x40; i++, slot++) {
        if (slot->mUsed != 0) {
            OSCancelAlarm(slot);
            if (OSIsThreadTerminated(slot->mThread) == 0) {
                OSResumeThread(slot->mThread);
            }
        }
    }
    OSRestoreInterrupts(level);
    pppoe_disp();
    AT_GC_BufferTerm();
    sp_skip();
    return 0;
}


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

/* The stack's pools (lbl_8049F250). */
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


/* Resets the buffer blocks, the pools and the connection slots, then
 * starts the layers. */
s32 AT_InitializeRTOS(void) {
    AvePools *p = (AvePools *)lbl_8049F250;
    s32 i;
    s32 j;
    s32 k;

    if (lbl_804D8B44 == 0 || lbl_804D8B3C == 0) {
        return -1;
    }
    for (i = 0; i < lbl_804D8B40; i++) {
        ((AveBlk *)lbl_804D8B44)[i].mHead = 0;
        ((AveBlk *)lbl_804D8B44)[i].mTail = &((AveBlk *)lbl_804D8B44)[i].mFirst;
    }
    for (j = 0; j < 64; j++) {
        p->mSlots[j].m2C = 0;
    }
    for (k = 0; k < 9; k++) {
        QueueInit(&p->mQueues[k]);
    }
    QueueInit(&p->mFree);
    for (i = 0; i < lbl_804D8B38; i++) {
        *(u32 *)(lbl_804D8B3C + i * 0xC) = 0;
    }
    if ((s16)AT_GC_DebugInit() < 0) {
        return -1;
    }
    if ((s16)AT_GC_BufferInit() < 0) {
        return -1;
    }
    if ((s16)pppoe_init(0) < 0) {
        return -1;
    }
    return 0;
}



void AT_GetCurrentSec(u8 *arg0) {
    s64 t = OSGetTime();
    *(u32 *)arg0 = t / (*(u32 *)0x800000F8 >> 2);
}



void AT_GetCurrentMiliSec(u8 *arg0) {
    s64 t = OSGetTime();
    *(u32 *)arg0 = t / ((*(u32 *)0x800000F8 >> 2) / 1000);
}



void AT_GetCounter(u8 *arg0) {
    *(u32 *)arg0 = OSGetTick();
}



void AT_ReceiveMessage(u32 arg0, s32 arg1, s32 arg2) {
    s32 *sp14;
    s32 *msg;
    s32 var_r5;
    s32 fill; /* frame filler */

    var_r5 = 0;
    if (arg0 != (u32) FIELD(lbl_8049FF50, u32 *, 4)) {
        var_r5 = 1;
        if (arg0 != (u32) FIELD(lbl_8049FF50, u32 *, 0x3AC)) {
            var_r5 = 2;
        }
    }
    if (var_r5 < 2) {
        OSReceiveMessage(lbl_8049FF50 + (var_r5 * 0x3A8) + 8, &sp14, 1);
        msg = sp14;
        AT_memcpy((void*)(arg1), (const void*)((u8 *) msg + 4), (u32)(arg2));
        *msg = 0;
    }
}



void AT_SendMessage(u32 arg0) {
    s32 temp_r3_7;
    s32 temp_r7;
    s32 var_ctr;
    s32 var_r8;
    s32 var_r8_2;
    u8 *temp_r30;
    u8 *temp_r31;
    u8 *temp_r3;
    u8 *temp_r3_2;
    u8 *temp_r3_3;
    u8 *temp_r3_4;
    u8 *temp_r3_5;
    u8 *temp_r3_6;
    u8 *var_r3;

    var_r8 = 0;
    if (arg0 != (u32) FIELD(lbl_8049F250, u32 *, 0xD04)) {
        var_r8 = 1;
        if (arg0 != (u32) FIELD((lbl_8049F250 + 0xD00), u32 *, 0x3AC)) {
            var_r8 = 2;
        }
    }
    if (var_r8 < 2) {
        temp_r7 = var_r8 * 0x3A8;
        temp_r31 = lbl_8049F250 + temp_r7 + 0xD00;
        var_ctr = 4;
        var_r3 = temp_r31;
        var_r8_2 = 0;
loop_5:
        if ((s32) FIELD(var_r3, s32 *, 0x28) != 0) {
            temp_r3 = var_r3 + 0x18;
            var_r8_2 += 1;
            if ((s32) FIELD(var_r3, s32 *, 0x40) != 0) {
                temp_r3_2 = temp_r3 + 0x18;
                var_r8_2 += 1;
                if ((s32) FIELD(temp_r3, s32 *, 0x40) != 0) {
                    temp_r3_3 = temp_r3_2 + 0x18;
                    var_r8_2 += 1;
                    if ((s32) FIELD(temp_r3_2, s32 *, 0x40) != 0) {
                        temp_r3_4 = temp_r3_3 + 0x18;
                        var_r8_2 += 1;
                        if ((s32) FIELD(temp_r3_3, s32 *, 0x40) != 0) {
                            temp_r3_5 = temp_r3_4 + 0x18;
                            var_r8_2 += 1;
                            if ((s32) FIELD(temp_r3_4, s32 *, 0x40) != 0) {
                                temp_r3_6 = temp_r3_5 + 0x18;
                                var_r8_2 += 1;
                                if ((s32) FIELD(temp_r3_5, s32 *, 0x40) != 0) {
                                    var_r8_2 += 1;
                                    if ((s32) FIELD(temp_r3_6, s32 *, 0x40) != 0) {
                                        var_r3 = temp_r3_6 + 0x18 + 0x18;
                                        var_r8_2 += 1;
                                        var_ctr -= 1;
                                        if (var_ctr != 0) {
                                            goto loop_5;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        if (var_r8_2 < 0x20) {
            temp_r3_7 = var_r8_2 * 0x18;
            temp_r30 = temp_r31 + temp_r3_7;
            FIELD((lbl_8049F250 + temp_r7 + temp_r3_7), s32 *, 0xD28) = 1;
            AT_memcpy(temp_r30 + 0x2C, 0, 0 /* arity */);
            OSSendMessage(temp_r31 + 8, temp_r30 + 0x28, 0);
        }
    }
}



void AT_DeleteMessageBox(u32 arg0) {
    s32 var_r5;

    var_r5 = 0;
    if (arg0 != (u32) FIELD(lbl_8049FF50, u32 *, 4)) {
        var_r5 = 1;
        if (arg0 != (u32) FIELD(lbl_8049FF50, u32 *, 0x3AC)) {
            var_r5 = 2;
        }
    }
    if (var_r5 < 2) {
        *(u32 *)(lbl_8049FF50 + (var_r5 * 0x3A8)) = 0;
    }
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


/* Opens a free message box, giving its id; -1 when both are in use. */
s32 AT_CreateMessageBox(s32 *id) {
    MsgPools *p = (MsgPools *)lbl_8049F250;
    s32 n;
    MsgBox *m;

    n = MsgFindFree(p->mBoxes);
    if (n >= 2) {
        return -1;
    }
    OSInitMessageQueue(p->mBoxes[n].mQueue, p->mBoxes[n].mMsgs, 0x20);
    m = &p->mBoxes[n];
    m->mUsed = 1;
    *id = p->mBoxes[n].mId;
    return 0;
}



void AT_SignalSemaphore(void) {
    OSUnlockMutex();
}



void AT_WaitSemaphore(void) {
    OSLockMutex();
}



void AT_DeleteSemaphore(u32 arg0) {
    u8 *p;
    s32 i;

    p = lbl_8049FE50;
    for (i = 0; i < 8; i++, p += 0x20) {
        if (arg0 == *(u32 *) (p + 4)) {
            break;
        }
    }
    if (i < 8) {
        *(s32 *) (lbl_8049FE50 + (i << 5)) = 0;
    }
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


/* Make a lock; its id goes to *id. */
s32 AT_CreateSemaphore(s32 *id) {
    AveLocks *g = (AveLocks *)lbl_8049F250;
    AveLock *locks = g->mLocks;
    AveLock *l;
    s32 i;

    for (i = 0; i < 8; i++) {
        if (locks[i].mUsed == 0) {
            break;
        }
    }
    if (i >= 8) {
        return -1;
    }
    l = &g->mLocks[i];
    OSInitMutex(l->mMutex);
    l->mUsed = 1;
    *id = g->mLocks[i].mId;
    return 0;
}



void AT_GetTaskId(u8 *arg0) {
    *(s32 *)arg0 = OSGetCurrentThread();
}



/* A sleeping thread's slot (0x30 bytes): its alarm, the thread, in use. */
/* Sleeps the calling thread for ms milliseconds, on an OS alarm. */
void AT_WaitTaskWithMiliSec(s32 ms) {
    SleepSlot *slot;
    s32 level;
    s32 i;

    level = OSDisableInterrupts();
    for (i = 0; i < 0x40; i++) {
        if (((SleepSlot *)lbl_8049F250)[i].mUsed == 0) {
            slot = &((SleepSlot *)lbl_8049F250)[i];
            break;
        }
    }
    if (i >= 0x40) {
        OSRestoreInterrupts(level);
        return;
    }
    slot->mUsed = 1;
    slot->mThread = OSGetCurrentThread();
    OSCreateAlarm(slot->mAlarm);
    OSSetAlarm(slot->mAlarm, ms * (*(u32 *)0x800000F8 / 4 / 1000), alarmHandler);
    OSSuspendThread(slot->mThread);
    OSRestoreInterrupts(level);
}


typedef struct AveThreadHolder {
    u8 pad0[0x28];
    s32 mThread;
    s32 mActive;
} AveThreadHolder;


void alarmHandler(u8 *arg0) {
    AveThreadHolder *h = (AveThreadHolder *) arg0;

    if (OSIsThreadTerminated(h->mThread) == 0) {
        OSResumeThread(h->mThread);
    }
    h->mActive = 0;
}



void AT_YieldExecution(void) {
    OSYieldThread();
}



void AT_WakeUpTask(void) {
    OSResumeThread();
}



void AT_SleepTask(void) {
    OSGetCurrentThread();
    OSSuspendThread();
}



void AT_TerminateTask(s32 arg0) {
    if (OSIsThreadTerminated() == 0) {
        OSCancelThread(arg0);
    }
}



void AT_StartTask(void) {
    OSResumeThread();
}


/* A thread slot of the stack (0x330 bytes). */
typedef struct AveThreadSlot {
    s32 mUsed;
    u32 mThread;
    u8 unk8[0x320 - 8];
    s32 (*mFunc)(void *);
    u8 unk324[0x330 - 0x324];
} AveThreadSlot;


void AT_DeleteTask(u32 arg0) {
    u16 n;
    AveThreadSlot *base;
    s32 i;

    n = lbl_804D8B40;
    base = (AveThreadSlot *)lbl_804D8B44;
    for (i = 0; i < n; i++) {
        if (arg0 == base[i].mThread) {
            break;
        }
    }
    if (i < n) {
        base[i].mUsed = 0;
    }
}


typedef struct AveTask {
    /* 0x000 */ s32 mUsed;
    /* 0x004 */ s32 mId;
    /* 0x008 */ u8 mThread[0x318];   /* an OSThread */
    /* 0x320 */ s32 mArg;
    /* 0x324 */ s32 mStackSize;
    /* 0x328 */ s32 mStack;
    /* 0x32C */ u8 unk32C[4];
} AveTask;


/* Start a task on a free thread slot; its id goes to *id. */
s32 AT_CreateTask(s32 arg0, s32 *id) {
    s32 i;
    AveTask *tasks = (AveTask *)lbl_804D8B44;

    for (i = 0; i < lbl_804D8B40; i++) {
        if (tasks[i].mUsed == 0) {
            break;
        }
    }
    if (i >= lbl_804D8B40) {
        return -1;
    }
    tasks[i].mArg = arg0;
    if (OSCreateThread(((AveTask *)lbl_804D8B44)[i].mThread, entryPoint, 0,
                       ((AveTask *)lbl_804D8B44)[i].mStack + ((AveTask *)lbl_804D8B44)[i].mStackSize,
                       ((AveTask *)lbl_804D8B44)[i].mStackSize, lbl_804D6AD8, 1) == 1) {
        ((AveTask *)lbl_804D8B44)[i].mUsed = 1;
        *id = ((AveTask *)lbl_804D8B44)[i].mId;
        return 0;
    }
    return -1;
}



s32 entryPoint(void) {
    u32 self;
    u16 n;
    AveThreadSlot *base;
    s32 i;

    self = OSGetCurrentThread();
    n = lbl_804D8B40;
    base = (AveThreadSlot *)lbl_804D8B44;
    for (i = 0; i < n; i++) {
        if (self == base[i].mThread) {
            break;
        }
    }
    if (i >= n) {
        return 0;
    }
    base[i].mFunc(&base[i]);
    return 0;
}
