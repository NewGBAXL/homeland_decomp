/* AVE-TCP: icmp6 (m2c draft; see docs/avetcp.md).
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

s16 AT_ICMP6_Recv(u8 *arg0, s32 arg1, s32 arg2, u8 arg3, s32 arg4) {
    u8 *d;
    s16 r;
    u32 i;
    IoVec *v;
    IoList *out;
    BufCursor cur;
    u8 inner[0x28];
    struct {
        u8 mType;
        u8 mCode;
        u16 mSum;
        s32 mVal;
    } hdr;
    u8 udp[8];

    if ((u16)AT_IP6_Chksum(arg1, arg2, 0x3A, arg0, 0) != 0) {
        return -1;
    }
    v = &((IoList *)arg0)->mVecs[1];
    AT_VP_SetVptrLocal(&cur, &hdr);
    AT_VP_Vmemcpy(&cur, &v->mCur, 8);
    switch (hdr.mType) {
    case 0x80:
        out = (IoList *)AT_VP_AllocBuffs();
        if (out == NULL) {
            return -0x101;
        }
        d = (u8 *)out;
        i = 0;
        out->mCount = ((IoList *)arg0)->mCount - 1;
        out->unk8 = ((IoList *)arg0)->unk8 - ((IoList *)arg0)->mVecs[0].mLen;
        arg0 += ((IoList *)arg0)->mCount * 0xC;
        for (; i < out->mCount; i++) {
            *(s16 *)(d + 0xC) = *(s16 *)arg0;
            AT_memcpy(d + 0x10, arg0 + 4, 8);
            arg0 -= 0xC;
            d += 0xC;
        }
        r = AT_ICMP6_SendInfo(0x81, 0, arg2, arg1, (u8 *)out, arg4);
        AT_VP_FreeBuffs(out);
        return r;
    case 1:
        AT_VP_IncVptr(&v->mCur, 8);
        AT_VP_SetVptrLocal(&cur, inner);
        AT_VP_Vmemcpy(&cur, &v->mCur, 0x28);
        AT_VP_IncVptr(&v->mCur, 0x28);
        switch (inner[6]) {
        case 17:
            AT_VP_SetVptrLocal(&cur, &udp);
            AT_VP_Vmemcpy(&cur, &v->mCur, 8);
            AT_UDP_ComeIcmpUnreach(*(u16 *)udp, hdr.mCode);
            break;
        case 6:
            break;
        }
        return 0;
    case 2:
        if (hdr.mVal > 0 && hdr.mVal < 0x8000) {
            AT_VP_IncVptr(&v->mCur, 8);
            AT_VP_SetVptrLocal(&cur, inner);
            AT_VP_Vmemcpy(&cur, &v->mCur, 0x28);
            AT_IP6_SetPathMTU(inner + 0x18, (s16)hdr.mVal);
        }
        return 0;
    case 0x85:
        if (arg3 != 0xFF) {
            return -1;
        }
        switch (hdr.mCode) {
        case 0:
            r = AT_NDP_RecvRS(arg0, arg1, arg2, arg4);
            if (r < 0) {
                return r;
            }
        }
        return 0;
    case 0x86:
        if (arg3 != 0xFF) {
            return -1;
        }
        switch (hdr.mCode) {
        case 0:
            r = AT_NDP_RecvRA(arg0, arg1, arg2, arg4);
            if (r < 0) {
                return r;
            }
        }
        return 0;
    case 0x87:
        if (arg3 != 0xFF) {
            return -1;
        }
        switch (hdr.mCode) {
        case 0:
            r = AT_NDP_RecvNS(arg0, arg1, arg2, arg4);
            if (r < 0) {
                return r;
            }
        }
        return 0;
    case 0x88:
        if (arg3 != 0xFF) {
            return -1;
        }
        switch (hdr.mCode) {
        case 0:
            r = AT_NDP_RecvNA(arg0, arg1, arg2, arg4);
            if (r < 0) {
                return r;
            }
        }
        return 0;
    case 0x89:
        if (arg3 != 0xFF) {
            return -1;
        }
        switch (hdr.mCode) {
        case 0:
            r = AT_NDP_RecvRD(arg0, arg1, arg2, arg4);
            if (r < 0) {
                return r;
            }
        }
        return 0;
    default:
        return 0;
    case 3:
    case 4:
    case 0x81:
        break;
    }
    return 0;
}



s16 AT_ICMP6_SendError(u8 *arg0, u8 *arg1, s16 arg2, s32 arg3) {
    u8 *dst;
    IoList *list;
    s16 r;
    s16 cut;
    u8 addr[16];

    if (AT_IP6_IsUnspecified(arg1 + 8) != 0 || AT_IP6_IsMulticast(arg1 + 8) != 0 || AT_IP6_IsAnycast(arg1 + 8, arg3) != 0) {
        return -1;
    }
    if (AT_IP6_IsMulticast(arg1 + 0x18) != 0) {
        switch (*arg0) {
        case 3:
        default:
            return -1;
        case 2:
        case 4:
            r = AT_IP6_SrcAddrSel(addr, arg1 + 8, arg3);
            if (r < 0) {
                return r;
            }
            break;
        }
    } else {
        AT_memcpy(addr, arg1 + 0x18, 0x10);
    }
    dst = arg1 + 8;
    list = (IoList *)AT_VP_AllocBuffs();
    if (list == NULL) {
        return -1;
    }
    list->mCount = 0;
    list->unk8 = arg2;
    list->mVecs[list->mCount].mLen = arg2;
    AT_VP_SetVptrLocal(&list->mVecs[list->mCount].mCur, arg1);
    list->mCount++;
    list->unk8 += 8;
    list->mVecs[list->mCount].mLen = 8;
    AT_VP_SetVptrLocal(&list->mVecs[list->mCount].mCur, arg0);
    list->mCount++;
    if (list->unk8 + 0x28 > 0x500) {
        cut = list->unk8 - 0x4D8;
        if (cut > list->mVecs[0].mLen) {
            return -1;
        }
        list->unk8 -= cut;
        list->mVecs[0].mLen -= cut;
    }
    *(s16 *)(arg0 + 2) = 0;
    *(s16 *)(arg0 + 2) = AT_IP6_Chksum(addr, dst, 0x3A, list, 1);
    r = AT_IP6_Send(list, dst, addr, 0, 0x3A);
    AT_VP_FreeBuffs(list);
    return r;
}



s16 AT_ICMP6_SendInfo(u8 arg0, s8 arg1, s32 arg2, s32 arg3, u8 *arg4, s32 arg5) {
    IoList* list = (IoList*)arg4;
    s16 r;
    struct {
        u8 mA;
        s8 mB;
        s16 mSum;
    } hdr;

    if (AT_IP6_IsMulticast(arg2) != 0 || AT_IP6_IsUnspecified(arg2) != 0) {
        r = AT_IP6_SrcAddrSel(arg2, arg3, arg5);
        if (r < 0) {
            return r;
        }
    }
    switch (arg0) {
    case 0x81:
        AT_VP_IncVptr(&list->mVecs[list->mCount - 1].mCur, 4);
        list->mVecs[list->mCount - 1].mLen -= 4;
        list->mVecs[list->mCount].mLen = 4;
        AT_VP_SetVptrLocal(&list->mVecs[list->mCount].mCur, &hdr);
        list->mCount++;
        break;
    default:
        return -1;
    }
    hdr.mA = arg0;
    hdr.mB = arg1;
    hdr.mSum = 0;
    hdr.mSum = AT_IP6_Chksum(arg2, arg3, 0x3A, arg4, 1);
    if (AT_IP6_Send(arg4, arg3, arg2, 0, 0x3A) != 0) {
        return -1;
    }
    return 0;
}
