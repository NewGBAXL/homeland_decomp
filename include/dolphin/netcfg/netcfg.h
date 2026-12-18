/* Dolphin SDK NETCFG, the network settings library (Aug 2004). It reads the
 * "__NETCONFIG.INF" memory card file that the system's network setup disc
 * writes. No public header: the names are descriptive, taken from what each
 * function reads (see src/dolphin/netcfg/NETCFG.c). */
#ifndef _NETCFG_NETCFG_H_
#define _NETCFG_NETCFG_H_

#include <dolphin/types.h>
#include <dolphin/card.h>

#ifdef __cplusplus
extern "C" {
#endif

/* NETCFGGetConnectionType */
#define NETCFG_TYPE_DHCP   0
#define NETCFG_TYPE_PPPOE  1
#define NETCFG_TYPE_STATIC 2
#define NETCFG_TYPE_NONE   3

/* NETCFGData.flags */
#define NETCFG_FLAG_DNS      0x0001 /* DNS servers set by hand */
#define NETCFG_FLAG_PASSWORD 0x0002 /* the PPPoE password is saved */
#define NETCFG_FLAG_JOIN     0x0080 /* build the three strings from parts */

/* Results */
#define NETCFG_RESULT_READY      0
#define NETCFG_RESULT_CORRUPT    -1 /* neither copy's digest matches */
#define NETCFG_RESULT_NOT_INIT   -2
#define NETCFG_RESULT_NO_SETTING -3
#define NETCFG_RESULT_NO_DNS     -4
#define NETCFG_RESULT_UNUSABLE   -6

/* The file: a 0x2000-byte card header, then two copies of the settings, each
 * a 0x200-byte NETCFGHeader followed by 0x1E00 bytes of NETCFGData. */
#define NETCFG_CARD_HEADER_SIZE 0x2000
#define NETCFG_HEADER_SIZE      0x200
#define NETCFG_DATA_SIZE        0x1E00

typedef struct NETCFGHeader {
    /* 0x00 */ u8 unk0[0x20];
    /* 0x20 */ u8 unk20[0x20];
    /* 0x40 */ u8 digest[16]; /* MD5 */
    /* 0x50 */ s8 serial;     /* the newer copy wins */
    /* 0x51 */ u8 valid;
} NETCFGHeader;

typedef struct NETCFGData {
    /* 0x000 */ u32 dns[2];
    /* 0x008 */ u32 address;
    /* 0x00C */ u32 netmask;
    /* 0x010 */ u32 gateway;
    /* 0x014 */ u16 mtu;
    /* 0x016 */ u16 flags;
    /* 0x018 */ u8 type;
    /* 0x019 */ u8 unk19;
    /* 0x01A */ u8 unk1A;
    /* 0x01B */ u8 parts; /* which parts the joined strings use */
    /* 0x01C */ char user[0x100];
    /* 0x11C */ u8 password[0x100]; /* scrambled */
    /* 0x21C */ char serviceName[0x80];
    /* 0x29C */ char hostName[0x100];
    /* 0x39C */ char str39C[0x40];
    /* 0x3DC */ char str3DC[0x40];
    /* 0x41C */ char str41C[0x40];
    /* 0x45C */ u8 unk45C[4];
    /* 0x460 */ char str460[4];
    /* 0x464 */ char str464[4];
    /* 0x468 */ char str468[NETCFG_DATA_SIZE - 0x468];
} NETCFGData;

/* The library's state (.bss). */
typedef struct NETCFGWork {
    /* 0x000 */ NETCFGHeader* header;
    /* 0x004 */ NETCFGData* data;
    /* 0x008 */ char str8[0x40];
    /* 0x048 */ char str48[0x40];
    /* 0x088 */ char str88[0x40];
    /* 0x0C8 */ u8 password[0x100]; /* descrambled */
} NETCFGWork;

extern NETCFGWork* __NETCFGWork;

void NETCFGInit(void);
s32 NETCFGSetConfigData(const u8* file);

s32 NETCFGGetConnectionType(u8* type);
s32 NETCFGGetDnsAddress(s32 index, u32* address);
s32 NETCFGGetConnectionId(char** user);
s32 NETCFGGetConnectionPassword(char** password);
s32 NETCFGGetMtu(u32* mtu);
s32 NETCFGGetIpAddress(u32* address);
s32 NETCFGGetNetmask(u32* netmask);
s32 NETCFGGetDefaultRouter(u32* gateway);
s32 NETCFGGetDhcpHostname(char** name);
s32 NETCFGGetPppoeServiceName(char** name);

void NETCFGDecode(u8* buf);
BOOL NETCFGCheckData(const void* data, u32 length, const u8* digest);
BOOL NETCFGIsConfigFile(u8 attr, const CARDStat* stat);

#ifdef __cplusplus
}
#endif

#endif
