/* AVE-TCP: icmp4 (m2c draft; see docs/avetcp.md).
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

s16 AT_ICMP4_Recv(u8 *arg0, s32 arg1, s32 arg2) {
    s16 temp_r3;
    s32 sp4C;
    u32 var_r26;
    s32 sp48;
    u8 sp44[0x4];
    s32 sfill1;
    u8 sp2C[0x12];
    u8 * var_r28;
    u8 sp24;
    s32 var_r0;
    s32 sp20;
    s16 sfill0;
    s32 var_r3;
    u8 *temp_r3_2;
    u8 *var_r27;
    u8 * temp_r26;
    u8 * temp_r4;

    temp_r26 = arg0 + 0x18;
    AT_VP_SetVptrLocal(&sp4C, sp44);
    AT_VP_Vmemcpy((BufCursor*)((u8*)&sp4C), (BufCursor*)(temp_r26 + 4), (u32)(8));
    if (AT_IP4_DataChksum(arg0, 0) != 0) {
        return -1;
    }
    switch (sp44[0]) {                               /* switch 1 */
    case 8:                                         /* switch 1 */
        temp_r3_2 = AT_VP_AllocBuffs();
        if (temp_r3_2 == NULL) {
            return -0x101;
        }
        {
            IoList *in = (IoList *)arg0;
            IoList *out = (IoList *)temp_r3_2;
            IoVec *src;

            out->mCount = in->mCount - 1;
            out->unk8 = in->unk8 - in->mVecs[0].mLen;
            src = (IoVec *)(arg0 + in->mCount * sizeof(IoVec));
            for (var_r26 = 0; var_r26 < (u32)out->mCount; var_r26++) {
                out->mVecs[var_r26].mLen = src->mLen;
                AT_memcpy(&out->mVecs[var_r26].mCur, &(src--)->mCur, 8);
            }
        }
        temp_r3 = AT_ICMP4_SendInfo(0, 0, arg2, arg1, temp_r3_2);
        if (temp_r3 < 0) {
            AT_VP_FreeBuffs(temp_r3_2);
            return temp_r3;
        }
        AT_VP_FreeBuffs(temp_r3_2);
        return 0;
    case 3:                                         /* switch 1 */
        AT_VP_IncVptr((BufCursor*)(temp_r26 + 4), (u32)(8));
        AT_VP_SetVptrLocal(&sp4C, sp2C);
        AT_VP_Vmemcpy((BufCursor*)((u8*)&sp4C), (BufCursor*)(temp_r26 + 4), (u32)(0x14));
        AT_VP_IncVptr((BufCursor*)(temp_r26 + 4), (u32)((sp2C[0] * 4) & 0x3C));
        switch ((s32) (*(u8 *)(sp2C + 0x9))) {                       /* switch 2; irregular */
        case 6:                                     /* switch 2 */
            break;
        case 17:                                    /* switch 2 */
            AT_VP_SetVptrLocal(&sp4C, &sp24);
            AT_VP_Vmemcpy((BufCursor*)((u8*)&sp4C), (BufCursor*)(temp_r26 + 4), (u32)(8));
            AT_UDP_ComeIcmpUnreach((u16) sp24, (*(u8 *)(sp44 + 0x1)));
            break;
        }
        return 0;
    case 5:                                         /* switch 1 */
        AT_VP_IncVptr((BufCursor*)(temp_r26 + 4), (u32)(8));
        AT_VP_SetVptrLocal(&sp4C, sp2C);
        AT_VP_Vmemcpy((BufCursor*)((u8*)&sp4C), (BufCursor*)(temp_r26 + 4), (u32)(0x14));
        switch ((s32) (*(u8 *)(sp44 + 0x1))) {                       /* switch 3; irregular */
        case 2:                                     /* switch 3 */
        case 0:                                     /* switch 3 */
            AT_memcpy(&sp20, &sp48, 4);
            if (!((*(u16 *)(sp2C + 0x10)) & 0x80000000)) {
                var_r3 = (*(u16 *)(sp2C + 0x10)) & 0xFF000000;
            } else if ((u32) (((*(u16 *)(sp2C + 0x10)) & 0xC0000000) + 0x80000000) == 0U) {
                var_r3 = (*(u16 *)(sp2C + 0x10)) & 0xFFFF0000;
            } else if ((u32) (((*(u16 *)(sp2C + 0x10)) & 0xE0000000) + 0x40000000) == 0U) {
                var_r3 = (*(u16 *)(sp2C + 0x10)) & 0xFFFFFF00;
            } else {
                var_r3 = 0;
            }
            if (!((*(u16 *)(sp2C + 0x10)) & 0x80000000)) {
                var_r0 = 0xFF000000;
            } else if ((u32) (((*(u16 *)(sp2C + 0x10)) & 0xC0000000) + 0x80000000) == 0U) {
                var_r0 = 0xFFFF0000;
            } else if ((u32) (((*(u16 *)(sp2C + 0x10)) & 0xE0000000) + 0x40000000) == 0U) {
                var_r0 = -0x100;
            } else {
                var_r0 = 0;
            }
            AT_IP4_RecvRD(var_r3, sp20, var_r0, 2, arg1);
            break;
        case 3:                                     /* switch 3 */
            AT_memcpy(&sp20, &sp48, 4);
            AT_IP4_RecvRD((*(u16 *)(sp2C + 0x10)), sp20, -1, 6, arg1);
            break;
        }
        return 0;
    default:                                        /* switch 1 */
        return -1;
    case 0:                                         /* switch 1 */
    case 4:                                         /* switch 1 */
    case 11:                                        /* switch 1 */
    case 12:                                        /* switch 1 */
    case 13:                                        /* switch 1 */
    case 14:                                        /* switch 1 */
    case 17:                                        /* switch 1 */
    case 18:                                        /* switch 1 */
        return 0;
    }
}



/* An IPv4 header (as in ip4.c). */
typedef struct IpHdr {
    u8 mVhl;     /* 0x00 */
    u8 mTos;     /* 0x01 */
    u16 mLen;    /* 0x02 */
    u16 mId;     /* 0x04 */
    u16 mFrag;   /* 0x06 */
    u8 mTtl;     /* 0x08 */
    u8 mProto;   /* 0x09 */
    u16 mSum;    /* 0x0A */
    u32 mSrc;    /* 0x0C */
    u32 mDst;    /* 0x10 */
} IpHdr;

/* An ICMP header's first word. */
typedef struct IcmpHdr {
    u8 mType;
    u8 mCode;
    u16 mSum;
} IcmpHdr;

/* Sends the 8-byte ICMP error header icmp about the IP packet ip (len
 * bytes) back to its source: the IP header and the first 8 bytes of
 * its data follow. Never about packets from "any", loopback or a
 * broadcast address, nor to a broadcast (RFC 1122 3.2.2). */
s16 AT_ICMP4_SendError(u8 *icmp, u8 *pkt, s16 len, s32 ifn) {
    IpHdr *ip = (IpHdr *)pkt;
    IcmpHdr *h = (IcmpHdr *)icmp;
    IoList *io;
    s16 n; /* the IP header length */
    s16 r;

    if (AT_IP4_IsAnyAddress(ip->mSrc) != 0 || AT_IP4_IsLoopbackAddr(ip->mSrc) != 0 ||
        AT_IP4_IsBroadcast(ip->mSrc, ifn) != 0) {
        return -1;
    }
    if (AT_IP4_IsBroadcast(ip->mDst, ifn) != 0) {
        return -1;
    }
    io = (IoList *)AT_VP_AllocBuffs();
    if (io == NULL) {
        return -1;
    }
    n = (ip->mVhl & 0xF) << 2;
    len = len < n + 8 ? len : n + 8;
    io->mCount = 0;
    io->unk8 = len;
    io->mVecs[io->mCount].mLen = len;
    AT_VP_SetVptrLocal(&io->mVecs[io->mCount].mCur, pkt);
    io->mCount++;
    io->unk8 += 8;
    io->mVecs[io->mCount].mLen = 8;
    AT_VP_SetVptrLocal(&io->mVecs[io->mCount].mCur, icmp);
    io->mCount++;
    h->mSum = 0;
    h->mSum = AT_IP4_DataChksum(io, 1);
    r = AT_IP4_Send(io, ip->mSrc, ip->mDst, 0, 0, 0, 1);
    AT_VP_FreeBuffs(io);
    return r;
}



s16 AT_ICMP4_SendInfo(u8 arg0, s8 arg1, s32 arg2, s32 arg3, u8 *arg4) {
    IoList* list = (IoList*)arg4;
    BufCursor cur;
    struct {
        u8 mA;
        s8 mB;
        s16 mSum;
        u32 mNext; /* (the original keeps 8 bytes here) */
    } hdr;

    switch (arg0) {
    case 0:
        AT_VP_SetVptrLocal(&cur, &hdr);
        AT_VP_Vmemcpy(&cur, &list->mVecs[list->mCount - 1].mCur, 8);
        AT_VP_IncVptr(&list->mVecs[list->mCount - 1].mCur, 8);
        list->mVecs[list->mCount - 1].mLen -= 8;
        list->mVecs[list->mCount].mLen = 8;
        AT_VP_SetVptrLocal(&list->mVecs[list->mCount].mCur, &hdr);
        list->mCount++;
        break;
    default:
        return -1;
    }
    hdr.mA = arg0;
    hdr.mB = arg1;
    hdr.mSum = 0;
    hdr.mSum = AT_IP4_DataChksum(arg4, 1);
    if (AT_IP4_Send(arg4, arg3, arg2, 0, 0, 0, 1) != 0) {
        return -1;
    }
    return 0;
}
