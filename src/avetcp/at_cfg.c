/* AVE-TCP: the stack's memory layout and the default settings of its
 * modules: the size the configuration needs, carving the caller's block
 * into the tables, and each module's "default settings" fill function
 * (constants and its static areas). */
#include "avetcp/avetcp.h"

/* The stack's configuration (0x20 bytes). */
typedef struct AveConfig {
    /* 0x00 */ s16 m0;
    /* 0x02 */ s16 m2;
    /* 0x04 */ u16 mNumA;   /* 0x44-byte entries */
    /* 0x06 */ u16 mNumTcb; /* TCP connections (0x55C bytes) */
    /* 0x08 */ s32 m8;
    /* 0x0C */ s32 mC;
    /* 0x10 */ s32 m10;
    /* 0x14 */ s32 m14;
    /* 0x18 */ s32 m18;
    /* 0x1C */ u16 m1C;
} AveConfig;

/* A 0x28-byte block of settings, copied whole. */
typedef struct Words40 {
    u32 m[10];
} Words40;

/* The configuration's values (small data). */

u32 PP_ComSetBuff(AveConfig* c, u32 p, u32 end);
u32 AT_SetRtosBuff(AveConfig* c, u32 p, u32 end); /* lays out its pools from p; returns the next free byte */
u32 AT_SetGCBufferBuff(AveConfig* c, u32 p, u32 end);
s32 AT_GetInitParam(AveConfig* c);
s16 AT_CheckGCBufferParam(AveConfig* c);
s32 AT_GetRtosBuffSize(AveConfig* c);
s32 AT_GetGCBufferBuffSize(AveConfig* c);
void dixif_term(s32 a);
void dixif_init(void);
void dixif_receive_type(void);
void dixif_close_type(void);
void dixif_set_multicast(void);
void dixif_rm_multicast(void);
void dixif_get_macaddress(void);
void dixif_send(void);

static u8 at_dns_cb[0x1e0]; /* the modules' static areas */
static u8 at_dns_name_cache[0x11c0];
static u8 at_dns_addr_cache[0x20c0];
static u8 at_dns_addr[0x500];
static u8 at_dns_buffer_entry[0x48];
static u8 at_dns_buffer_data[0x1200];
static u8 at_dns_name_server[0x28];
static u8 at_ip6_header[0x28];
static u8 at_ip6_cb[0x34];
static u8 at_ip6_pmtu[0xc6];
static u8 at_ip6_alias[0x18c];
static u8 at_ip6_addr[0x90];
static u8 at_ip6_route[0x444];
static u8 at_ndp_pendata[0xbb8];
static u8 at_ndp_default[0x120];
static u8 at_ndp_neigh[0x240];
static u8 at_ndp_pending[0x70];
static u8 at_ip4_cb[0x1c];
static u8 at_ip4_alias[0xd8];
static u8 at_ip4_addr[0x54];
static u8 at_ip4_route[0x208];
static u8 at_reasm_frgment[0x180];
static u8 at_reasm_frgpkt[0x68];
static u8 at_mp_mempool[0x4000];
static u8 at_mp_mcb[0x78];
static u8 at_vp_buffs[0x30c];
static u8 at_arp_send[0x1c];
static u8 at_arp_pendata[0xbb8];
static u8 at_arp_extaddr[0x6c];
static u8 at_arp_pending[0x20];
static u8 at_arp_cb[0x60];
static u8 at_arp_cache[0x1800];
static u8 at_dl_tab[0x9c];
static u8 at_dix_buffer[0x2fc0];
static u8 at_dix_dh[0x30];
static u8 at_dix_dev[0x10];
static u8 at_dix_switch[0x1c];
static u8 at_lb_buffer[0xa00];
static s16 AT_GC_CfgFlag; /* which modules have their settings */
static u32 at_udp_cb; /* the block's start */
static u32 at_tcp_cb; /* the connection table */
static s32 debug_buffer_size;
static s32 dump_buffer_size;
static u16 at_dns_interval[3];
s16 AT_use_dix = 1;
u16 udp_port_num = 8;
u16 tcp_port_num = 8;
s32 tcp_window_size_max = 0x2000;
s16 AT_use_ppp = 1;
s32 os_thread_stack_size = 0x2000;
s32 serial_send_buffer_size = 0x2000;
u16 ether_buffer_num = 0x20;

/* Carves the caller's block (mem, size) into the stack's tables. */
s32 AT_SetWorkArea(u32 mem, s32 size) {
    s32 unused0; /* frame filler */
    AveConfig cfg;
    u32 end;
    s32 need;
    u32 p;

    end = mem + size;
    need = AT_GetInitParam(&cfg);
    if (size < 0) {
        return -1;
    }
    if (size < need) {
        return -1;
    }
    at_udp_cb = mem;
    p = mem;
    p += cfg.mNumA * 0x44;
    if (p > end) {
        return -1;
    }
    at_tcp_cb = p;
    p += cfg.mNumTcb * 0x55C;
    if (p > end) {
        return -1;
    }
    p = AT_SetRtosBuff(&cfg, p, end);
    if (p == 0) {
        return -1;
    }
    if (cfg.m2 != 0) {
        p = PP_ComSetBuff(&cfg, p, end);
        if (p == 0) {
            return -1;
        }
    }
    if (AT_SetGCBufferBuff(&cfg, p, end) == 0) {
        return -1;
    }
    return 0;
}



/* Sets the configuration (checking its counts); returns the size it needs. */
s32 AT_SetInitParam(AveConfig* c) {
    if (c->mNumA > 0x200) {
        return -1;
    }
    if (c->mNumTcb > 0x400) {
        return -1;
    }
    if (c->m8 < 0x400 || c->m8 > 0xFFFF) {
        return -1;
    }
    if (AT_CheckGCBufferParam(c) < 0) {
        return -1;
    }
    AT_use_dix = c->m0;
    AT_use_ppp = c->m2;
    udp_port_num = c->mNumA;
    tcp_port_num = c->mNumTcb;
    tcp_window_size_max = c->m8;
    os_thread_stack_size = c->mC;
    serial_send_buffer_size = c->m10;
    debug_buffer_size = c->m14;
    dump_buffer_size = c->m18;
    ether_buffer_num = c->m1C;
    return AT_GetInitParam(0);
}



/* The current configuration (into c, if given) and the size it needs. */
s32 AT_GetInitParam(AveConfig* c) {
    AveConfig local;
    s32 total;
    AveConfig* p;
    s32 sizeTcb;
    s32 sizeA;

    if (c == 0) {
        p = &local;
    } else {
        p = c;
    }
    p->m0 = AT_use_dix;
    p->m2 = AT_use_ppp;
    p->mNumA = udp_port_num;
    sizeA = udp_port_num * 0x44;
    p->mNumTcb = tcp_port_num;
    sizeTcb = tcp_port_num * 0x55C;
    p->m10 = serial_send_buffer_size;
    total = sizeA + sizeTcb;
    total += serial_send_buffer_size;
    p->m8 = tcp_window_size_max;
    p->mC = os_thread_stack_size;
    p->m14 = debug_buffer_size;
    p->m18 = dump_buffer_size;
    total += AT_GetRtosBuffSize(p);
    p->m1C = ether_buffer_num;
    total += AT_GetGCBufferBuffSize(p);
    return total;
}



void AT_DNS_Unassign(void) {
    AT_GC_CfgFlag &= ~8;
}



void AT_DNS_Assign(u8* p) {
    u8 *gb = (u8 *)at_dns_cb;
    *(u16*)(p + 0x2) = 0;
    *(u32*)(p + 0x4) = (u32)at_dns_interval;
    at_dns_interval[0] = 2;
    at_dns_interval[1] = 4;
    at_dns_interval[2] = 8;
    *(u16*)(p + 0x8) = 2;
    *(u32*)(p + 0xC) = (u32)(gb + 0x4BA8);
    *(u16*)(p + 0x12) = 6;
    *(u16*)(p + 0x14) = 0x200;
    *(u32*)(p + 0x18) = (u32)(gb + 0x39A8);
    *(u16*)(p + 0x1C) = 9;
    *(u32*)(p + 0x20) = (u32)(gb + 0x3960);
    *(u16*)(p + 0x24) = 0x20;
    *(u32*)(p + 0x2C) = (u32)(gb + 0x3460);
    *(u16*)(p + 0x26) = 0x10;
    *(u32*)(p + 0x30) = (u32)(gb + 0x13A0);
    *(u16*)(p + 0x28) = 0x10;
    *(u32*)(p + 0x34) = (u32)(gb + 0x1E0);
    *(u16*)(p + 0x38) = 8;
    *(u32*)(p + 0x3C) = (u32)gb;
    AT_GC_CfgFlag |= 8;
}



void AT_TCP_Unassign(void) {
}



void AT_TCP_Assign(u8* p) {
    *(s16*)(p + 0x4) = (s16)tcp_port_num;
    *(u32*)(p + 0x8) = tcp_window_size_max;
    *(u32*)(p + 0xc) = tcp_window_size_max;
    *(u16*)(p + 0xa0) = 0x64;
    *(u32*)(p + 0x0) = at_tcp_cb;
}



void AT_UDP_Unassign(void) {
}



void AT_UDP_Assign(u8* p) {
    *(s16*)(p + 0x0) = (s16)udp_port_num;
    *(u32*)(p + 0x8) = at_udp_cb;
}



void AT_IP6_Unassign(void) {
}



void AT_IP6_Assign(u8* p) {
    *(u16*)(p + 0x0) = 0x1;
    *(u16*)(p + 0xc) = 0x0;
    *(u32*)(p + 0x10) = 0x0;
    *(u8*)(p + 0x14) = 0x40;
    *(u32*)(p + 0x4) = (u32)at_ip6_cb;
    *(Words40*)(p + 0x18) = *(Words40*)at_ip6_header;
}



void AT_IP6_ROUTE_Unassign(void) {
}



void AT_IP6_ROUTE_Assign(u8* p) {
    u8 *gb = (u8 *)at_dns_cb;
    *(u16*)(p + 0x0) = 0x1a;
    *(u16*)(p + 0x2) = 0x3;
    *(u16*)(p + 0x4) = 0x9;
    *(u16*)(p + 0x14) = 0x9;
    *(u16*)(p + 0x6) = 0x1;
    *(u16*)(p + 0xa) = 0x1;
    *(u16*)(p + 0x8) = 0x1;
    *(u16*)(p + 0xc) = 0x1;
    *(u16*)(p + 0x10) = 0x1;
    *(u16*)(p + 0xe) = 0x2;
    *(u16*)(p + 0x16) = 0x1e;
    *(u16*)(p + 0x12) = 0x500;
    *(u32*)(p + 0x18) = (u32)(gb + 0x4F10);
    *(u32*)(p + 0x1c) = (u32)(gb + 0x4E80);
    *(u32*)(p + 0x20) = (u32)(gb + 0x4CF4);
    *(u32*)(p + 0x24) = (u32)(gb + 0x4C2C);
}



void AT_NDP_Unassign(void) {
}



void AT_NDP_Assign(u8* p) {
    u8 *gb = (u8 *)at_dns_cb;
    *(u16*)(p + 0x0) = 0x2;
    *(u16*)(p + 0x2) = 0x8;
    *(u16*)(p + 0x4) = 0x8;
    *(u16*)(p + 0x14) = 0x5dc;
    *(u32*)(p + 0x8) = (u32)(gb + 0x626C);
    *(u32*)(p + 0xc) = (u32)(gb + 0x602C);
    *(u32*)(p + 0x10) = (u32)(gb + 0x5F0C);
    *(u32*)(p + 0x18) = (u32)(gb + 0x5354);
}



void AT_IP4_Unassign(void) {
}



void AT_IP4_Assign(u8* p) {
    *(u16*)(p + 0x0) = 0x1;
    *(u8*)(p + 0xa) = 0x0;
    *(u8*)(p + 0xb) = 0x78;
    *(u32*)(p + 0x4) = (u32)at_ip4_cb;
}



void AT_IP4_ROUTE_Unassign(void) {
}



void AT_IP4_ROUTE_Assign(u8* p) {
    *(u16*)(p + 0x0) = 0x1a;
    *(u16*)(p + 0x2) = 0x3;
    *(u16*)(p + 0x4) = 0x9;
    *(u16*)(p + 0x6) = 0x240;
    *(u32*)(p + 0x8) = (u32)(at_dns_cb + 0x6424);
    *(u32*)(p + 0xc) = (u32)(at_dns_cb + 0x63D0);
    *(u32*)(p + 0x10) = (u32)(at_dns_cb + 0x62F8);
}



void AT_REASM_Unassign(void) {
}



void AT_REASM_Assign(u8* p) {
    *(u16*)(p + 0x0) = 0x2;
    *(u16*)(p + 0x2) = 0x10;
    *(u16*)(p + 0x4) = 0x8;
    *(u32*)(p + 0x8) = (u32)at_reasm_frgpkt;
    *(u32*)(p + 0xc) = (u32)at_reasm_frgment;
}



void AT_MP_Unassign(void) {
}



void AT_MP_Assign(u8* p) {
    *(u16*)(p + 0x0) = 0x2;
    *(u16*)(p + 0x2) = 0x2000;
    *(u32*)(p + 0x4) = (u32)at_mp_mcb;
    *(u32*)(p + 0x8) = (u32)at_mp_mempool;
}



void AT_VP_Unassign(void) {
}



void AT_VP_Assign(u8* p) {
    *(u16*)(p + 0x0) = 0x5;
    *(u32*)(p + 0x4) = (u32)at_vp_buffs;
}



void AT_ARP_Unassign(void) {
    AT_GC_CfgFlag &= ~4;
}



void AT_ARP_Assign(u8* p) {
    *(u16*)(p + 0x0) = 0x100;
    *(u16*)(p + 0x2) = 3;
    *(u16*)(p + 0x4) = 2;
    *(u16*)(p + 0x6) = 0x5DC;
    *(u16*)(p + 0x8) = 9;
    *(u16*)(p + 0xA) = 0x14;
    *(u16*)(p + 0xC) = 3;
    *(u32*)(p + 0x10) = (u32)(at_dns_cb + 0xB858);
    *(u32*)(p + 0x14) = (u32)(at_dns_cb + 0xB7F8);
    *(u32*)(p + 0x1C) = (u32)(at_dns_cb + 0xB7D8);
    *(u32*)(p + 0x18) = (u32)(at_dns_cb + 0xB76C);
    *(u32*)(p + 0x20) = (u32)(at_dns_cb + 0xABB4);
    *(u32*)(p + 0x24) = (u32)(at_dns_cb + 0xAB98);
    AT_GC_CfgFlag |= 4;
}



void AT_DL_Unassign(void) {
}



void AT_DL_Assign(u8* p) {
    *(u16*)(p + 0x0) = 0x3;
    *(u32*)(p + 0x4) = (u32)at_dl_tab;
}



void AT_DIX_Unassign(void) {
    AT_GC_CfgFlag &= ~2;
    dixif_term(0);
}



void AT_DIX_Assign(u8* p) {
    u8* hi = at_dns_cb + 0x10000;

    *(u32*)(hi + 0xF4) = (u32)dixif_init;
    *(u32*)(hi + 0xF8) = (u32)dixif_receive_type;
    *(u32*)(hi + 0xFC) = (u32)dixif_close_type;
    *(u32*)(hi + 0x100) = (u32)dixif_set_multicast;
    *(u32*)(hi + 0x104) = (u32)dixif_rm_multicast;
    *(u32*)(hi + 0x108) = (u32)dixif_get_macaddress;
    *(u32*)(hi + 0x10C) = (u32)dixif_send;
    *(u16*)(p + 0x0) = 1;
    *(u16*)(p + 0x2) = 1;
    *(u16*)(p + 0x4) = 3;
    *(u16*)(p + 0x6) = 8;
    *(u32*)(p + 0x8) = (u32)(hi + 0xF4);
    *(u32*)(p + 0xC) = (u32)(hi + 0xE4);
    *(u32*)(p + 0x10) = (u32)(hi + 0xB4);
    *(u32*)(p + 0x14) = (u32)(hi - 0x2F0C);
    AT_GC_CfgFlag |= 2;
}



void AT_GC_SetCfgFlag(s32 flag, s16 on) {
    if (on != 0) {
        AT_GC_CfgFlag |= flag;
        return;
    }
    AT_GC_CfgFlag &= ~flag;
}



s32 AT_GC_CheckCfgFlag(s32 flag) {
    return AT_GC_CfgFlag & flag;
}
