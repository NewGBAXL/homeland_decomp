/* AVE-TCP: arp (m2c draft; see docs/avetcp.md).
 * NONMATCHING: m2c draft. */
#include "avetcp/avetcp.h"
#include "arp.h"

/* still largely m2c output: fields are reached by offset */
#define FIELD(expr, type_ptr, offset) (((type_ptr)(expr))[(offset) / sizeof(*(type_ptr)0)])
#define FIELD_B(expr, type_ptr, offset) (*(type_ptr)((s8*)(expr) + (offset)))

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
s16 AT_DL_Open(s16 n, s32 a, s16 b, u8 *c);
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

u8 AT_ArpParam[0x28];
static s16 ArpProbeIfn;
static u8 ArpProbeAddress[4];
static void (*ArpProbeNotify)(s32 status, u8 *info); /* the link-up callback */
static s16 ArpProbeTimeout;
static s16 ArpProbeAh;
static s16 ArpProbePhase;
static u8 * arp_ctrl_293;
static u8 * arp_entry_294;
static s16 timeout_295;

s32 AT_ARP_ProbeCancel(s16 arg0) {
    s16 temp_r31;
    s16 var_r0;
    u8 *var_r4;

    if ((s16) ArpProbePhase == 3) {
        AT_TASK_ResetTimer(AT_ARP_ProbeTimer);
        return -9;
    }
    if (arg0 != (s16) ArpProbeIfn) {
        return -2;
    }
    if ((s16) ArpProbePhase != 2) {
        if ((s16) ArpProbePhase < 2) {

        }
    } else {
        temp_r31 = ArpProbeAh;
        if ((temp_r31 >= 0) && (temp_r31 < (s16) FIELD(AT_ArpParam, s16 *, 2))) {
            var_r0 = 1;
        } else {
            var_r0 = -1;
        }
        if (var_r0 >= 0) {
            var_r4 = (u8 *) (FIELD(AT_ArpParam, s32 *, 0x14) + (temp_r31 << 5));
        } else {
            var_r4 = NULL;
        }
        if ((var_r4 != NULL) && ((s16) FIELD(var_r4, s16 *, 0) != 0)) {
            AT_DL_Close(FIELD(var_r4, s16 *, 2), FIELD(var_r4, s16 *, 6));
            AT_ARP_FreeCtrl(temp_r31);
        }
    }
    ArpProbeNotify(-0xA, 0);
    ArpProbePhase = 3;
    AT_TASK_ResetTimer(AT_ARP_ProbeTimer);
    return 0;
}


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


/* Polled every 200 ms while bringing the link up: waits for the Ethernet
 * link, opens the ARP socket and announces our address (gratuitous ARP),
 * then waits for the answer; reports to ArpProbeNotify. */
void AT_ARP_ProbeTimer(void) {
    ArpCacheGlob *g = (ArpCacheGlob *)AT_ArpParam;
    ArpParts pk;
    u8 zero[6];
    s16 id;
    s16 n;
    ArpEnt *e;
    u8 *b;

    switch ((s16)ArpProbePhase) {
    case 0:
        timeout_295 = 0xFA0;
        ArpProbePhase = 1;
    case 1:
        if (AT_LinkUpStatus() == 1) {
            n = AT_ARP_Open(ArpProbeIfn, -1, 1, 0x800, -1, 0, 4, ArpProbeAddress);
            if (n < 0) {
                ArpProbeNotify(-2, NULL);
                ArpProbePhase = 3;
                return;
            }
            ArpProbeAh = n;
            e = ArpCacheIf(g, n);
            arp_ctrl_293 = (u8 *)e;
            if (e == NULL) {
                ArpProbeNotify(-0x113, NULL);
                ArpClose(g, ArpProbeAh);
                ArpProbePhase = 3;
                return;
            }
            AT_memset(zero, 0, 6);
            arp_entry_294 = AT_ARP_SetInfo(ArpProbeIfn, ((ArpEnt *)arp_ctrl_293)->m4, ((ArpEnt *)arp_ctrl_293)->mPLen, (u32)ArpProbeAddress,
                                       ((ArpEnt *)arp_ctrl_293)->mHwLen, (u32)zero, 1);
            FIELD(arp_entry_294, s32 *, 8) = 0;
            e = (ArpEnt *)AT_ARP_FindCtrlFromIfnIPOnly((u8 *)&id, ArpProbeIfn);
            if (id != 0xFFFF && e != NULL) {
                b = AT_ARP_AllocPkt((u8 *)&pk, (u8 *)e);
                if (b != NULL) {
                    *(s16 *)(pk.mHdr + 6) = 1;
                    AT_memcpy(pk.mSpa, e->mProto, e->mPLen);
                    AT_memcpy(pk.mTpa, e->mProto, e->mPLen);
                    AT_memcpy(pk.mSha, e->mHw, e->mHwLen);
                    AT_DL_RawSend(e->mIf, e->mH, 1, NULL, b);
                    if (b != NULL) {
                        AT_VP_FreeBuffs(b);
                    }
                }
            }
            FIELD(arp_entry_294, s16 *, 2) = g->mTimeoutB;
            timeout_295 = ArpProbeTimeout;
            ArpProbePhase = 2;
            return;
        }
        timeout_295 -= 0xC8;
        if ((s16)timeout_295 <= 0) {
            ArpProbeNotify(-0x113, NULL);
            ArpProbePhase = 3;
        }
        return;
    case 2:
        if (FIELD(arp_entry_294, s16 *, 0) == 2) {
            ArpProbeNotify(1, arp_entry_294 + 0xC);
            ArpClose(g, ArpProbeAh);
            ArpProbePhase = 3;
            return;
        }
        timeout_295 -= 0xC8;
        if ((s16)timeout_295 <= 0) {
            ArpProbeNotify(0, NULL);
            ArpClose(g, ArpProbeAh);
            ArpProbePhase = 3;
        }
        break;
    case 3:
        break;
    }
}



s32 arp_term(void) {
    u8 *p = AT_ArpParam;
    u8 *fill; /* frame filler: the original's frame is 8 bytes bigger */

    AT_TASK_ResetReceiver(0x806);
    AT_TASK_ResetTimer(AT_ARP_Timer);
    AT_ARP_Unassign(p);
    ((s16 *) p)[0] = 0;
    ((s16 *) p)[1] = 0;
    ((s16 *) p)[2] = 0;
    ((s16 *) p)[4] = 0;
    return 0;
}



void arp_init(void) {
    AT_ARP_Init();
}



s32 arp_del_addr(s16 arg0, s32 arg1) {
    return AT_ARP_Close(arg0, (u8 *)arg1);
}



s32 arp_add_addr(s16 arg0, s32 arg1) {
    return AT_ARP_AddAddr(arg0, arg1);
}



/* Close ARP socket n. */
s32 arp_close(s16 n) {
    ArpCacheGlob *g = (ArpCacheGlob *)AT_ArpParam;
    s16 ok;
    ArpEnt *e;
    ArpEnt *tab = g->mTable;
    s32 unused[2]; /* the original left these: they size the frame */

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
    if (e == NULL) {
        return -2;
    }
    if (e->mUsed == 0) {
        return -2;
    }
    AT_DL_Close(e->mIf, e->mH);
    AT_ARP_FreeCtrl(n);
    return 0;
}



s16 arp_resolve(s16 arg0, u8 *arg1, u8 *arg2) {
    return AT_ARP_Resolve(arg0, arg1, arg2);
}



/* A pass-through to AT_ARP_Open (K&R): its arguments go through as ints. */
s16 arp_open(arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7)
    s32 arg0;
    s32 arg1;
    s32 arg2;
    s32 arg3;
    s32 arg4;
    u32 arg5;
    s32 arg6;
    u32 arg7;
{
    return AT_ARP_Open(arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7);
}



s32 AT_ARP_Init(void) {
    s16 n4;
    s16 *size;
    u8 *p2;
    u8 *st;
    s16 n2;
    s16 n3;
    u8 *p1;
    s16 n1;
    u8 *p3;
    u8 *p4;
    s32 off;

    st = AT_ArpParam;
    if (AT_GC_CheckCfgFlag(4) != 0) {
        return -9;
    }
    AT_ARP_Assign(AT_ArpParam);
    n1 = *(s16 *)(st + 0);
    p1 = *(u8 **)(st + 0x10);
    while (n1 > 0) {
        AT_memset(p1, 0, 0x18);
        *(s16 *)p1 = 0;
        n1--;
        *(s32 *)(p1 + 8) = 0;
        p1 += 0x18;
    }
    n2 = *(s16 *)(st + 2);
    p2 = *(u8 **)(st + 0x14);
    while (n2 > 0) {
        AT_memset(p2, 0, 0x20);
        p2 += 0x20;
        n2--;
    }
    n3 = *(s16 *)(st + 4);
    size = (s16 *)(st + 6);
    p3 = *(u8 **)(st + 0x1C);
    off = *(s32 *)(st + 0x20);
    while (n3 > 0) {
        AT_memset(p3, 0, 0x10);
        n3--;
        *(s16 *)(p3 + 8) = *size;
        *(s32 *)(p3 + 0xC) = off;
        p3 += 0x10;
        off += *size;
    }
    n4 = *(s16 *)(st + 8);
    p4 = *(u8 **)(st + 0x18);
    while (n4 > 0) {
        AT_memset(p4, 0, 0xC);
        p4 += 0xC;
        n4--;
    }
    AT_TASK_SetReceiver(0x806, AT_ARP_Recv);
    AT_TASK_SetTimer(0xEA60, 1, AT_ARP_Timer);
    ArpProbePhase = 3;
    return 0;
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


/* ARP input: a packet on interface ifn for entry h. */
s32 AT_ARP_Recv(pkt, len, ifn, h)
    u8 *pkt;
    s16 len;
    s16 ifn;
    s16 h;
{
    ArpGlob *g;
    ArpEnt *e;
    u8 *q;
    u8 *p;
    ArpParts in;
    u8 hw[8];
    ArpParts out;

    g = (ArpGlob *)AT_ArpParam;
    if (len < 8) {
        return -1;
    }
    if (ifn < 0) {
        return -1;
    }
    e = ArpFind(g, ifn, h);
    if (e == NULL) {
        return -1;
    }
    if (ArpCheck(pkt, e) < 0) {
        return -1;
    }
    in.mHdr = pkt;
    p = pkt + 8;
    in.mSha = p;
    p += e->mHwLen;
    in.mSpa = p;
    p += e->mPLen;
    in.mTha = p;
    in.mTpa = p + e->mHwLen;
    if (ArpFindAddr(g, e->mPLen, in.mSpa) != NULL) {
        AT_ARP_SetInfo(e->mIf, e->m4, e->mPLen, (u32)in.mSpa, e->mHwLen, (u32)in.mSha, 2);
    }
    if (*(u16 *)(pkt + 6) == 1 && AT_ARP_IsNeedReply((u8 *)e, (u8 *)&in, (s32)hw) > 0) {
        q = AT_ARP_AllocPkt((u8 *)&out, (u8 *)e);
        if (q != NULL) {
            *(u16 *)(out.mHdr + 6) = 2;
            AT_memcpy(out.mSha, hw, e->mHwLen);
            AT_memcpy(out.mTha, in.mSha, e->mHwLen);
            AT_memcpy(out.mSpa, in.mTpa, e->mPLen);
            AT_memcpy(out.mTpa, in.mSpa, e->mPLen);
            AT_DL_RawSend(e->mIf, h, 0, in.mSha, q);
            if (q != NULL) {
                AT_VP_FreeBuffs(q);
            }
        }
    }
    return 0;
}



void AT_ARP_Timer(void) {
    s16 temp_r0;
    s16 temp_r3;
    s16 var_r30;
    s32 temp_cr0_eq;
    u8 *temp_r3_2;
    u8 *var_r31;

    var_r30 = FIELD(AT_ArpParam, s16 *, 0);
    var_r31 = FIELD(AT_ArpParam, u8 **, 0x10);
loop_13:
    if (var_r30 > 0) {
        if ((s16) FIELD(var_r31, s16 *, 0) != 0) {
            temp_r3 = FIELD(var_r31, s16 *, 2);
            if (temp_r3 != 0) {
                FIELD(var_r31, s16 *, 2) = (s16) (temp_r3 - 1);
            }
            if ((s16) FIELD(var_r31, s16 *, 2) == 0) {
                temp_r0 = FIELD(var_r31, s16 *, 0);
                if ((temp_r0 != 4) && (temp_r0 != 8)) {
                    temp_r3_2 = FIELD(var_r31, u8 **, 8);
                    temp_cr0_eq = temp_r3_2 == NULL;
                    if (temp_cr0_eq == 0) {
                        if (temp_cr0_eq == 0) {
                            FIELD(temp_r3_2, s32 *, 0) = 0;
                            FIELD(FIELD(var_r31, u8 **, 8), s16 *, 6) = 0;
                            FIELD(FIELD(var_r31, u8 **, 8), s16 *, 4) = 0;
                        }
                        FIELD(var_r31, u8 **, 8) = NULL;
                    }
                    FIELD(var_r31, s16 *, 0) = 0;
                    FIELD(var_r31, s16 *, 2) = 0;
                    AT_memset(var_r31 + 0xC, 0, 6);
                    AT_memset(var_r31 + 0x12, 0, 4);
                }
            }
        }
        var_r30 -= 1;
        var_r31 += 0x18;
        goto loop_13;
    }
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


s16 AT_ARP_Resolve(s16 arg0, u8 *arg1, u8 *arg2) {
    ArpCacheGlob *g;
    ArpEnt *e;
    ArpCache *c;
    ArpCache *nc;
    s16 r;
    u8 hw[6];

    g = (ArpCacheGlob *)AT_ArpParam;
    e = ArpCacheIf(g, arg0);
    if (e == NULL) {
        return -2;
    }
    r = 0;
    c = ArpCacheFind(g, e->mPLen, arg1);
    if (c != NULL) {
        c->mTimer = g->mTimeoutA;
        if (c->mUsed != 1) {
            r = AT_DL_RawSend(e->mIf, e->m4, 0, c->mHw, arg2);
        } else {
            if (c->mPending != NULL) {
                if (c->mPending != NULL) {
                    *(s32 *)c->mPending = 0;
                    *(s16 *)(c->mPending + 6) = 0;
                    *(s16 *)(c->mPending + 4) = 0;
                }
                c->mPending = NULL;
            }
            AT_ARP_PutPending((u8 *)c, arg2);
            ArpSendReply(e, arg1);
            c->mTimer = g->mTimeoutB;
        }
    } else {
        AT_memset(hw, 0, 6);
        nc = (ArpCache *)AT_ARP_SetInfo(e->mIf, e->m4, e->mPLen, (u32)arg1, e->mHwLen, (u32)hw, 1);
        AT_ARP_PutPending((u8 *)nc, arg2);
        ArpSendReply(e, arg1);
        nc->mTimer = g->mTimeoutB;
    }
    return r;
}



/* Takes the packet for addr off ARP entry n's waiting list. The walk
 * stops before the last packet (sic), so that one is never matched. */
s32 AT_ARP_Close(s16 n, u8 *addr) {
    ArpCacheGlob *g = (ArpCacheGlob *)AT_ArpParam;
    ArpEnt *tab = g->mTable;
    ArpEnt *e;
    u8 *q;
    u8 *prev;
    s16 ok;
    s16 k;
    s32 unused; /* the original left one: it sizes the frame */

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
    if (e == NULL) {
        return -1;
    }
    if (e->mUsed == 0) {
        return -1;
    }
    if ((u8 *)e->m1C == NULL) {
        return -1;
    }
    q = (u8 *)e->m1C;
    k = 0;
    while (*(u8 **)q != NULL) {
        k++;
        if (FIELD(g, s16 *, 8) <= k) {
            return -1;
        }
        if (AT_memcmp(q + 6, addr, 4) == 0) {
            if ((u8 *)e->m1C == q) {
                e->m1C = (s32)*(u8 **)q;
            } else {
                *(u8 **)prev = *(u8 **)q;
            }
            *(u8 **)q = NULL;
            *(s16 *)(q + 4) = 0;
            return 0;
        }
        prev = q;
        q = *(u8 **)q;
    }
    return -1;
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


s32 AT_ARP_AddAddr(s16 arg0, s32 arg1) {
    ArpPendGlob *g;
    ArpEnt *e;
    ArpPend *a;
    ArpPend *p;
    ArpPend *q;
    s16 i;

    g = (ArpPendGlob *)AT_ArpParam;
    e = ArpIfGet(g, arg0);
    if (e == NULL) {
        return -1;
    }
    if (e->mUsed == 0) {
        return -1;
    }
    a = ArpPendAlloc(g);
    if (a == NULL) {
        return -1;
    }
    AT_memcpy(a->mAddr, (const void *)arg1, 4);
    a->mUsed = 1;
    a->mNext = NULL;
    p = (ArpPend *)e->m1C;
    if (p == NULL) {
        e->m1C = (s32)a;
        return 0;
    }
    i = 0;
    while ((q = p->mNext) != NULL) {
        i++;
        if (g->mPendCount <= i) {
            return -1;
        }
        p = q;
    }
    p->mNext = a;
    return 0;
}



s16 AT_ARP_Open(ifn, a1, a2, a3, hwlen, hw, plen, proto)
    s16 ifn;
    s16 a1;
    s16 a2;
    s16 a3;
    s16 hwlen;
    u8 *hw;
    s16 plen;
    u8 *proto;
{
    ArpEnt *e;
    s16 h;
    s16 i;
    ArpEnt *base;
    s16 r;
    s16 idx;

    if ((s16)AT_GC_CheckCfgFlag(4) == 0) {
        return -0x10D;
    }
    if (ifn < 0) {
        return -1;
    }
    h = AT_DL_Open(ifn, 0x806, plen, proto);
    if (h < 0) {
        return h;
    }
    i = 0;
    e = base = ((ArpGlob *)AT_ArpParam)->mTable;
    while (i < ((ArpGlob *)AT_ArpParam)->mCount) {
        if (e->mUsed == 0) {
            goto found;
        }
        i++;
        e++;
    }
    e = NULL;
found:
    if (e == NULL) {
        AT_DL_Close(ifn, h);
        return -0x10D;
    }
    e->mUsed = 1;
    e->mIf = ifn;
    idx = e - base;
    e->m4 = a1;
    e->mH = h;
    e->mIdx = idx;
    e->mA = a2;
    e->mC = a3;
    if (hwlen < 0) {
        r = AT_DL_Get_MacAddressLen(ifn, h);
        if (r < 0) {
            return -0x10D;
        }
        e->mHwLen = r;
    } else {
        e->mHwLen = hwlen;
    }
    e->mPLen = plen;
    e->m10 = 0;
    if (hw == NULL) {
        if ((s16)AT_DL_Get_MacAddress(ifn, h, e->mHw) < 0) {
            return -0x10D;
        }
    } else {
        AT_memcpy(e->mHw, hw, hwlen);
    }
    AT_memcpy(e->mProto, proto, plen);
    e->m1C = 0;
    return idx;
}



void AT_ARP_PutPending(u8 *arg0, u8 *arg1) {
    u8 **var_r31;
    u8 * var_r27;
    u8 **var_r6;
    s16 var_r26;
    s16 var_r30;
    s16 var_r7;
    s32 var_r25;
    s32 sp10;
    u8 **var_r5;
    s16 temp_r0;
    u8 *temp_r3;
    u8 *temp_r4;

    var_r30 = 0;
    var_r31 = NULL;
    var_r6 = FIELD(AT_ArpParam, u8 ***, 0x1C);
    var_r7 = FIELD(AT_ArpParam, s16 *, 4);
    var_r5 = NULL;
loop_8:
    if (var_r7 > 0) {
        if ((s16) FIELD(var_r6, s16 *, 4) == 0) {
            var_r31 = var_r6;
        } else {
            if (var_r5 == NULL) {
                var_r5 = var_r6;
            } else if ((s16) FIELD(FIELD(var_r6, u8 **, 0), s16 *, 2) < (s16) FIELD(*var_r5, s16 *, 2)) {
                var_r5 = var_r6;
            }
            var_r6 += 0x10;
            var_r7 -= 1;
            goto loop_8;
        }
    }
    if (var_r31 == NULL) {
        temp_r4 = *var_r5;
        temp_r3 = FIELD(temp_r4, u8 **, 8);
        if (temp_r3 != NULL) {
            FIELD(temp_r3, s32 *, 0) = 0;
            FIELD(FIELD(temp_r4, u8 **, 8), s16 *, 6) = 0;
            FIELD(FIELD(temp_r4, u8 **, 8), s16 *, 4) = 0;
        }
        FIELD(temp_r4, u8 **, 8) = NULL;
        var_r31 = var_r5;
    }
    if ((s16) FIELD(var_r31, s16 *, 8) >= (s16) FIELD(arg1, s32 *, 8)) {
        FIELD(var_r31, s16 *, 4) = 1;
        var_r25 = FIELD(var_r31, s32 *, 0xC);
        var_r26 = (s16) FIELD(arg1, s32 *, 4);
        var_r27 = arg1 + (var_r26 * 0xC);
loop_16:
        if (var_r26 > 0) {
            AT_VP_SetVptrLocal(&sp10, var_r25);
            AT_VP_Vmemcpy((BufCursor*)((u8*)&sp10), (BufCursor*)(arg1 + (((var_r26 - 1) * 0xC) + 0x10)), (u32)(*var_r27));
            temp_r0 = *var_r27;
            var_r27 -= 0xC;
            var_r26 -= 1;
            var_r25 += temp_r0;
            var_r30 += temp_r0;
            goto loop_16;
        }
        FIELD(var_r31, s16 *, 6) = var_r30;
        FIELD(var_r31, u8 **, 0) = arg0;
        FIELD(arg0, u8 ***, 8) = var_r31;
    }
}



u8 *AT_ARP_AllocPkt(u8 *arg0, u8 *arg1) {
    s16 temp_r27;
    s32 temp_r29;
    s32 temp_r4;
    s32 temp_r4_2;
    s32 temp_r4_3;
    u8 *temp_r3;

    temp_r27 = (FIELD(arg1, u8 *, 0xE) * 2) + 8 + (FIELD(arg1, u8 *, 0xF) * 2);
    if ((u32) temp_r27 > 0x1CU) {
        return NULL;
    }
    temp_r3 = AT_VP_AllocBuffs();
    if (temp_r3 == NULL) {
        return NULL;
    }
    FIELD(temp_r3, s32 *, 4) = 1;
    FIELD(temp_r3, s32 *, 8) = (s32) temp_r27;
    FIELD(temp_r3, s16 *, 0xC) = temp_r27;
    AT_VP_SetVptrLocal(temp_r3 + 0x10, FIELD(AT_ArpParam, s32 *, 0x24));
    temp_r29 = FIELD(AT_ArpParam, s32 *, 0x24);
    AT_memset(temp_r29, 0, temp_r27);
    AT_memcpy((void*)(temp_r29), (const void*)(arg1 + 0xA), (u32)(6));
    FIELD(arg0, s32 *, 0) = temp_r29;
    temp_r4 = temp_r29 + 8;
    FIELD(arg0, s32 *, 4) = temp_r4;
    temp_r4_2 = temp_r4 + FIELD(arg1, u8 *, 0xE);
    FIELD(arg0, s32 *, 8) = temp_r4_2;
    temp_r4_3 = temp_r4_2 + FIELD(arg1, u8 *, 0xF);
    FIELD(arg0, s32 *, 0xC) = temp_r4_3;
    FIELD(arg0, s32 *, 0x10) = (s32) (temp_r4_3 + FIELD(arg1, u8 *, 0xE));
    return temp_r3;
}



s16 AT_ARP_IsNeedReply(u8 *arg0, u8 *arg1, s32 arg2) {
    s32 *temp_r0;
    s32 *var_r29;
    s16 var_r30;

    if (AT_memcmp(arg0 + 0x18, FIELD(arg1, s32 *, 0x10), FIELD(arg0, u8 *, 0xF)) == 0) {
        AT_memcpy((void*)(arg2), (const void*)(arg0 + 0x12), (u32)(FIELD(arg0, u8 *, 0xE)));
        return 1;
    }
    temp_r0 = FIELD(arg0, s32 **, 0x1C);
    if (temp_r0 != NULL) {
        var_r29 = temp_r0;
        var_r30 = 0;
loop_9:
        if (var_r29 == NULL) {
            goto block_10;
        }
        var_r30 += 1;
        if ((s16) FIELD(AT_ArpParam, s16 *, 8) <= var_r30) {
            return -1;
        }
        if (AT_memcmp(var_r29 + 6, FIELD(arg1, s32 *, 0x10), FIELD(arg0, u8 *, 0xF)) == 0) {
            AT_memcpy((void*)(arg2), (const void*)(arg0 + 0x12), (u32)(FIELD(arg0, u8 *, 0xE)));
            return 1;
        }
        var_r29 = (s32 *) *var_r29;
        goto loop_9;
    }
block_10:
    return -1;
}



/* Frees ARP cache entry n: lets go of the packets waiting on it and
 * clears it. */
s32 AT_ARP_FreeCtrl(s16 n) {
    ArpCacheGlob *g = (ArpCacheGlob *)AT_ArpParam;
    ArpEnt *tab = g->mTable;
    u8 *p;
    u8 *next;
    s16 ok;

    if (n >= 0 && n < g->mCount) {
        ok = 1;
    } else {
        ok = -1;
    }
    if (ok >= 0) {
        tab = &tab[n];
        for (p = (u8 *)tab->m1C; p != NULL; p = next) {
            next = *(u8 **)p;
            *(u8 **)p = NULL;
            *(s16 *)(p + 4) = 0;
        }
        AT_memset(tab, 0, 0x20);
        return 1;
    }
    return -1;
}



u8 *AT_ARP_FindCtrlFromIfnIPOnly(u8 *arg0, s16 id) {
    u8 *base;
    u8 *e;

    if (id < 0) {
        return NULL;
    }
    base = AT_ArpParam;
    e = *(u8 **)(base + 0x14);
    for (*(s16 *)arg0 = 0; *(s16 *)arg0 < *(s16 *)(base + 2); e += 0x20, (*(s16 *)arg0)++) {
        if (*(s16 *)e == 1 && *(s16 *)(e + 2) == id && *(u16 *)(e + 0xC) == 0x800) {
            return e;
        }
    }
    *(s16 *)arg0 = -1;
    return NULL;
}



u8 *AT_ARP_SetInfo(s32 arg0, s32 arg1, u8 arg2, u32 arg3, u8 arg4, u32 arg5, s16 arg6) {
    s16 var_r21_2;
    s32 temp_cr0_eq;
    u8 *temp_r3;
    u8 *temp_r3_2;
    u8 *temp_r3_3;
    u8 *var_r21;
    u8 *var_r30;

    var_r21_2 = FIELD(AT_ArpParam, s16 *, 0);
    var_r30 = FIELD(AT_ArpParam, u8 **, 0x10);
loop_6:
    if (var_r21_2 <= 0) {
        var_r30 = NULL;
    } else if (((u8) FIELD(var_r30, u8 *, 5) == arg2) && ((s16) FIELD(var_r30, s16 *, 0) != 0) && (AT_memcmp(var_r30 + 0x12, arg3) == 0)) {

    } else {
        var_r21_2 -= 1;
        var_r30 += 0x18;
        goto loop_6;
    }
    if (var_r30 != NULL) {
        FIELD(var_r30, s16 *, 2) = (s16) FIELD(AT_ArpParam, s16 *, 0xA);
        if (arg5 == 0U) {
            return var_r30;
        }
        if ((s16) FIELD(var_r30, s16 *, 0) != 1) {
            if (AT_memcmp(var_r30 + 0xC, arg5, arg4) != 0) {
                AT_memcpy((void*)(var_r30 + 0xC), (const void*)(arg5), (u32)(arg4));
                FIELD(var_r30, s16 *, 0) = arg6;
            }
            return var_r30;
        }
        AT_memcpy((void*)(var_r30 + 0xC), (const void*)(arg5), (u32)(arg4));
        FIELD(var_r30, s16 *, 0) = arg6;
        if ((void *) FIELD(var_r30, u8 **, 8) != NULL) {
            temp_r3 = AT_VP_AllocBuffs();
            if (temp_r3 != NULL) {
                FIELD(temp_r3, s32 *, 4) = 1;
                FIELD(temp_r3, s32 *, 8) = (s32) FIELD(FIELD(var_r30, u8 **, 8), s16 *, 6);
                FIELD(temp_r3, s16 *, 0xC) = (s16) FIELD(FIELD(var_r30, u8 **, 8), s16 *, 6);
                AT_VP_SetVptrLocal(temp_r3 + 0x10, FIELD(FIELD(var_r30, u8 **, 8), s32 *, 0xC));
                AT_DL_RawSend(arg0, arg1, 0, var_r30 + 0xC, temp_r3);
                AT_VP_FreeBuffs(temp_r3);
            }
        }
        temp_r3_2 = FIELD(var_r30, u8 **, 8);
        if (temp_r3_2 != NULL) {
            FIELD(temp_r3_2, s32 *, 0) = 0;
            FIELD(FIELD(var_r30, u8 **, 8), s16 *, 6) = 0;
            FIELD(FIELD(var_r30, u8 **, 8), s16 *, 4) = 0;
        }
        FIELD(var_r30, u8 **, 8) = NULL;
        return var_r30;
    }
    if (arg5 == 0U) {
        return NULL;
    }
    var_r21 = AT_ARP_FindFreeEntry();
    if (var_r21 == NULL) {
        var_r21 = AT_ARP_FindMinTtlEntry((s16)(4));
        if (var_r21 == NULL) {
            var_r21 = AT_ARP_FindMinTtlEntry((s16)(0));
        }
        temp_r3_3 = FIELD(var_r21, u8 **, 8);
        temp_cr0_eq = temp_r3_3 == NULL;
        if (temp_cr0_eq == 0) {
            if (temp_cr0_eq == 0) {
                FIELD(temp_r3_3, s32 *, 0) = 0;
                FIELD(FIELD(var_r21, u8 **, 8), s16 *, 6) = 0;
                FIELD(FIELD(var_r21, u8 **, 8), s16 *, 4) = 0;
            }
            FIELD(var_r21, u8 **, 8) = NULL;
        }
        FIELD(var_r21, s16 *, 0) = 0;
        FIELD(var_r21, s16 *, 2) = 0;
        AT_memset(var_r21 + 0xC, 0, 6);
        AT_memset(var_r21 + 0x12, 0, 4);
    }
    if (arg5 != 0U) {
        AT_memcpy((void*)(var_r21 + 0xC), (const void*)(arg5), (u32)(arg4));
    }
    AT_memcpy((void*)(var_r21 + 0x12), (const void*)(arg3), (u32)(arg2));
    FIELD(var_r21, u8 *, 4) = arg4;
    FIELD(var_r21, u8 *, 5) = arg2;
    FIELD(var_r21, s16 *, 0) = arg6;
    FIELD(var_r21, s16 *, 2) = (s16) FIELD(AT_ArpParam, s16 *, 0xA);
    FIELD(var_r21, s32 *, 8) = 0;
    return var_r21;
}



u8 *AT_ARP_FindMinTtlEntry(s16 arg0) {
    s16 temp_r4;
    u8 *var_r6;
    u8 *var_r3;
    s16 var_r7;

    var_r7 = FIELD(AT_ArpParam, s16 *, 0);
    var_r6 = FIELD(AT_ArpParam, u8 **, 0x10);
    var_r3 = NULL;
    while (var_r7 > 0) {
        temp_r4 = FIELD(var_r6, s16 *, 0);
        if ((temp_r4 != 0) && (temp_r4 != arg0)) {
            if (var_r3 == NULL) {
                var_r3 = var_r6;
            } else if ((s16) FIELD(var_r3, s16 *, 2) > (s16) FIELD(var_r6, s16 *, 2)) {
                var_r3 = var_r6;
            }
        }
        var_r7 -= 1;
        var_r6 += 0x18;
    }
    return var_r3;
}



u8 *AT_ARP_FindFreeEntry(void) {
    u8 *p = AT_ArpParam;
    s16 n = *(s16 *)p;
    s16 *e = *(s16 **)(p + 0x10);

    for (; n > 0; n--, e += 0xC) {
        if (*e == 0) {
            return (u8 *)e;
        }
    }
    return NULL;
}
