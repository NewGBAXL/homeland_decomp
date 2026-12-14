/* AVE-TCP: ip4route (m2c draft; see docs/avetcp.md).
 * NONMATCHING: m2c draft. */
#include "avetcp/avetcp.h"

/* still largely m2c output: fields are reached by offset */
#define FIELD(expr, type_ptr, offset) (((type_ptr)(expr))[(offset) / sizeof(*(type_ptr)0)])
#define FIELD_B(expr, type_ptr, offset) (*(type_ptr)((s8*)(expr) + (offset)))

s32 AT_IP4_ROUTE_Unassign();
s32 AT_IP4_ROUTE_Assign();
s32 AT_memset();
s32 AT_VP_SetVptrLocal();
s32 AT_DL_RawSend();
s32 AT_DL_Send();
s32 AT_DL_Ctl_UniCast();
s32 AT_DL_Get_MacAddress(s16 n, s32 a, s32 b);
s32 AT_DL_Get_MacAddressLen(s16 n, s32 a);
s16 AT_DL_Get_MTU(s16 n, s16 kind);
s32 AT_DL_Close(s16 n, s32 a);
s16 AT_DL_Open();
s16 AT_DL_IsLoopback();

s32 AT_IP4_RouteTerm(void);
s32 AT_IP4_RouteInit(void);
s32 AT_IP4_PktSend(s32 arg0, u32 arg1, s16 arg2);
s16 AT_IP4_GetPathMTU(s16 arg0);
s32 AT_IP4_SrcAddrSel(u8 *arg0, s32 arg1, s16 arg2);
s32 AT_IP4_InfoList(s16 arg0, s32 arg1, s16 arg2, s32 arg3);
s32 AT_IP4_IfDown(s16 arg0);
s16 AT_IP4_IfUp(u32 arg0, s32 arg1, u32 arg2, s16 arg3);
s32 AT_IP4_IsReachable(u32 arg0, u32 arg1);
u8 *AT_IP4_RouteSearch(u32 arg0, u32 arg1);
s32 AT_IP4_RecvRD(u32 arg0, u32 arg1, s32 arg2, u16 arg3, u32 arg4);
static u8 AT_Ip4RouteParam[0x18];

static inline s16 IfFindByAddr(u8 *t, u8 *e, u32 a) {
    s16 j;
    u8 *al;
    s16 i;

    for (i = 0; i < *(s16 *)(t + 2); i++, e += 0x1C) {
        if (*(s16 *)e == 1) {
            if (*(u32 *)(e + 8) == a) {
                return i;
            }
            for (al = *(u8 **)(e + 0x18), j = 0; al != NULL && j < *(s16 *)(t + 4); al = *(u8 **)(al + 0x14), j++) {
                if (*(u32 *)(al + 4) == a) {
                    return i;
                }
            }
        }
    }
    return -1;
}

static inline s16 IfFindByNet(u8 *t, u8 *e, u32 a) {
    s16 j;
    u8 *al;
    s16 i;

    for (i = 0; i < *(s16 *)(t + 2); i++, e += 0x1C) {
        if (*(s16 *)e == 1) {
            if (*(u32 *)(e + 0x10) == (*(u32 *)(e + 0x14) & a)) {
                return i;
            }
            for (al = *(u8 **)(e + 0x18), j = 0; al != NULL && j < *(s16 *)(t + 4); al = *(u8 **)(al + 0x14), j++) {
                if (*(u32 *)(al + 0xC) == (*(u32 *)(al + 0x10) & a)) {
                    return i;
                }
            }
        }
    }
    return -1;
}

s16 AT_IP4_RouteAdd(u32 arg0, u32 arg1, u32 arg2, s16 arg3, u8 arg4, u16 arg5);
s16 AT_IP4_IsMyAddr(u32 arg0);
s32 AT_IP4_IsLoopbackAddr(s32 arg0);
s32 AT_IP4_IsBroadcast(u32 arg0, s16 arg1);
s32 AT_IP4_IsAnyAddress(u32 arg0);
s32 AT_IP4_IsMyIPDefined(s16 arg0);
s16 *AT_IP4_GetIpEntry();
s32 AT_IP4_AddrCmp(s32 arg0, s32 arg1);

s32 AT_IP4_RouteTerm(void) {
    AT_IP4_ROUTE_Unassign(AT_Ip4RouteParam);
    FIELD(AT_Ip4RouteParam, s16 *, 0) = 0;
    FIELD(AT_Ip4RouteParam, s16 *, 2) = 0;
    FIELD(AT_Ip4RouteParam, s16 *, 4) = 0;
    return 0;
}



s32 AT_IP4_RouteInit(void) {
    AT_IP4_ROUTE_Assign(AT_Ip4RouteParam);
    AT_memset(FIELD(AT_Ip4RouteParam, s32 *, 8), 0, FIELD(AT_Ip4RouteParam, s16 *, 0) * 0x14);
    AT_memset(FIELD(AT_Ip4RouteParam, s32 *, 0xC), 0, FIELD(AT_Ip4RouteParam, s16 *, 2) * 0x14);
    AT_memset(FIELD(AT_Ip4RouteParam, s32 *, 0x10), 0, FIELD(AT_Ip4RouteParam, s16 *, 4) * 0x18);
    return 0;
}



s32 AT_IP4_PktSend(s32 arg0, u32 arg1, s16 arg2) {
    u32 spC;
    s16 var_r0;
    u8 *temp_r30;
    u8 *temp_r3;

    spC = arg1;
    if ((arg2 < 0) || (arg2 >= (s16) FIELD(AT_Ip4RouteParam, s16 *, 2))) {
        return -0x109;
    }
    temp_r30 = (u8 *) (FIELD(AT_Ip4RouteParam, s32 *, 0xC) + (arg2 * 0x1C));
    if ((s16) FIELD(temp_r30, s16 *, 0) != 1) {
        return -6;
    }
    if (spC != 0U) {
        temp_r3 = (u8 *)AT_IP4_GetIpEntry((s16)(arg2));
        if (temp_r3 == NULL) {
            var_r0 = 0;
        } else if (((u32) FIELD(temp_r3, u32 *, 8) == 0U) || ((u32) (spC) == 0xFFFFFFFF) || (spC == (u32) FIELD(temp_r3, u32 *, 0xC))) {
            var_r0 = 1;
        } else {
            var_r0 = 0;
        }
        if (var_r0 != 0) {
            goto block_14;
        }
        return AT_DL_Send(arg2, FIELD(temp_r30, s16 *, 2), &spC, arg0);
    }
block_14:
    return AT_DL_RawSend(arg2, FIELD(temp_r30, s16 *, 2), 1, &spC, arg0);
}



s16 AT_IP4_GetPathMTU(s16 arg0) {
    u8 *temp_r3;

    if ((arg0 < 0) || (arg0 >= (s16) FIELD(AT_Ip4RouteParam, s16 *, 2))) {
        return -0x109;
    }
    temp_r3 = (u8 *) (FIELD(AT_Ip4RouteParam, s32 *, 0xC) + (arg0 * 0x1C));
    if ((s16) FIELD(temp_r3, s16 *, 0) != 1) {
        return -2;
    }
    return FIELD(temp_r3, s16 *, 4);
}


/* An IPv4 interface address (0x18 bytes). */
typedef struct In4Addr {
    /* 0x00 */ s16 mState;
    /* 0x02 */ u8 unk2[2];
    /* 0x04 */ u32 mAddr;
    /* 0x08 */ u32 m8;
    /* 0x0C */ u32 mC;
    /* 0x10 */ u32 m10;
    /* 0x14 */ struct In4Addr *mNext;
} In4Addr;

/* An IPv4 interface (0x1C bytes). */
typedef struct In4If {
    /* 0x00 */ s16 mState;
    /* 0x02 */ s16 mIf;
    /* 0x04 */ s16 m4;
    /* 0x06 */ u8 unk6[2];
    /* 0x08 */ u32 mAddr;
    /* 0x0C */ u32 mC;
    /* 0x10 */ u32 m10;
    /* 0x14 */ u32 m14;
    /* 0x18 */ In4Addr *mAddrs;
} In4If;

/* An IPv4 route (0x14 bytes). */
typedef struct In4Route {
    /* 0x00 */ u16 mFlags;   /* in use 1 */
    /* 0x02 */ s16 mIf;
    /* 0x04 */ u32 mDst;
    /* 0x08 */ u32 mMask;
    /* 0x0C */ u32 mGate;
    /* 0x10 */ u8 unk10[2];
    /* 0x12 */ s16 mFlags2;  /* host route 1 */
} In4Route;

/* The IPv4 state (AT_Ip4RouteParam) as used here. */
typedef struct In4State {
    /* 0x00 */ s16 mRouteCount;
    /* 0x02 */ s16 mIfCount;
    /* 0x04 */ s16 mAddrMax;
    /* 0x06 */ u8 unk6[2];
    /* 0x08 */ In4Route *mRoutes;
    /* 0x0C */ In4If *mIfs;
} In4State;


/* Finds interface idx's address on dst's network into *out. */
s32 AT_IP4_SrcAddrSel(u8 *out, s32 dst, s16 idx) {
    In4State *st = (In4State *)AT_Ip4RouteParam;
    In4If *ifp;
    s16 max;
    s16 k;
    In4Addr *a;

    if (idx < 0 || idx >= st->mIfCount) {
        return -6;
    }
    ifp = &st->mIfs[idx];
    if (ifp->mState == 1) {
        if ((ifp->m14 & ifp->mAddr) == (ifp->m14 & dst)) {
            *(u32 *)out = ifp->mAddr;
            return 0;
        }
        a = ifp->mAddrs;
        k = 0;
        max = st->mAddrMax;
        for (; a != 0 && k < max; a = a->mNext, k++) {
            if ((a->m10 & a->mAddr) == (a->m10 & dst)) {
                *(u32 *)out = a->mAddr;
                return 0;
            }
        }
    }
    return -6;
}



/* Copies interface idx's addresses (family, address, mask, broadcast) to
 * the cursor out while room lasts; returns how many. */
s32 AT_IP4_InfoList(s16 idx, s32 out, s16 room, s32 arg) {
    struct {
        u32 mFamily;
        u32 mAddr;
        u32 mMask;
        u32 mBcast;
        u8 unk10[0xC];
    } rec;
    BufCursor c;
    In4State *st = (In4State *)AT_Ip4RouteParam;
    In4If *ifp;
    s16 k;
    s32 n;
    In4Addr *a;

    if (idx < 0 || idx >= st->mIfCount) {
        return -0x109;
    }
    ifp = st->mIfs;
    ifp += idx;
    if (ifp->mState != 1) {
        return -2;
    }
    if (room < sizeof(rec)) {
        return -2;
    }
    rec.mFamily = 4;
    rec.mAddr = ifp->mAddr;
    rec.mMask = ifp->m14;
    rec.mBcast = ifp->mC;
    AT_VP_SetVptrLocal(&c, &rec);
    AT_VP_Vmemcpy((BufCursor *)out, &c, sizeof(rec));
    AT_VP_IncVptr((BufCursor *)out, sizeof(rec));
    a = ifp->mAddrs;
    n = 1;
    k = 0;
    room -= sizeof(rec);
    while (room >= sizeof(rec) && a != 0 && k < st->mAddrMax) {
        rec.mFamily = 4;
        rec.mAddr = a->mAddr;
        rec.mMask = a->m10;
        rec.mBcast = a->m8;
        AT_VP_SetVptrLocal(&c, &rec);
        AT_VP_Vmemcpy((BufCursor *)out, &c, sizeof(rec));
        AT_VP_IncVptr((BufCursor *)out, sizeof(rec));
        a = a->mNext;
        n++;
        k++;
        room -= sizeof(rec);
    }
    if ((s16)AT_DL_Get_MacAddressLen(idx, ifp->mIf) <= 6) {
        AT_DL_Get_MacAddress(idx, ifp->mIf, arg);
    }
    return n;
}



/* Removes interface idx's addresses and its routes. */
s32 AT_IP4_IfDown(s16 idx) {
    s32 unused0; /* frame filler */
    s32 unused1; /* frame filler */
    In4State *st = (In4State *)AT_Ip4RouteParam;
    In4If *ifp;
    In4Addr *a;
    In4Addr *next;
    s16 i;
    u32 gate;
    u32 dst;
    In4Route *r;
    s16 n;
    s16 k;
    s16 ok;

    if (idx < 0 || idx >= st->mIfCount) {
        return -0x109;
    }
    ifp = &st->mIfs[idx];
    if (ifp->mState != 1) {
        return 0;
    }
    a = ifp->mAddrs;
    k = 0;
    while (a != 0 && k < st->mAddrMax) {
        if (AT_DL_IsLoopback(idx) == 0) {
            if (st->mIfCount <= 0) {
                ok = 0;
            } else if (st->mIfs[0].mState != 1) {
                ok = 0;
            } else {
                gate = st->mIfs[0].mAddr;
                ok = 1;
            }
            if (ok != 0) {
                dst = a->mAddr;
                for (i = 0, r = st->mRoutes; i < st->mRouteCount; i++, r++) {
                    if ((r->mFlags & 1) && r->mDst == dst && r->mGate == gate && (r->mFlags2 & 1) == 1) {
                        r->mFlags = 0;
                        break;
                    }
                }
            }
        }
        AT_DL_Ctl_UniCast(idx, ifp->mIf, 2, &a->mAddr);
        next = a->mNext;
        a->mState = 0;
        a->mAddr = 0;
        a->mC = 0;
        a->m8 = 0;
        a->m10 = 0;
        k++;
        a->mNext = 0;
        a = next;
    }
    if (AT_DL_IsLoopback(idx) == 0) {
        if (st->mIfCount <= 0) {
            ok = 0;
        } else if (st->mIfs[0].mState != 1) {
            ok = 0;
        } else {
            gate = st->mIfs[0].mAddr;
            ok = 1;
        }
        if (ok != 0) {
            dst = ifp->mAddr;
            for (i = 0, r = st->mRoutes; i < st->mRouteCount; i++, r++) {
                if ((r->mFlags & 1) && r->mDst == dst && r->mGate == gate && (r->mFlags2 & 1) == 1) {
                    r->mFlags = 0;
                    break;
                }
            }
        }
    }
    n = st->mRouteCount;
    r = st->mRoutes;
    while (n > 0) {
        if ((r->mFlags & 1) && r->mIf == idx) {
            r->mFlags = 0;
        }
        n--;
        r++;
    }
    AT_DL_Close(idx, ifp->mIf);
    ifp->mState = 0;
    ifp->mIf = 0;
    ifp->m4 = 0;
    ifp->mAddr = 0;
    ifp->m10 = 0;
    ifp->mC = 0;
    ifp->m14 = 0;
    ifp->mAddrs = 0;
    return 0;
}



s16 AT_IP4_IfUp(u32 arg0, s32 arg1, u32 arg2, s16 arg3) {
    u32 sp8;
    s16 temp_r3;
    s16 temp_r3_2;
    s16 temp_r3_3;
    s16 var_r23;
    s16 var_r28;
    s16 var_r4;
    u32 var_r26;
    u8 *temp_r27;
    u8 *var_r3;

    sp8 = arg0;
    if ((arg3 < 0) || (arg3 >= (s16) FIELD(AT_Ip4RouteParam, s16 *, 2))) {
        return -0x109;
    }
    temp_r27 = FIELD(AT_Ip4RouteParam, u8 **, 0xC) + (arg3 * 0x1C);
    if ((s16) FIELD(temp_r27, s16 *, 0) == 1) {
        return -2;
    }
    FIELD(temp_r27, s16 *, 0) = 1;
    FIELD(temp_r27, s16 *, 2) = AT_DL_Open(arg3, 0x800, 4, &sp8);
    if ((s16) FIELD(temp_r27, s16 *, 2) < 0) {
        FIELD(temp_r27, s16 *, 0) = 0;
        return FIELD(temp_r27, s16 *, 2);
    }
    if ((sp8 == 0) && ((u32) (arg1) == 0xFFFFFFFF)) {
        var_r28 = 1;
    } else {
        var_r28 = 0;
    }
    FIELD(temp_r27, u32 *, 8) = sp8;
    FIELD(temp_r27, s32 *, 0x10) = (s32) (sp8 & arg1);
    if (arg2 != 0) {
        FIELD(temp_r27, u32 *, 0xC) = arg2;
    } else {
        FIELD(temp_r27, u32 *, 0xC) = (u32) (FIELD(temp_r27, s32 *, 0x10) | ~arg1);
    }
    FIELD(temp_r27, s32 *, 0x14) = arg1;
    temp_r3_3 = AT_DL_Get_MTU(arg3, FIELD(temp_r27, s16 *, 2));
    if (temp_r3_3 < (s16) FIELD(AT_Ip4RouteParam, s16 *, 6)) {
        FIELD(temp_r27, s16 *, 0) = 0;
        return -6;
    }
    FIELD(temp_r27, s16 *, 4) = temp_r3_3;
    var_r23 = 0;
    FIELD(temp_r27, s32 *, 0x18) = 0;
    var_r26 = -1U;
    if ((AT_DL_IsLoopback(arg3) == 0) && (var_r28 == 0)) {
        if ((s16) FIELD(AT_Ip4RouteParam, s16 *, 2) <= 0) {

        } else if ((s16) FIELD(FIELD(AT_Ip4RouteParam, u8 **, 0xC), s16 *, 0) != 1) {

        } else {
            var_r26 = FIELD(FIELD(AT_Ip4RouteParam, u8 **, 0xC), u32 *, 8);
            var_r23 = 1;
        }
        if (var_r23 != 0) {
            temp_r3_2 = AT_IP4_RouteAdd(sp8, -1, var_r26, 0, 1, 0);
            if (temp_r3_2 < 0) {
                AT_DL_Close(arg3, FIELD(temp_r27, s16 *, 2));
                FIELD(temp_r27, s16 *, 0) = 0;
                FIELD(temp_r27, s16 *, 2) = 0;
                FIELD(temp_r27, s16 *, 4) = 0;
                FIELD(temp_r27, u32 *, 8) = 0U;
                FIELD(temp_r27, s32 *, 0x10) = 0;
                FIELD(temp_r27, u32 *, 0xC) = 0U;
                FIELD(temp_r27, s32 *, 0x14) = 0;
                return temp_r3_2;
            }
        }
        goto block_26;
    }
block_26:
    temp_r3 = AT_IP4_RouteAdd(sp8 & arg1, arg1, sp8, 0, 1, 0);
    if (temp_r3 < 0) {
        if ((AT_DL_IsLoopback(arg3) == 0) && ((u32) (var_r26) != 0xFFFFFFFF) && (var_r28 == 0)) {
            var_r4 = 0;
            var_r3 = FIELD(AT_Ip4RouteParam, u8 **, 8);
loop_37:
            if (var_r4 < (s16) FIELD(AT_Ip4RouteParam, s16 *, 0)) {
                if ((FIELD(var_r3, u16 *, 0) & 1) && ((u32) FIELD(var_r3, u32 *, 4) == sp8) && ((u32) FIELD(var_r3, u32 *, 0xC) == var_r26) && ((s32) (FIELD(var_r3, s16 *, 0x12) & 1) == 1)) {
                    FIELD(var_r3, u16 *, 0) = 0U;
                } else {
                    var_r4 += 1;
                    var_r3 += 0x14;
                    goto loop_37;
                }
            }
        }
        AT_DL_Close(arg3, FIELD(temp_r27, s16 *, 2));
        FIELD(temp_r27, s16 *, 0) = 0;
        FIELD(temp_r27, s16 *, 2) = 0;
        FIELD(temp_r27, s16 *, 4) = 0;
        FIELD(temp_r27, u32 *, 8) = 0U;
        FIELD(temp_r27, s32 *, 0x10) = 0;
        FIELD(temp_r27, u32 *, 0xC) = 0U;
        FIELD(temp_r27, s32 *, 0x14) = 0;
        return temp_r3;
    }
    return 0;
}



s32 AT_IP4_IsReachable(u32 arg0, u32 arg1) {
    if (AT_IP4_RouteSearch(arg0, arg1) != 0U) {
        return 1;
    }
    return 0;
}



u8 *AT_IP4_RouteSearch(u32 arg0, u32 arg1) {
    u16 flags;
    s16 i;
    In4Route* r;
    In4Route* exact;
    In4Route* net;
    In4Route* def;
    u32 masked;

    exact = NULL;
    r = ((In4State*)AT_Ip4RouteParam)->mRoutes;
    net = NULL;
    def = NULL;
    for (i = 0; i < ((In4State*)AT_Ip4RouteParam)->mRouteCount; i++, r++) {
        flags = r->mFlags;
        masked = arg0 & r->mMask;
        if (!(flags & 1)) {
            continue;
        }
        if ((flags & 4) && r->mDst == arg0) {
            return (u8*)r;
        }
        if ((flags & 8) && r->mFlags2 == 1) {
            if (arg0 == 0xFFFFFFFF || arg0 == 0) {
                if (r->mGate == arg1) {
                    exact = r;
                    continue;
                }
            } else if (r->mDst == masked) {
                exact = r;
                continue;
            }
        }
        if (flags & 2) {
            if (r->mDst == 0) {
                if (def == NULL) {
                    def = r;
                }
            } else if (r->mDst == masked && net == NULL) {
                net = r;
            }
        }
    }
    if (exact != NULL) {
        return (u8*)exact;
    }
    if (net != NULL) {
        return (u8*)net;
    }
    if (def != NULL) {
        return (u8*)def;
    }
    return NULL;
}



/* Applies an ICMP redirect: the routes through oldgw to dst (a host route
 * with flags & 4, else a network one) go through gw instead; a default
 * route through oldgw gets a new host route. */
s32 AT_IP4_RecvRD(u32 dst, u32 gw, s32 mask, u16 flags, u32 oldgw) {
    In4State *st = (In4State *)AT_Ip4RouteParam;
    s16 n;
    s16 i;
    s16 dflt;
    In4Route *r;

    dflt = 0;
    i = 0;
    r = st->mRoutes;
    n = st->mRouteCount;
    for (; i < n; i++, r++) {
        if (!(r->mFlags & 1) || r->mGate != oldgw) {
            continue;
        }
        if (r->mDst == 0) {
            flags |= 2;
            dflt = 1;
            continue;
        }
        if (flags & 4) {
            if (!r->mFlags & 4) {
                continue;
            }
            if (r->mDst != dst) {
                continue;
            }
            r->mFlags = flags | 0x20;
            r->mGate = gw;
            return 0;
        }
        if (r->mFlags & 4) {
            continue;
        }
        if ((dst & r->mMask) != (r->mDst & mask)) {
            continue;
        }
        r->mFlags = flags | 0x10;
        r->mGate = gw;
        return 0;
    }
    if (dflt != 0 && (s16)AT_IP4_RouteAdd(dst, mask, gw, 1, 2, flags) != 0) {
        return -1;
    }
    return 0;
}



s16 AT_IP4_RouteAdd(u32 arg0, u32 arg1, u32 arg2, s16 arg3, u8 arg4, u16 arg5) {
    u8 *t;
    u8 *e;
    u8 *slot;
    s16 i;
    s16 idx;
    u8 *ifs;

    t = AT_Ip4RouteParam;
    ifs = *(u8 **)(t + 0xC);
    idx = IfFindByAddr(t, ifs, arg2);
    if (idx < 0) {
        idx = IfFindByNet(t, ifs, arg2);
        if (idx < 0) {
            return -2;
        }
    }
    e = *(u8 **)(t + 8);
    slot = NULL;
    for (i = 0; i < *(s16 *)t; i++, e += 0x14) {
        if (!(*(u16 *)e & 1)) {
            slot = e;
            break;
        }
        if (*(u32 *)(e + 4) == arg0 && (arg0 != 0 || arg1 != 0 || arg2 != 0 || arg4 != 1)) {
            return -2;
        }
    }
    if (slot == NULL) {
        return -0x107;
    }
    *(u32 *)(slot + 4) = arg0;
    *(u32 *)(slot + 0xC) = arg2;
    *(s16 *)(slot + 0x12) = arg4;
    *(s16 *)(slot + 0x10) = arg3;
    *(s16 *)(slot + 2) = idx;
    switch (arg4) {
    case 1:
        if (arg1 == 0xFFFFFFFF) {
            *(s16 *)slot = 0xD;
        } else {
            *(s16 *)slot = 9;
        }
        *(u32 *)(slot + 8) = arg1;
        break;
    case 2:
        *(s16 *)slot = arg5 | 1;
        if (arg5 & 4) {
            *(u32 *)(slot + 8) = 0xFFFFFFFF;
        } else {
            *(u32 *)(slot + 8) = arg1;
        }
        break;
    case 3:
        *(s16 *)slot = 0xB;
        *(u32 *)(slot + 8) = arg1;
        break;
    default:
        if (arg1 == 0xFFFFFFFF) {
            *(s16 *)slot = 0xF;
        } else {
            *(s16 *)slot = 0xB;
        }
        *(u32 *)(slot + 8) = arg1;
        break;
    }
    return 0;
}



/* The interface that has address addr (-1: none). */
s16 AT_IP4_IsMyAddr(u32 addr) {
    In4State *st = (In4State *)AT_Ip4RouteParam;
    s16 max;
    s16 i;
    s16 n;
    s16 k;
    In4If *ifp;
    In4Addr *a;

    ifp = st->mIfs;
    i = 0;
    max = st->mAddrMax;
    n = st->mIfCount;
    for (; i < n; i++, ifp++) {
        if (ifp->mState == 1) {
            if (ifp->mAddr == addr) {
                return i;
            }
            for (a = ifp->mAddrs, k = 0; a != 0 && k < max; a = a->mNext, k++) {
                if (a->mAddr == addr) {
                    return i;
                }
            }
        }
    }
    return -1;
}



s32 AT_IP4_IsLoopbackAddr(s32 arg0) {
    if ((u32) ((arg0 & 0xFF000000) + 0x81000000) == 0U) {
        return 1;
    }
    return 0;
}



s32 AT_IP4_IsBroadcast(u32 arg0, s16 arg1) {
    struct NEnt { s16 mState; u8 pad2[6]; u32 m8; u32 mC; u8 pad10[0xC]; };
    struct NTab { u8 pad0[2]; s16 mCount; u8 pad4[8]; struct NEnt *mEnts; };
    struct NEnt *e;

    if ((arg1 < 0) || (arg1 >= ((struct NTab *)AT_Ip4RouteParam)->mCount)) {
        e = NULL;
    } else {
        e = &((struct NTab *)AT_Ip4RouteParam)->mEnts[arg1];
        if (e->mState != 1) {
            e = NULL;
        }
    }
    if (e == NULL) {
        return 0;
    }
    if ((e->m8 == 0U) || (arg0 == 0xFFFFFFFF) || (arg0 == e->mC)) {
        return 1;
    }
    return 0;
}



s32 AT_IP4_IsAnyAddress(u32 arg0) {
    if (arg0 == 0U) {
        return 1;
    }
    return 0;
}



s32 AT_IP4_IsMyIPDefined(s16 arg0) {
    s16 *var_r3;

    if ((arg0 < 0) || (arg0 >= (s16) FIELD(AT_Ip4RouteParam, s16 *, 2))) {
        var_r3 = NULL;
    } else {
        var_r3 = (s16 *)(FIELD(AT_Ip4RouteParam, s32 *, 0xC) + (arg0 * 0x1C));
        if ((s16) *var_r3 != 1) {
            var_r3 = NULL;
        }
    }
    if (var_r3 != NULL) {
        return 1;
    }
    return 0;
}



s16 *AT_IP4_GetIpEntry(arg0)
s16 arg0;
{
    s16 *temp_r3;

    if ((arg0 < 0) || (arg0 >= (s16) FIELD(AT_Ip4RouteParam, s16 *, 2))) {
        return NULL;
    }
    temp_r3 = (s16 *)(FIELD(AT_Ip4RouteParam, s32 *, 0xC) + (arg0 * 0x1C));
    if ((s16) *temp_r3 != 1) {
        return NULL;
    }
    return temp_r3;
}



s32 AT_IP4_AddrCmp(s32 arg0, s32 arg1) {
    s32 temp_r0;

    temp_r0 = arg0 - arg1;
    if (temp_r0 < 0) {
        return -1;
    }
    if (temp_r0 > 0) {
        return 1;
    }
    return 0;
}
