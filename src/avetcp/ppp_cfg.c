/* AVE-TCP: a name-to-value lookup over a null-terminated table, plus two
 * stubs. */
#include "types.h"

typedef struct NamedEntry {
    const char* name;
    void* value;
} NamedEntry;

int AT_strcmp(const char* a, const char* b); /* compares two names (0: equal) */

/* AVE-TCP: the default configuration tables (buffer pools and their sizes
 * carved out of one static area) and small accessors. */
#include "types.h"

typedef struct PoolConfig10 {
    u8* mPools[10];
    u16 mSizes[10];
    u8 mA;
    u8 mB;
    u16 mC;
} PoolConfig10;

typedef struct PoolConfig3 {
    u8* mPools[3];
    u16 mSizes[3];
    u8 mA;
    u8 mB;
    u16 mC;
} PoolConfig3;

typedef struct NameConfig {
    u16 m0;
    u16 m2;
    u16 m4;
    u16 m6;
    u16 m8;
    const char* mNames[8];
    const u8* m2C;
    const u8* m30;
    const char* m34;
    u8 m38;
    const u8* m3C;
    const u8* m40;
    void* m44;
} NameConfig;

typedef struct BufConfig {
    u8* m0;
    u16 m4;
    u8* m8;
    u16 mC;
    u16 mE;
    u8* m10;
    u16 m14;
    void* m18;
    u16 m1C;
    u8* m20[7];
    u16 m3C[7];
    NameConfig* m4C;
} BufConfig;

typedef struct LinkConfig {
    u8 unk0[0xC];
    void* mC;
    u8* m10;
    u16 m14;
    u16 m16;
} LinkConfig;

typedef struct PoolConfig6 {
    u32 m0;
    u8* m4;
    u16 m8;
    u16 mA;
    u8* mC;
    u8* m10;
    u8* m14;
    u8* m18;
    u8* m1C;
    u16 m20;
    u16 m22;
    u16 m24;
    u16 m26;
    u16 m28;
} PoolConfig6;

void AT_memset(void* p, int c, u32 n);
void AT_WaitSemaphore(void* lock);
void AT_SignalSemaphore(void* lock);
void AT_DeleteSemaphore(void* lock);
void AT_TerminateTask(void* thread);
void AT_DeleteTask(void* thread);
s16 AT_CreateSemaphore(void* lock);
s16 AT_CreateTask(void (*entry)(void), void* thread);
void AT_StartTask(void* thread);
void AT_PppTimerTaskFunc(void);

static u8 at_ppp_auth_message[0x101]; /* the static pool area */
static u8 at_ppp_chap_cstring2[0x100];
static u8 at_ppp_chap_cstring1[0x100];
static u8 at_ppp_chap_mstring2[0x181];
static u8 at_ppp_chap_mstring1[0x181];
static u8 at_ppp_chap_value2[0x100];
static u8 at_ppp_chap_value1[0x100];
static u8 at_ppp_chap_challenge[0x80];
static u8 at_ppp_chap_username2[0x80];
static u8 at_ppp_chap_username1[0x80];
static u8 at_ppp_pap_password[0x80];
static u8 at_ppp_pap_username[0x80];
static u8 at_ppp_dial_default_modem[0x60];
static u8 at_ppp_dial_wait_string2[0x80];
static u8 at_ppp_dial_wait_string1[0x80];
static u8 at_ppp_dial_wait_buffer[0x80];
static u8 at_ppp_dial_send_buffer[0x80];
static u8 at_ppp_dial_dial_buffer[0x80];
static u8 at_ppp_dial_word_buffer[0x80];
static u8 at_ppp_dial_line_buffer[0x80];
static u8 at_ppp_dial_arg_pointer[0x10];
static u8 at_ppp_dial_arg_string[0x200];
static u8 at_ppp_dial_macro_string[0x18];
static u8 at_ppp_dl_buffer[0x1770];
static u8 at_ppp_mbuf_fsm_buffer[0x118];
static u8 at_ppp_mbuf_recv_buffer[0x898];
static u8 at_ppp_mbuf_send_buffer[0x898];
static u8 at_ppp_mbuf_raw_buffer[0x1018];
static u8 at_ppp_mbuf_lqdata_buffer[0x118];
static u8 at_ppp_mbuf_work_buffer[0x1134];
static u16 AT_GC_PppCfgFlag;
static u16 at_ppp_auth_message_len;
static u8 at_ppp_dial_arg_number[8];
static u8 at_ppp_dl_use[8];

void AT_PPP_CHAP_UnAssign(void) {
}

void AT_PPP_CHAP_Assign(PoolConfig10* c) {
    c->mPools[0] = at_ppp_auth_message + 0x90C;
    c->mPools[1] = at_ppp_auth_message + 0x88C;
    c->mPools[2] = at_ppp_auth_message + 0x80C;
    c->mPools[3] = at_ppp_auth_message + 0x70C;
    c->mPools[4] = at_ppp_auth_message + 0x60C;
    c->mPools[5] = at_ppp_auth_message + 0x488;
    c->mPools[6] = at_ppp_auth_message + 0x304;
    c->mPools[7] = at_ppp_auth_message + 0x204;
    c->mPools[8] = at_ppp_auth_message + 0x104;
    c->mPools[9] = at_ppp_auth_message;
    c->mSizes[0] = 0x80;
    c->mSizes[1] = 0x80;
    c->mSizes[2] = 0x80;
    c->mSizes[3] = 0x100;
    c->mSizes[4] = 0x100;
    c->mSizes[5] = 0x181;
    c->mSizes[6] = 0x181;
    c->mSizes[7] = 0x100;
    c->mSizes[8] = 0x100;
    c->mSizes[9] = 0x100;
    c->mA = 10;
    c->mB = 5;
    c->mC = 3;
}



void AT_PPP_PAP_UnAssign(void) {
}



void AT_PPP_PAP_Assign(PoolConfig3* c) {
    c->mPools[0] = at_ppp_auth_message + 0xA0C;
    c->mPools[1] = at_ppp_auth_message + 0x98C;
    c->mPools[2] = at_ppp_auth_message;
    c->mSizes[0] = 0x80;
    c->mSizes[1] = 0x80;
    c->mSizes[2] = 0x100;
    c->mA = 10;
    c->mB = 5;
    c->mC = 3;
}



void AT_PPP_AUTH_SetMessageLen(u16 v) {
    at_ppp_auth_message_len = v;
}



void AT_PPP_AUTH_MessageInit(void) {
    AT_memset(at_ppp_auth_message, 0, 0x101);
    at_ppp_auth_message_len = 0;
}



void AT_PPP_DIAL_UnAssign(void) {
}



void AT_PPP_DIAL_Assign(BufConfig* c) {
    c->m0 = at_ppp_auth_message + 0x107C;
    c->m4 = 6;
    c->m8 = at_ppp_auth_message + 0xE7C;
    c->mC = 4;
    c->mE = 0x80;
    c->m10 = at_ppp_auth_message + 0xE6C;
    c->m14 = 4;
    c->m18 = at_ppp_dial_arg_number;
    c->m1C = 4;
    c->m20[0] = at_ppp_auth_message + 0xDEC;
    c->m20[1] = at_ppp_auth_message + 0xD6C;
    c->m20[2] = at_ppp_auth_message + 0xCEC;
    c->m20[3] = at_ppp_auth_message + 0xC6C;
    c->m20[4] = at_ppp_auth_message + 0xBEC;
    c->m20[5] = at_ppp_auth_message + 0xB6C;
    c->m20[6] = at_ppp_auth_message + 0xAEC;
    c->m3C[0] = 0x80;
    c->m3C[1] = 0x80;
    c->m3C[2] = 0x80;
    c->m3C[3] = 0x80;
    c->m3C[4] = 0x80;
    c->m3C[5] = 0x80;
    c->m3C[6] = 0x80;
    c->m4C = (NameConfig*)(at_ppp_auth_message + 0xA8C);
    c->m4C->m0 = 1;
    c->m4C->m2 = 1;
    c->m4C->m4 = 1;
    c->m4C->m6 = 0;
    c->m4C->m8 = 1;
    c->m4C->mNames[0] = "ATDT";
    c->m4C->mNames[1] = "ATDP";
    c->m4C->mNames[2] = "ATA";
    c->m4C->mNames[3] = "OK";
    c->m4C->mNames[4] = "CONNECT";
    c->m4C->mNames[5] = "BUSY";
    c->m4C->mNames[6] = "ERROR";
    c->m4C->mNames[7] = "DELAYED";
    c->m4C->m2C = (u8 *)"NO CARRIER";
    c->m4C->m30 = (u8 *)"NO DIALTONE";
    c->m4C->m34 = "RING";
    c->m4C->m38 = 0xD;
    c->m4C->m3C = (u8 *)"send \"AT&FE0\\r\"\nwait \"OK\\r\\n\",3\nsend \"ATS0=1\\r\"\nwait \"OK\\r\\n\",3\nsend \"ATW2\\r\"\nwait \"OK\\r\\n\",3\nsend \"ATX3&C1&D2\\r\"\nwait \"OK\\r\\n\",3\n";
    c->m4C->m40 = (u8 *)"dial \"%t\"\n";
    c->m4C->m44 = 0;
}



void AT_PPP_DL_UnAssign(void) {
    AT_GC_PppCfgFlag = 0;
}



void AT_PPP_DL_Assign(LinkConfig* c) {
    c->mC = at_ppp_dl_use;
    c->m10 = at_ppp_dl_buffer;
    c->m16 = 4;
    c->m14 = 0x5DC;
    AT_GC_PppCfgFlag = 1;
}



void AT_PPP_TASK_UnAssign(void) {
}



void AT_PPP_TASK_Assign(LinkConfig* c) {
    *(u16*)((u8*)c + 8) = 0x28;
}



void AT_PPP_MBUF_UnAssign(void) {
}



void AT_PPP_MBUF_Assign(PoolConfig6* c) {
    c->m4 = at_ppp_auth_message + 0x4B7C;
    c->m8 = 2;
    c->mA = 0x226;
    c->mC = at_ppp_auth_message + 0x4A64;
    c->m10 = at_ppp_auth_message + 0x3A4C;
    c->m14 = at_ppp_auth_message + 0x31B4;
    c->m18 = at_ppp_auth_message + 0x291C;
    c->m1C = at_ppp_auth_message + 0x2804;
    c->m0 = 0x18;
    c->m20 = 0x46;
    c->m22 = 0x406;
    c->m24 = 0x226;
    c->m26 = 0x226;
    c->m28 = 0x46;
}



void AT_GC_SetPppCfgFlag(s16 v) {
    AT_GC_PppCfgFlag = v;
}



s16 AT_GC_CheckPppCfgFlag(void) {
    return AT_GC_PppCfgFlag;
}

