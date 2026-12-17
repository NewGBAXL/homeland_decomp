/* AVE-TCP: ppp_task (m2c draft; see docs/avetcp.md).
 * NONMATCHING: m2c draft. */
#include "avetcp/avetcp.h"
#include "ppp_api.h"
#include "ppp_task.h"

/* The saved TCP/IP headers (0x84 bytes), copied as one struct. */
typedef struct VjSave {
    u32 w[0x21];
} VjSave;

/* still largely m2c output: fields are reached by offset */
#define FIELD(expr, type_ptr, offset) (((type_ptr)(expr))[(offset) / sizeof(*(type_ptr)0)])
#define FIELD_B(expr, type_ptr, offset) (*(type_ptr)((s8*)(expr) + (offset)))

s32 AT_PPP_TASK_UnAssign();
s32 AT_PPP_TASK_Assign();
s32 AT_GetCurrentMiliSec();
s32 AT_SignalSemaphore();
s32 AT_WaitSemaphore();
s32 AT_WaitTaskWithMiliSec();
s32 AT_memcmp();
s32 ppp_close_sub();
s32 ppp_open_sub();
u16 PP_cksum();
s32 PP_ntohip();
s8 ** PP_htonip();
s8 ** PP_pushdown();
u16 PP_pullup();
u16 PP_len_p();
u8 * PP_put16();
s32 AT_PPP_Recv();

s32 PP_slhc_compress(u8 *arg0, s8 ***arg1, s16 arg2);
void PP_slhc_free(u32 arg0);
s32 *PP_slhc_init(s16 arg0, s16 arg1);
void AT_PPP_TASK_Term(void);
s32 AT_PPP_TASK_Init(void);
s32 PP_TimerDriverInitialize(void);
void AT_PppTimerTaskFunc(void);
void PP_timerproc(void);
void PP_set_timer(u8 *arg0, s32 arg1);
void PP_stop_timer(u8 *arg0);
void PP_start_timer(u8 *arg0);
u32 PP_ntohtcp(u8 *arg0, u8 *arg1);
u16 **PP_htontcp(u8 *arg0, s32 arg1, u8 *arg2);

/* VJ compression state (RFC 1144's struct slcompress). */
typedef struct VjCstate {
    /* 0x00 */ u8 mId;
    /* 0x04 */ struct VjCstate* mNext;
    /* 0x08 */ u8 unk8[0x84];
} VjCstate;

typedef struct VjComp {
    /* 0x000 */ VjCstate* mTstate; /* the send states (a ring) */
    /* 0x004 */ VjCstate* mRstate; /* the receive states */
    /* 0x008 */ u8 mTslotLimit;
    /* 0x009 */ u8 mRslotLimit;
    /* 0x00A */ u8 mLastRecv;
    /* 0x00B */ u8 mLastXmit;
    /* 0x00C */ u8 mFlags;
    /* 0x00D */ u8 unkD[0x2B];
    /* 0x038 */ VjCstate mRstates[16];
    /* 0x8F8 */ VjCstate mTstates[16];
} VjComp;

extern TimerTask AT_PppTaskParam; /* defined at the end: MWCC addresses file-defined .bss above a function from the section base */
static s32 Timer_list_top;

void AT_PPP_TASK_Term(void) {
    AT_PPP_TASK_UnAssign(&AT_PppTaskParam);
}



s32 AT_PPP_TASK_Init(void) {
    AT_PPP_TASK_Assign(&AT_PppTaskParam);
    return 0;
}



s32 PP_TimerDriverInitialize(void) {
    Timer_list_top = 0;
    return 0;
}



void AT_PppTimerTaskFunc(void) {
loop_1:
    if ((s16) PPP_CloseRequest != 0) {
        AT_WaitSemaphore(FIELD(&AT_PppTaskParam, s32 *, 0));
        ppp_close_sub();
        AT_SignalSemaphore(FIELD(&AT_PppTaskParam, s32 *, 0));
        goto loop_1;
    }
    if ((s16) PPP_OpenRequest != 0) {
        AT_WaitSemaphore(FIELD(&AT_PppTaskParam, s32 *, 0));
        ppp_open_sub();
        AT_SignalSemaphore(FIELD(&AT_PppTaskParam, s32 *, 0));
        goto loop_1;
    }
    AT_WaitTaskWithMiliSec(FIELD(&AT_PppTaskParam, s16 *, 8));
    if ((s16) PPP_Executing == 0) {
        goto loop_1;
    }
    PP_timerproc();
    goto loop_1;
}



void PP_timerproc(void) {
    s32 sp8;
    u8 temp_r5;
    u8 *var_r31;

    AT_WaitSemaphore(AT_PppTaskParam.mLock);
    AT_PPP_Recv();
    AT_GetCurrentMiliSec(&sp8);
    var_r31 = (u8 *) (Timer_list_top);
loop_9:
    if (var_r31 != NULL) {
        temp_r5 = *(u8 *)(var_r31 + 0x18);
        if ((temp_r5 == 1) && ((u32) (sp8 - *(s32 *)(var_r31 + 0xC)) > (u32) *(u32 *)(var_r31 + 8))) {
            if ((var_r31 != NULL) && (temp_r5 == 1)) {
                *(u8 *)(var_r31 + 0x18) = 0U;
            }
            *(u8 *)(var_r31 + 0x18) = 2U;
            if (((s32 (*)(s32)) FIELD(var_r31, s32 (**)(s32), 0x10)) != NULL) {
                *(u8 *)(var_r31 + 0x18) = 0U;
                FIELD(var_r31, s32 (**)(s32), 0x10)(*(s32 *)(var_r31 + 0x14));
            }
        }
        var_r31 = FIELD(var_r31, u8 **, 0);
        goto loop_9;
    }
    AT_SignalSemaphore(AT_PppTaskParam.mLock);
}


/* A free-list node (the next pointer first, a busy flag at 0x18). */
typedef struct VjNode {
    /* 0x00 */ struct VjNode* mNext;
    /* 0x04 */ s32 m4;
    /* 0x08 */ u8 unk8[0x10];
    /* 0x18 */ u8 mBusy;
} VjNode;


void PP_set_timer(u8 *arg0, s32 arg1) {
    VjNode* n = (VjNode*)arg0;
    VjNode* p;

    if (n == NULL) {
        return;
    }
    n->m4 = arg1;
    if (*(VjNode**)&Timer_list_top == NULL) {
        *(VjNode**)&Timer_list_top = n;
        n->mNext = NULL;
    } else {
        for (p = *(VjNode**)&Timer_list_top; p->mNext != NULL; p = p->mNext) {
            if (p == n) {
                n->mBusy = 0;
                return;
            }
        }
        p->mNext = n;
        n->mNext = NULL;
    }
    n->mBusy = 0;
}



/* Stops timer arg0 if it is running.
 * NONMATCHING (88%): the original branches over a blr (beq +8; blr) where
 * this gives bnelr. Nested or combined ifs, else-return, goto, do/while,
 * a switch and an inline helper all give bnelr or worse. The same
 * bCC +8; b shape shows in dhcp_timer and AT_DIX_Open. */
void PP_stop_timer(u8 *arg0) {
    if (arg0 != NULL) {
        if (arg0[0x18] == 1) {
            arg0[0x18] = 0;
        }
    }
}


typedef struct PppTimer {
    u8 pad0[4];
    u32 mPeriod;
    u32 mLeft;
    u8 mTask[4];
    u32 mTaskOn;
    u8 pad14[4];
    u8 mOn;
} PppTimer;

static inline void PppTimerStop(PppTimer *t) {
    if (t != NULL) {
        if (t->mOn == 1) {
            t->mOn = 0;
        }
    }
}


void PP_start_timer(u8 *arg0) {
    PppTimer *t = (PppTimer *) arg0;

    if (t != NULL) {
        if (t->mOn == 1) {
            PppTimerStop(t);
        }
        if (t->mPeriod != 0U) {
            t->mLeft = t->mPeriod;
            if (t->mLeft == 0U) {
                t->mLeft = 1U;
            }
            AT_GetCurrentMiliSec(t->mTask);
            if (t->mTaskOn != 0U) {
                t->mOn = 1;
            }
        }
    }
}

TimerTask AT_PppTaskParam;
