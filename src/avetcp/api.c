/* AVE-TCP: the UDP layer (its control blocks, "UCB") and the stack's start
 * and stop, the lock wrappers and the timer-task API. */
#include "avetcp/avetcp.h"
#include "task.h"
#include "udp.h"

void AT_WaitSemaphore(void* lock);
void AT_SignalSemaphore(void* lock);
#define LOCK() AT_WaitSemaphore(AT_TaskParam[0])
#define UNLOCK() AT_SignalSemaphore(AT_TaskParam[0])

void AT_memset(void* dst, s32 c, u32 size); /* fills bytes */
void AT_GetCounter(s32* r);                     /* a random number */
void AT_UDP_Unassign(void* state);
void AT_UDP_Assign(void* state);
void AT_VP_SetVptrLocal(BufCursor* c, u32 addr);
void AT_API_ASRCall(s16 n, s32 cb, s16 kind, s16 event); /* reports a socket event */
u16 AT_IP_Chksum(AveAddr* a, AveAddr* b, s32 proto, IoList* list, s32 mode); /* the checksum */
s16 AT_IP_IsBroadcast(AveAddr* to, s32 a);
s16 AT_IP_IsAnyAddress(AveAddr* a);              /* the address is unset */
s16 AT_IP_AddrCmp(AveAddr* a, AveAddr* b);  /* compares addresses */
s32 AT_IP_IsReachable(AveAddr* a, AveAddr* b);
s16 AT_IP_SetSrcFromDst(AveAddr* a, AveAddr* b);
s16 AT_IP_Send(IoList* list, AveAddr* to, AveAddr* from, s32 a, s32 b, s32 proto);
s32 AT_IP_MatchMyIpaddr(AveAddr* a);
s16 AT_DL_Set_MTU(s16 n, s16 mtu);
s32 AT_API_UdpRecv();
void AT_API_rcv_call(RecvCallback cb, void* info, IoList* list);
s32 AT_TASK_ResetTimer(void (*task)(void));
s32 AT_TASK_SetTimer(s32 ms, s32 a, void (*task)(void));
void OSReport(const char* fmt, ...);

#define gUdp AT_UdpParam

/* A UDP header. */
typedef struct UdpHdr {
    /* 0x0 */ u16 mSrc;
    /* 0x2 */ u16 mDst;
    /* 0x4 */ u16 mLen;
    /* 0x6 */ u16 mSum;
} UdpHdr;

u16 AT_UDP_GenerateMyPort(void);

static u32 call_count_461;
const char* const AveTcpGcBuild = "\nAVE-TCPv6.0 for GC Ver 1.27 Build:May 18 2004 15:21:00 SDKVER 20Apr2004\n";
const char AT_Version[] = "AVE-TCPv6.0 SDK Release 2.0";
const char AT_Copyright[] = "Copyright (C) 1992-2001 ACCESS CO.,LTD. All rights are reserved by ACCESS CO.,LTD., whether the whole or part of the source code including any modifications is concerned. ";
const char AT_BuildDate[] = "Built on May 18 2004 15:21:00.";
const char AT_Module[] = "The AVE-TCPv6.0 contains loopback dix arp ppp ipv4 ipv4_forward ipv6 ipv6_forward tcp_fast_recovery tcp_keep_ooo_segment tcp_sack tcp_large_window dns module(s).";

static inline s16 PortUsed(UdpState* st, u16 port) {
    s16 i;
    Ucb* u;

    u = st->mUcbs;
    for (i = 0; i < st->mCount; i++, u++) {
        if (u->mUsed == 1 && port == u->mLocalPort) {
            return 1;
        }
    }
    return 0;
}

/* Sets interface n's MTU (kind 1 only). */
s16 if_set_opt(s16 n, s32 kind, u32 mtu) {
    s16 r;

    if (n < 0) {
        return -2;
    }
    LOCK();
    switch (kind) {
    case 1:
        if (mtu < 0x240 || mtu > 0x7FFF) {
            r = -2;
        } else {
            r = AT_DL_Set_MTU(n, mtu);
            if (r != 0) {
                r = -2;
            }
        }
        break;
    default:
        r = -2;
        break;
    }
    UNLOCK();
    return r;
}


s32 AT_TASK_Stop(void);
s32 AT_DL_Term(void);
s32 AT_NDP_Term(void);
s32 AT_IP6_Close(void);
s32 AT_IP4_RouteTerm(void);
s32 AT_IP6_Term(void);
s32 AT_IP4_Term(void);
s32 AT_REASM_Term(void);
s32 AT_TCP_Term(void);
s32 AT_VP_Term(void);
s32 AT_MP_Term(void);
s32 AT_TASK_Term(void);
s16 AT_TASK_Init(u32 n);
s16 AT_MP_Init(void);
s16 AT_VP_Init(void);
s16 AT_TCP_Init(void);
s16 AT_REASM_Init(void);
s16 AT_UDP_Init(void);
s32 AT_UDP_Term(void);
s16 AT_IP4_Init(void);
s16 AT_IP6_Init(void);
s16 AT_IP4_RouteInit(void);
s16 AT_IP6_Open(void);
s16 AT_NDP_Init(void);
s16 AT_DL_Init(void);
s16 AT_TASK_Start(void);


s32 avetcp_term(void) {
    AT_TASK_Stop();
    AT_DL_Term();
    AT_NDP_Term();
    AT_IP6_Close();
    AT_IP4_RouteTerm();
    AT_IP6_Term();
    AT_IP4_Term();
    AT_REASM_Term();
    AT_UDP_Term();
    AT_TCP_Term();
    AT_VP_Term();
    AT_MP_Term();
    AT_TASK_Term();
    return 0;
}




/* Starts the stack, module by module (stopping the started ones when one
 * fails).
 * NONMATCHING (99%): the original tests the build string's first byte with
 * cmpwi (lbz, no extsb), and this gives cmplwi. '\n', [0] and a u8 pointer
 * make no difference. */
s16 avetcp_init(void) {
    s16 r;
    s32 build = *AveTcpGcBuild;

    if (build != 0xA) {
        return -1;
    }
    if (call_count_461 == 0) {
        OSReport("<< Network SDK - avetcp.a  Ver.1.27 build:May 18 2004 15:21:00>>\n");
    }
    r = AT_TASK_Init(call_count_461++);
    if (r < 0) {
        goto out;
    }
    r = AT_MP_Init();
    if (r < 0) {
        goto stop1;
    }
    r = AT_VP_Init();
    if (r < 0) {
        goto stop2;
    }
    r = AT_TCP_Init();
    if (r < 0) {
        goto stop3;
    }
    r = AT_UDP_Init();
    if (r < 0) {
        goto stop4;
    }
    r = AT_REASM_Init();
    if (r < 0) {
        goto stop5;
    }
    r = AT_IP4_Init();
    if (r < 0) {
        goto stop6;
    }
    r = AT_IP6_Init();
    if (r < 0) {
        goto stop7;
    }
    r = AT_IP4_RouteInit();
    if (r < 0) {
        goto stop8;
    }
    r = AT_IP6_Open();
    if (r < 0) {
        goto stop9;
    }
    r = AT_NDP_Init();
    if (r < 0) {
        goto stop10;
    }
    r = AT_DL_Init();
    if (r < 0) {
        goto stop11;
    }
    r = AT_TASK_Start();
    if (r >= 0) {
        return 0;
    }
    AT_DL_Term();
stop11:
    AT_NDP_Term();
stop10:
    AT_IP6_Close();
stop9:
    AT_IP4_RouteTerm();
stop8:
    AT_IP6_Term();
stop7:
    AT_IP4_Term();
stop6:
    AT_REASM_Term();
stop5:
    AT_UDP_Term();
stop4:
    AT_TCP_Term();
stop3:
    AT_VP_Term();
stop2:
    AT_MP_Term();
stop1:
    AT_TASK_Term();
out:
    return r;
}



s32 unlock_at_sem(void) {
    UNLOCK();
    return 0;
}



s32 lock_at_sem(void) {
    LOCK();
    return 0;
}



/* Stops a timer task. */
s32 reset_at_timer(void (*task)(void)) {
    s32 r;

    if (task == 0) {
        return -2;
    }
    LOCK();
    r = AT_TASK_ResetTimer(task);
    UNLOCK();
    return r;
}



/* Starts a timer task every ms milliseconds. */
s32 set_at_timer(void (*task)(void), s32 ms) {
    s32 r;

    if (task == 0) {
        return -2;
    }
    if (ms <= 0) {
        return -2;
    }
    LOCK();
    r = AT_TASK_SetTimer(ms, 0, task);
    UNLOCK();
    return r;
}


/* What a raw-IP receive callback is given. */
typedef struct RawRecvInfo {
    /* 0x00 */ s16 mHandle;
    /* 0x02 */ s16 mLen;
    /* 0x04 */ s32 m4;
    /* 0x08 */ u8 mSrc[0x10];
    /* 0x18 */ u8 mDst[0x10];
} RawRecvInfo;


/* A raw datagram for a socket: hands it to the receive callback. */
s32 AT_API_Ip6Recv(IoList* list, const u8* src, const u8* dst, RecvCallback cb, s32 n) {
    RawRecvInfo info;

    info.mHandle = n | 0xC00;
    info.mLen = list->unk8 - list->mVecs[0].mLen;
    info.m4 = 0;
    AT_memcpy(info.mSrc, src, 0x10);
    AT_memcpy(info.mDst, dst, 0x10);
    if (cb != 0) {
        AT_API_rcv_call(cb, &info, list);
    }
    return 0;
}
