/* AVE-TCP: dix (m2c draft; see docs/avetcp.md).
 * NONMATCHING: m2c draft. */
#include "avetcp/avetcp.h"

/* still largely m2c output: fields are reached by offset */
#define FIELD(expr, type_ptr, offset) (((type_ptr)(expr))[(offset) / sizeof(*(type_ptr)0)])
#define FIELD_B(expr, type_ptr, offset) (*(type_ptr)((s8*)(expr) + (offset)))

extern s16 ArpProbeIfn;
extern s16 ArpProbeTimeout;
extern s16 ArpProbeAh;
extern s16 ArpProbePhase;
extern s16 lbl_804D8BEC;
extern u8 * lbl_804D8BE4;
extern u8 * lbl_804D8BE8;
extern u8 AT_ArpParam[];
extern u8 ArpProbeAddress[4];
extern void (*ArpProbeNotify)(s32 status, u8 *info); /* the link-up callback */

s16 AT_LinkUpStatus();
s32 AT_DIX_Init();
s32 AT_DIX_Term();
s32 AT_ARP_Unassign();
s32 AT_ARP_Assign();
s16 AT_GC_CheckCfgFlag();
s32 AT_memcmp();
s32 AT_memset();
s32 AT_VP_SetVptrLocal();
s32 AT_VP_FreeBuffs();
void * AT_VP_AllocBuffs();
s16 AT_DL_RawSend();
s16 AT_DL_Get_MacAddress(s16 a, s16 b, u8 *c);
s16 AT_DL_Get_MacAddressLen(s16 a, s16 b);
s32 AT_DL_Close(s16 n, s32 a);
s32 AT_DL_Open(s16 n, s32 a, s16 b, u8 *c);
s32 AT_TASK_ResetTimer();
s32 AT_TASK_SetTimer();
s32 AT_TASK_ResetReceiver();
s32 AT_TASK_SetReceiver();

s32 AT_ARP_ProbeCancel(s16 arg0);
void AT_ARP_ProbeTimer(void);
s32 arp_term(void);
void arp_init(void);
s32 arp_del_addr(s16 arg0, s32 arg1);
s32 arp_add_addr(s16 arg0, s32 arg1);
s32 arp_close(s16 arg0);
s16 arp_resolve(s16 arg0, u8 *arg1, u8 *arg2);
s16 arp_open();
s32 AT_ARP_Init(void);
s32 AT_ARP_Recv();
void AT_ARP_Timer(void);
s16 AT_ARP_Resolve(s16 arg0, u8 *arg1, u8 *arg2);
s32 AT_ARP_Close(s16 n, u8 *addr);
s32 AT_ARP_AddAddr(s16 arg0, s32 arg1);
s16 AT_ARP_Open();
void AT_ARP_PutPending(u8 *arg0, u8 *arg1);
u8 *AT_ARP_AllocPkt(u8 *arg0, u8 *arg1);
s16 AT_ARP_IsNeedReply(u8 *arg0, u8 *arg1, s32 arg2);
s32 AT_ARP_FreeCtrl(s16 arg0);
u8 *AT_ARP_FindCtrlFromIfnIPOnly(u8 *arg0, s16 arg1);
u8 *AT_ARP_SetInfo(s32 arg0, s32 arg1, u8 arg2, u32 arg3, u8 arg4, u32 arg5, s16 arg6);
u8 *AT_ARP_FindMinTtlEntry(s16 arg0);
u8 *AT_ARP_FindFreeEntry(void);
void dix_term(void);
void dix_init(void);

/* An ARP cache entry (0x20 bytes) in AT_ArpParam's table. */
typedef struct {
    s16 mUsed;    /* 0x00 */
    s16 mIf;      /* 0x02 */
    s16 m4;       /* 0x04 */
    s16 mH;       /* 0x06 */
    s16 mIdx;     /* 0x08 */
    s16 mA;       /* 0x0A */
    s16 mC;       /* 0x0C */
    u8 mHwLen;    /* 0x0E */
    u8 mPLen;     /* 0x0F */
    s16 m10;      /* 0x10 */
    u8 mHw[6];    /* 0x12 */
    u8 mProto[4]; /* 0x18 */
    s32 m1C;      /* 0x1C */
} ArpEnt;
/* An address entry (0x18 bytes) in AT_ArpParam's second table. */
typedef struct {
    s16 mUsed;    /* 0x00 */
    u8 pad2[3];
    u8 mLen;      /* 0x05 */
    u8 pad6[0x12 - 6];
    u8 mAddr[6];  /* 0x12 */
} ArpAddr;
typedef struct {
    s16 mAddrCount; /* 0x00 */
    s16 mCount;   /* 0x02 */
    u8 pad4[0x10 - 4];
    ArpAddr *mAddrs; /* 0x10 */
    ArpEnt *mTable; /* 0x14 */
} ArpGlob;
/* An ARP packet's fields, located (AT_ARP_Recv) or allocated (AT_ARP_AllocPkt). */
typedef struct {
    u8 *mHdr;
    u8 *mSha;
    u8 *mSpa;
    u8 *mTha;
    u8 *mTpa;
} ArpParts;

/* An ARP cache entry (0x18 bytes) of AT_ArpParam's address table. */
typedef struct ArpCache {
    s16 mUsed;     /* 0x00: 1 while resolving */
    s16 mTimer;    /* 0x02 */
    u8 pad4;
    u8 mLen;       /* 0x05 */
    u8 pad6[2];
    u8 *mPending;  /* 0x08 */
    u8 mHw[6];     /* 0x0C */
    u8 mAddr[6];   /* 0x12 */
} ArpCache;
typedef struct {
    s16 mAddrCount;  /* 0x00 */
    s16 mCount;      /* 0x02 */
    u8 pad4[6];
    s16 mTimeoutA;   /* 0x0A */
    s16 mTimeoutB;   /* 0x0C */
    u8 padE[2];
    ArpCache *mAddrs; /* 0x10 */
    ArpEnt *mTable;   /* 0x14 */
} ArpCacheGlob;

static inline ArpEnt *ArpCacheIf(ArpCacheGlob *g, s16 n) {
    s16 ok;

    if (n >= 0 && n < g->mCount) {
        ok = 1;
    } else {
        ok = -1;
    }
    if (ok >= 0) {
        return &g->mTable[n];
    }
    return NULL;
}

/* Closes ARP socket n, if it is open. */
static inline void ArpClose(ArpCacheGlob *g, s16 n) {
    s16 ok;
    ArpEnt *e;
    ArpEnt *tab = g->mTable;

    if (n >= 0 && n < g->mCount) {
        ok = 1;
    } else {
        ok = -1;
    }
    if (ok >= 0) {
        e = &tab[n];
    } else {
        e = NULL;
    }
    if (e != NULL && e->mUsed != 0) {
        AT_DL_Close(e->mIf, e->mH);
        AT_ARP_FreeCtrl(n);
    }
}

static inline ArpEnt *ArpFind(ArpGlob *g, s16 ifn, s16 h) {
    ArpEnt *e;
    s16 i;

    if (ifn < 0) {
        return NULL;
    }
    e = g->mTable;
    for (i = 0; i < g->mCount; i++, e++) {
        if (e->mUsed == 1 && e->mIf == ifn && e->mH == h) {
            return e;
        }
    }
    return NULL;
}

static inline s16 ArpCheck(u8 *pkt, ArpEnt *e) {
    s16 r;

    if (AT_memcmp(pkt, &e->mA, 6) == 0 && (*(u16 *)(pkt + 6) == 1 || *(u16 *)(pkt + 6) == 2)) {
        r = 1;
    } else {
        r = -1;
    }
    return r;
}

static inline ArpAddr *ArpFindAddr(ArpGlob *g, u8 len, u8 *addr) {
    s16 n;
    ArpAddr *a;

    n = g->mAddrCount;
    for (a = g->mAddrs; n > 0; n--, a++) {
        if (a->mLen == len && a->mUsed != 0 && AT_memcmp(a->mAddr, addr, a->mLen) == 0) {
            return a;
        }
    }
    return NULL;
}

static inline ArpCache *ArpCacheFind(ArpCacheGlob *g, u8 len, u8 *addr) {
    ArpCache *c;
    s16 k;

    c = g->mAddrs;
    for (k = g->mAddrCount; k > 0; k--, c++) {
        if (c->mLen == len && c->mUsed != 0 && AT_memcmp(c->mAddr, addr) == 0) {
            return c;
        }
    }
    return NULL;
}

/* Sends an ARP reply for e's address to addr. */
static inline void ArpSendReply(ArpEnt *e, u8 *addr) {
    ArpParts pk;
    u8 *b;

    b = AT_ARP_AllocPkt((u8 *)&pk, (u8 *)e);
    if (b != NULL) {
        *(s16 *)(pk.mHdr + 6) = 1;
        AT_memcpy(pk.mSha, e->mHw, e->mHwLen);
        AT_memcpy(pk.mSpa, e->mProto, e->mPLen);
        AT_memset(pk.mTha, 0, e->mHwLen);
        AT_memcpy(pk.mTpa, addr, e->mPLen);
        AT_DL_RawSend(e->mIf, e->mH, 1, NULL, b);
        if (b != NULL) {
            AT_VP_FreeBuffs(b);
        }
    }
}

/* A queued address entry (0x0C bytes) in AT_ArpParam's pending pool. */
typedef struct ArpPend {
    struct ArpPend *mNext; /* 0x00 */
    s16 mUsed;             /* 0x04 */
    u8 mAddr[4];           /* 0x06 */
} ArpPend;
typedef struct {
    s16 mAddrCount;  /* 0x00 */
    s16 mCount;      /* 0x02 */
    u8 pad4[4];
    s16 mPendCount;  /* 0x08 */
    u8 padA[0x14 - 0xA];
    ArpEnt *mTable;  /* 0x14 */
    ArpPend *mPend;  /* 0x18 */
} ArpPendGlob;

static inline s16 ArpIfValid(ArpPendGlob *g, s16 n) {
    if (n >= 0 && n < g->mCount) {
        return 1;
    }
    return -1;
}

static inline ArpEnt *ArpIfGet(ArpPendGlob *g, s16 n) {
    if (ArpIfValid(g, n) >= 0) {
        return &g->mTable[n];
    }
    return NULL;
}

static inline ArpPend *ArpPendAlloc(ArpPendGlob *g) {
    ArpPend *a;
    s16 c;

    a = g->mPend;
    c = g->mPendCount;
    while (c > 0) {
        if (a->mUsed == 0) {
            a->mUsed = 1;
            a->mNext = NULL;
            AT_memset(a->mAddr, 0, 4);
            return a;
        }
        c--;
        a++;
    }
    return NULL;
}

void dix_term(void) {
    AT_DIX_Term();
}



void dix_init(void) {
    AT_DIX_Init();
}
