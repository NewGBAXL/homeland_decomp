/* AVE-TCP: unk_800736C0 (m2c draft; see docs/avetcp.md). Names are placeholders.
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
extern u8 fn_80074D74[];
extern u8 fn_80074F00[];
extern u8 fn_800750C0[];
extern u8 fn_8007520C[];
extern u8 fn_80075638[];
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
s32 fn_8007614C();
s32 fn_800781F4();
s32 fn_8007FC38();
s32 fn_800A1C18();
s16 fn_800A1C1C();
s32 fn_800A4730();
s16 fn_800A4738();
s32 fn_800A589C();
s16 fn_800A58C0();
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

u8 *fn_800736C0(u8 *arg0, u8 *arg1, u8 *arg2);
s32 fn_80073840(u8 *arg0);
void fn_800738A0(u32 arg0);
s32 fn_800738D8(s32 arg0);
s32 fn_80073924(void);
s32 fn_800739C0(void);
void fn_80073DB4(u8 *arg0);
void fn_80073DF8(u8 *arg0);
void fn_80073E4C(u8 *arg0);
void fn_80073E7C(u32 arg0, s32 arg1, s32 arg2);
void fn_80073F28(u32 arg0);
void fn_80074084(u32 arg0);
s32 fn_800740D4(s32 *id);
void fn_80074188(void);
void fn_800741A8(void);
void fn_800741C8(u32 arg0);
s32 fn_80074290(s32 *id);
void fn_8007439C(u8 *arg0);
void fn_800743CC(s32 arg0);
void fn_800744C0(u8 *arg0);
void fn_80074508(void);
void fn_80074528(void);
void fn_80074548(void);
void fn_8007456C(s32 arg0);
void fn_800745A8(void);
void fn_800745C8(u32 arg0);
s32 fn_80074614(s32 arg0, s32 *id);
s32 fn_800746F8(void);
void fn_80074774(void);
s32 fn_80074794(u8 *arg0, u8 *arg1, u32 arg2);
void fn_80074880(void);
void fn_800748A0(void);
void fn_800748C0(void);
void fn_800748E0(void);
void fn_80074900(void);
s32 fn_80074920(const void* a, const void* b, u32 n);
void fn_80074940(void* dst, s32 c, u32 n);
s32 fn_80074980(u8 *arg0);
void fn_80074A08(u8 *arg0);
s32 fn_80074BAC(u8 *arg0, u8 *arg1);
s32 fn_80074BD8(u8 *arg0, s32 arg1);
void fn_80074C90(void);
void fn_80074C94(u8 *arg0);
void fn_80074CA4(u8 *arg0);
void fn_80074CDC(void);
void fn_80074CE0(s32 arg0);
void fn_80074D04(u8 *arg0);

u8 *fn_800736C0(u8 *arg0, u8 *arg1, u8 *arg2) {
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

s32 fn_80073840(u8 *arg0) {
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

void fn_800738A0(u32 arg0) {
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

s32 fn_800738D8(s32 arg0) {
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
s32 fn_80073924(void) {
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
    fn_800A4730();
    fn_800A1C18();
    fn_800A589C();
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
s32 fn_800739C0(void) {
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
    if ((s16)fn_800A58C0() < 0) {
        return -1;
    }
    if ((s16)fn_800A1C1C() < 0) {
        return -1;
    }
    if ((s16)fn_800A4738(0) < 0) {
        return -1;
    }
    return 0;
}

void fn_80073DB4(u8 *arg0) {
    s64 t = OSGetTime();
    *(u32 *)arg0 = t / (*(u32 *)0x800000F8 >> 2);
}

void fn_80073DF8(u8 *arg0) {
    s64 t = OSGetTime();
    *(u32 *)arg0 = t / ((*(u32 *)0x800000F8 >> 2) / 1000);
}

void fn_80073E4C(u8 *arg0) {
    *(u32 *)arg0 = OSGetTick();
}

void fn_80073E7C(u32 arg0, s32 arg1, s32 arg2) {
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
        fn_80074960((void*)(arg1), (const void*)((u8 *) msg + 4), (u32)(arg2));
        *msg = 0;
    }
}

void fn_80073F28(u32 arg0) {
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
            fn_80074960(temp_r30 + 0x2C, 0, 0 /* arity */);
            OSSendMessage(temp_r31 + 8, temp_r30 + 0x28, 0);
        }
    }
}

void fn_80074084(u32 arg0) {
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
s32 fn_800740D4(s32 *id) {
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

void fn_80074188(void) {
    OSUnlockMutex();
}

void fn_800741A8(void) {
    OSLockMutex();
}

void fn_800741C8(u32 arg0) {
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
s32 fn_80074290(s32 *id) {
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

void fn_8007439C(u8 *arg0) {
    *(s32 *)arg0 = OSGetCurrentThread();
}

/* A sleeping thread's slot (0x30 bytes): its alarm, the thread, in use. */
/* Sleeps the calling thread for ms milliseconds, on an OS alarm. */
void fn_800743CC(s32 ms) {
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
    OSSetAlarm(slot->mAlarm, ms * (*(u32 *)0x800000F8 / 4 / 1000), fn_800744C0);
    OSSuspendThread(slot->mThread);
    OSRestoreInterrupts(level);
}

typedef struct AveThreadHolder {
    u8 pad0[0x28];
    s32 mThread;
    s32 mActive;
} AveThreadHolder;

void fn_800744C0(u8 *arg0) {
    AveThreadHolder *h = (AveThreadHolder *) arg0;

    if (OSIsThreadTerminated(h->mThread) == 0) {
        OSResumeThread(h->mThread);
    }
    h->mActive = 0;
}

void fn_80074508(void) {
    OSYieldThread();
}

void fn_80074528(void) {
    OSResumeThread();
}

void fn_80074548(void) {
    OSGetCurrentThread();
    OSSuspendThread();
}

void fn_8007456C(s32 arg0) {
    if (OSIsThreadTerminated() == 0) {
        OSCancelThread(arg0);
    }
}

void fn_800745A8(void) {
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

void fn_800745C8(u32 arg0) {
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
s32 fn_80074614(s32 arg0, s32 *id) {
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
    if (OSCreateThread(((AveTask *)lbl_804D8B44)[i].mThread, fn_800746F8, 0,
                       ((AveTask *)lbl_804D8B44)[i].mStack + ((AveTask *)lbl_804D8B44)[i].mStackSize,
                       ((AveTask *)lbl_804D8B44)[i].mStackSize, lbl_804D6AD8, 1) == 1) {
        ((AveTask *)lbl_804D8B44)[i].mUsed = 1;
        *id = ((AveTask *)lbl_804D8B44)[i].mId;
        return 0;
    }
    return -1;
}

s32 fn_800746F8(void) {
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

void fn_80074774(void) {
    strcat();
}

s32 fn_80074794(u8 *arg0, u8 *arg1, u32 arg2) {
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

void fn_80074880(void) {
    strncmp();
}

void fn_800748A0(void) {
    strcmp();
}

void fn_800748C0(void) {
    strcpy();
}

void fn_800748E0(void) {
    strlen();
}

void fn_80074900(void) {
    memmove();
}

s32 fn_80074920(const void* a, const void* b, u32 n) {
    return memcmp(a, b, n);
}

void fn_80074940(void* dst, s32 c, u32 n) {
    memset(dst, c, n);
}


void fn_80074960(void* dst, const void* src, u32 size) {
    memcpy(dst, src, size);
}

s32 fn_80074980(u8 *arg0) {
    u8 *temp_r31;

    temp_r31 = FIELD(arg0, u8 **, 0xC);
    if ((fn_8007614C() != 0) || ((u8) *temp_r31 == 4)) {
        FIELD(arg0, s16 *, 8) = 0;
        return -1;
    }
    if ((s16) FIELD(arg0, s16 *, 8) != 0) {
        return -2;
    }
    if ((u8) FIELD(arg0, u8 *, 0) != 5) {
        return 1;
    }
    return 0;
}

// IPV6CP's FSM definition (lbl_804A06A0): name, protocol, timers, callbacks, option sets.
typedef struct Ip6cpTmpl {
    u32 w[6];
} Ip6cpTmpl;

typedef struct Ip6cpOptSet {
    s16 mCount;
    Ip6cpTmpl mWant;
    Ip6cpTmpl mAllow;
} Ip6cpOptSet;

typedef struct Ip6cpFsmDef {
    void *mName;
    u16 mProto;
    s16 mMaxCode;
    s8 m8;
    s8 m9;
    s8 mA;
    s8 mB;
    s32 mTimeout;
    void *mFuncs[11];
    Ip6cpOptSet mLocal;
    Ip6cpOptSet mPeer;
} Ip6cpFsmDef;

void fn_80074A08(u8 *arg0) {
    u8 *gb = (u8 *)lbl_80175F68;
    Ip6cpFsmDef *d = (Ip6cpFsmDef *)lbl_804A06A0;
    u8 *fsm = arg0 + 0xD4;

    d->mName = (void *)lbl_804D9F08;
    d->mProto = 0x8057;
    d->mMaxCode = 0xFE;
    d->m8 = 4;
    d->m9 = 5;
    d->mA = 5;
    d->mB = 5;
    d->mTimeout = 0xBB8;
    d->mFuncs[0] = (void *)fn_80074C90;
    d->mFuncs[1] = (void *)fn_80074D04;
    d->mFuncs[2] = (void *)fn_80074C94;
    d->mFuncs[3] = (void *)fn_80074CA4;
    d->mFuncs[4] = (void *)fn_80074CDC;
    d->mFuncs[5] = (void *)fn_80074CE0;
    d->mFuncs[6] = (void *)fn_80075638;
    d->mFuncs[7] = (void *)fn_8007520C;
    d->mFuncs[8] = (void *)fn_800750C0;
    d->mFuncs[9] = (void *)fn_80074F00;
    d->mFuncs[10] = (void *)fn_80074D74;
    FIELD(arg0, u8 **, 0xE0) = arg0;
    FIELD(fsm, void **, 0x2C) = d;
    FIELD(fsm, void **, 0x30) = &d->mLocal;
    d->mLocal.mWant = *(Ip6cpTmpl *)gb;
    d->mLocal.mCount = lbl_804D6AE0;
    d->mPeer.mWant = *(Ip6cpTmpl *)gb;
    d->mPeer.mAllow = *(Ip6cpTmpl *)gb;
    d->mPeer.mCount = lbl_804D6AE0;
    fn_800781F4(fsm);
}

s32 fn_80074BAC(u8 *arg0, u8 *arg1) {
    FIELD(arg1, s16 *, 4) &= 0xFFFFFFFB;
    FIELD(arg1, s16 *, 0) &= 0xFFFFFFFB;
    FIELD(arg1, s16 *, 0x1C) = (s16) (FIELD(arg1, s16 *, 0x1C) & 0xFFFFFFFB);
    return 0;
}

s32 fn_80074BD8(u8 *arg0, s32 arg1) {
    s32 sp18;
    s32 sp14;
    s32 sp10;

    fn_80074940(&sp18, 0xFF, 8);
    if (fn_80074920((void *) arg1, &sp18, 8) != 0) {
        fn_80074960((void*)((u8*)&sp14), (const void*)(arg1), (u32)(4));
        fn_80074960((void*)((u8*)&sp10), (const void*)(arg1 + 4), (u32)(4));
        FIELD(arg0, s32 *, 8) = sp14;
        FIELD(arg0, s32 *, 0xC) = sp10;
        FIELD(arg0, s16 *, 4) |= 2;
    } else {
        FIELD(arg0, s32 *, 8) = 0;
        FIELD(arg0, s32 *, 0xC) = 0;
        FIELD(arg0, s16 *, 4) &= 0xFFFFFFFD;
    }
    return 0;
}

void fn_80074C90(void) {

}

void fn_80074C94(u8 *arg0) {
    FIELD(arg0, s8 *, 0xA) = 0;
    FIELD(arg0, s8 *, 0xB) = 0;
}

void fn_80074CA4(u8 *arg0) {
    s32 unused0; /* frame filler */
    s32 unused1; /* frame filler */
    fn_8007FC38(arg0 + 0x10);
    *arg0 = 5;
}

void fn_80074CDC(void) {

}

void fn_80074CE0(s32 arg0) {
    fn_8007FC38(arg0 + 0x10);
}

void fn_80074D04(u8 *arg0) {
    typedef struct { s32 w[6]; } W6;
    u8 *p = *(u8 **)(arg0 + 0x30);

    *(W6 *)(p + 0x1C) = *(W6 *)(p + 4);
    *(s32 *)(p + 0x28) = *(s32 *)(p + 0x3C);
    *(s32 *)(p + 0x2C) = *(s32 *)(p + 0x40);
    *(s16 *)(p + 0) |= *(s16 *)(p + 4);
    *(s16 *)(p + 0x50) = 0;
    *(s16 *)(p + 0x34) |= *(s16 *)(p + 0x38);
}
