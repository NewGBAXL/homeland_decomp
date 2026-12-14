/* AVE-TCP: ip (m2c draft; see docs/avetcp.md).
 * NONMATCHING: m2c draft. */
#include "avetcp/avetcp.h"

/* still largely m2c output: fields are reached by offset */
#define FIELD(expr, type_ptr, offset) (((type_ptr)(expr))[(offset) / sizeof(*(type_ptr)0)])
#define FIELD_B(expr, type_ptr, offset) (*(type_ptr)((s8*)(expr) + (offset)))

s32 AT_VP_SetVptrLocal();
s32 AT_VP_FreeBuffs();
void * AT_VP_AllocBuffs();
s16 AT_IP4_Send();
u16 AT_IP4_Chksum();
u16 AT_IP4_DataChksum();
s32 AT_IP4_GetPathMTU();
s16 AT_IP4_SrcAddrSel();
s32 AT_IP4_IsReachable();
void * AT_IP4_RouteSearch();
s32 AT_IP4_RecvRD();
s32 AT_IP4_IsMyAddr();
s16 AT_IP4_IsLoopbackAddr();
s16 AT_IP4_IsBroadcast();
s16 AT_IP4_IsAnyAddress();
s32 AT_IP4_AddrCmp();
s16 AT_IP6_Send();
u16 AT_IP6_Chksum();
s32 AT_IP6_SetPathMTU();
s32 AT_IP6_GetMTU();
s16 AT_IP6_SrcAddrSel();
s32 AT_IP6_IsReachable();
void * AT_IP6_RouteSearch();
s32 AT_IP6_IsMyAddr();
s16 AT_IP6_IsAnycast();
s16 AT_IP6_IsMulticast();
s16 AT_IP6_IsUnspecified();
s32 AT_IP6_AddrCmp();
s16 AT_NDP_RecvRD();
s16 AT_NDP_RecvNA();
s16 AT_NDP_RecvNS();
s16 AT_NDP_RecvRA();
s16 AT_NDP_RecvRS();
s32 AT_UDP_ComeIcmpUnreach();

s16 AT_ICMP4_Recv(u8 *arg0, s32 arg1, s32 arg2);
s16 AT_ICMP4_SendError(u8 *arg0, u8 *arg1, s16 arg2, s32 arg3);
s16 AT_ICMP4_SendInfo(u8 arg0, s8 arg1, s32 arg2, s32 arg3, u8 *arg4);
s16 AT_ICMP6_Recv(u8 *arg0, s32 arg1, s32 arg2, u8 arg3, s32 arg4);
s16 AT_ICMP6_SendError(u8 *arg0, u8 *arg1, s16 arg2, s32 arg3);
s16 AT_ICMP6_SendInfo(u8 arg0, s8 arg1, s32 arg2, s32 arg3, u8 *arg4, s32 arg5);
s16 AT_IP_Send(u8 *list, u8 *to, u8 *from, u8 *opt, s32 b, s32 proto);
u16 AT_IP_Chksum(u8 *arg0, u8 *arg1);
s16 AT_IP_SetSrcFromDst(u8 *arg0, u8 *arg1);
s32 AT_IP_IsReachable(u8 *arg0, u8 *arg1);
s32 AT_IP_MatchMyIpaddr(u8 *arg0);
s16 AT_IP_IsBroadcast(u8 *arg0);
s16 AT_IP_IsAnyAddress(u8 *arg0);
s32 AT_IP_AddrCmp(u8 *arg0, u8 *arg1);
s32 AT_IP_GetMssFromDstSrc(u8 *arg0, u8 *arg1);

/* IP output by address family: 4 is IPv4 (the TOS/TTL/DF options), 6 IPv6 */
s16 AT_IP_Send(u8 *list, u8 *to, u8 *from, u8 *opt, s32 b, s32 proto) {
    switch (*(s32 *) from) {
    case 4:
        return AT_IP4_Send(list, *(s32 *) (to + 4), *(s32 *) (from + 4), opt[0], opt[1], opt[2], proto);
    case 6:
        return AT_IP6_Send(list, to + 4, from + 4, b, proto);
    case 0:
    default:
        return -2;
    }
}



u16 AT_IP_Chksum(u8 *arg0, u8 *arg1) {
    s32 temp_r0;

    temp_r0 = FIELD(arg0, s32 *, 0);
    switch (temp_r0) {                              /* irregular */
    case 4:
        return AT_IP4_Chksum(FIELD(arg0, s32 *, 4), FIELD(arg1, s32 *, 4));
    case 6:
        return AT_IP6_Chksum(arg0 + 4, arg1 + 4);
    case 0:
        /* fallthrough */
    default:
        return 0xFFFE;
    }
}



s16 AT_IP_SetSrcFromDst(u8 *arg0, u8 *arg1) {
    u32 a;
    u8 *temp_r3;
    u8 *temp_r3_2;

    switch (FIELD(arg1, s32 *, 0)) {                              /* irregular */
    case 4:
        a = FIELD(arg0, u32 *, 4);
        if (a != 0U) {
            return 0;
        }
        temp_r3 = AT_IP4_RouteSearch(FIELD(arg1, s32 *, 4), a);
        if (temp_r3 == NULL) {
            return -6;
        }
        FIELD(arg0, s32 *, 0) = 4;
        return AT_IP4_SrcAddrSel(arg0 + 4, FIELD(temp_r3, s32 *, 0xC), FIELD(temp_r3, s16 *, 2));
    case 6:
        if (AT_IP6_IsUnspecified(arg0 + 4) == 0) {
            return 0;
        }
        temp_r3_2 = AT_IP6_RouteSearch(arg1 + 4, arg0 + 4);
        if (temp_r3_2 == NULL) {
            return -6;
        }
        FIELD(arg0, s32 *, 0) = 6;
        return AT_IP6_SrcAddrSel(arg0 + 4, arg1 + 4, FIELD(temp_r3_2, s16 *, 6));
    case 0:
        /* fallthrough */
    default:
        return -2;
    }
}



s32 AT_IP_IsReachable(u8 *arg0, u8 *arg1) {
    s32 temp_r0;

    temp_r0 = FIELD(arg0, s32 *, 0);
    switch (temp_r0) {                              /* irregular */
    case 4:
        return AT_IP4_IsReachable(FIELD(arg0, s32 *, 4), FIELD(arg1, s32 *, 4));
    case 6:
        return AT_IP6_IsReachable(arg0 + 4, arg1 + 4);
    case 0:
        /* fallthrough */
    default:
        return -2;
    }
}



s32 AT_IP_MatchMyIpaddr(u8 *arg0) {
    s32 temp_r0;

    temp_r0 = FIELD(arg0, s32 *, 0);
    switch (temp_r0) {                              /* irregular */
    case 0:
        return 0;
    case 4:
        if ((u32) FIELD(arg0, u32 *, 4) != 0U) {
            return AT_IP4_IsMyAddr(FIELD(arg0, u32 *, 4));
        }
        return 0;
    case 6:
        return AT_IP6_IsMyAddr(arg0 + 4);
    default:
        return -2;
    }
}



s16 AT_IP_IsBroadcast(u8 *arg0) {
    s32 temp_r0;

    temp_r0 = FIELD(arg0, s32 *, 0);
    switch (temp_r0) {                              /* irregular */
    case 4:
        return AT_IP4_IsBroadcast(FIELD(arg0, s32 *, 4));
    case 6:
        return AT_IP6_IsMulticast(arg0 + 4);
    case 0:
        /* fallthrough */
    default:
        return 0;
    }
}



s16 AT_IP_IsAnyAddress(u8 *arg0) {
    s32 temp_r0;

    temp_r0 = FIELD(arg0, s32 *, 0);
    switch (temp_r0) {                              /* irregular */
    case 0:
        return 1;
    case 4:
        return AT_IP4_IsAnyAddress(FIELD(arg0, s32 *, 4));
    case 6:
        return AT_IP6_IsUnspecified(arg0 + 4);
    default:
        return 0;
    }
}



s32 AT_IP_AddrCmp(u8 *arg0, u8 *arg1) {
    s32 temp_r0;

    temp_r0 = FIELD(arg0, s32 *, 0);
    switch (temp_r0) {                              /* irregular */
    case 4:
        if ((u32) FIELD(arg1, u32 *, 0) != 4U) {
            return -1;
        }
        return AT_IP4_AddrCmp(FIELD(arg0, s32 *, 4), FIELD(arg1, s32 *, 4));
    case 6:
        if ((u32) FIELD(arg1, u32 *, 0) != 6U) {
            return -1;
        }
        return AT_IP6_AddrCmp(arg0 + 4, arg1 + 4);
    case 0:
        /* fallthrough */
    default:
        return -1;
    }
}



s32 AT_IP_GetMssFromDstSrc(u8 *arg0, u8 *arg1) {
    s32 temp_r3;
    s32 temp_r3_2;
    u32 temp_r5;
    u8 *temp_r3_3;
    u8 *temp_r3_4;

    temp_r5 = FIELD(arg0, u32 *, 0);
    if ((u32) FIELD(arg1, u32 *, 0) != temp_r5) {
        return -2;
    }
    switch ((s32) temp_r5) {                        /* irregular */
    case 4:
        temp_r3_3 = AT_IP4_RouteSearch(FIELD(arg0, s32 *, 4), FIELD(arg1, s32 *, 4));
        if (temp_r3_3 == NULL) {
            return -6;
        }
        temp_r3 = AT_IP4_GetPathMTU(FIELD(temp_r3_3, s16 *, 2));
        if ((s16) temp_r3 < 0x28) {
            return -6;
        }
        return temp_r3 - 0x28;
    case 6:
        temp_r3_4 = AT_IP6_RouteSearch(arg0 + 4, arg1 + 4);
        if (temp_r3_4 == NULL) {
            return -6;
        }
        temp_r3_2 = AT_IP6_GetMTU(FIELD(temp_r3_4, s16 *, 6));
        if ((s16) temp_r3_2 < 0x3C) {
            return -6;
        }
        return temp_r3_2 - 0x3C;
    case 0:
        /* fallthrough */
    default:
        return -2;
    }
}
