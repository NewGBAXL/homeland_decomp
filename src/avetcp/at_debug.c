/* AVE-TCP: at_debug (m2c draft; see docs/avetcp.md).
 * NONMATCHING: m2c draft. */
#include "avetcp/avetcp.h"

/* still largely m2c output: fields are reached by offset */
#define FIELD(expr, type_ptr, offset) (((type_ptr)(expr))[(offset) / sizeof(*(type_ptr)0)])
#define FIELD_B(expr, type_ptr, offset) (*(type_ptr)((s8*)(expr) + (offset)))

extern s16 PPP_CloseRequest;
extern s16 PPP_ConnectionStatus;
extern s32 pp_wait_time_start;
extern s32 pp_wait_time_count;
extern s32 PP_ConnectCarrier;
extern s32 PP_ConnectRate;
extern s32 AT_GC_DebugBufferCurrent;
extern s32 AT_GC_DebugBufferSize;
extern s32 pDebugBufferRead;
extern s32 pDebugBufferWrite;
extern s32 pDebugBufferStart;
extern s32 pDebugBufferEnd;
extern s32 DebugBufferFreeSize;
extern s32 DebugBufferSemaId;
extern s32 AT_GC_PdumpBufferSize;
extern s32 PdumpSnapLen;
extern s32 pPdumpBufferEnd;
extern s32 PdumpBufferFreeSize;
extern s32 PdumpCnt;
extern s32 PdumpOverrideFlag;
extern u32 AT_GC_PdumpBuffer;
extern u32 pPdumpBufferRead;
extern u32 pPdumpBufferWrite;
extern u32 pPdumpBufferStart;
extern u8 ArgTypeTbl[];
extern u8 scr_macro[];
extern void *AT_PppTaskParam[]; /* the PPP lock */
extern u8 AT_PppDialParam[];

s32 AT_GetCurrentMiliSec();
s32 AT_SignalSemaphore();
s32 AT_WaitSemaphore();
s32 AT_DeleteSemaphore();
s16 AT_CreateSemaphore();
s32 AT_WaitTaskWithMiliSec();
s32 AT_strcat();
s32 AT_strnicmp();
s32 AT_strncmp();
s32 AT_strcmp();
s32 AT_strcpy();
s32 AT_strlen();
s32 AT_memmove();
s32 AT_memset();
void * ppp_get_modem_property();
s16 PP_direct_pk_stat();
s16 PP_direct_pk_recv();
s16 PP_direct_pk_send();

s16 PP_GoScript(u8 *arg0, u8 *arg1);
s32 go_delay(u8 *arg0);
s16 go_wait(u8 *arg0);
s16 go_send(void);
s32 go_dial(u8 *arg0);
void get_arg(s16 cmd, s16 k, u8 *word, s16 *nstr, s16 *nnum);
s16 get_word(u8 *arg0, u8 *arg1, u8 **arg2);
s32 WaitStringConnect(s16 arg0);
s16 WaitNstrRecv();
void sp_skip(void);
s32 AT_GC_DebugInit(void);
void pdump_init(void);

/* Throws away whatever the modem has sent. */
static inline void ScriptDrain(void) {
    u16 n;
    s32 c;

    while (PP_direct_pk_stat(&n) == 0 && n != 0 && PP_direct_pk_recv(&c, 1) == 0) {
    }
}

/* The script command named word: its number, or -1. The names come in
 * pairs (two spellings each). */
static inline s16 ScriptFindCmd(u8 *tab, u8 *word) {
    s16 i;

    for (i = 0; ((u8 **)(tab + 0x7C))[i] != NULL; i++) {
        if (AT_strcmp(word, ((u8 **)(tab + 0x7C))[i]) == 0) {
            break;
        }
    }
    if (((u8 **)(tab + 0x7C))[i] == NULL) {
        return -1;
    }
    return i / 2;
}

struct DialState {
    u8 **mValues;
    u8 pad4[0xC];
    u8 **mCmd;
    u8 pad14[0x18];
    u8 *mDial;     /* the expanded dial command */
    u8 *mOut;
    u8 *mRx;
    u8 pad38[0xE];
    s16 mMax;
};
#define DIAL ((struct DialState *)AT_PppDialParam)
#define DIAL_MACROS ((u8 **)scr_macro)

/* The dial-string state (AT_PppDialParam): the values, the template, the output. */
typedef struct CfgState {
    char **mValues; /* 0x00: one per key in scr_macro */
    u8 pad4[0xC];
    char **mTmpl;   /* 0x10 */
    u8 pad14[0x14];
    char *mOut;     /* 0x28 */
} CfgState;
typedef struct CfgArg {
    s16 m0;
    s16 m2;
    s16 m4;
    u8 pad6[6];
    char *mC;
} CfgArg;
#define CFG (*(CfgState *)AT_PppDialParam)
#define CFG_KEYS ((char **)scr_macro)

static inline s16 CfgSkipSpaces(u8 *p) {
    s16 n = 0;
    while (*p++ == ' ') {
        n++;
    }
    return n;
}

s32 AT_GC_DebugInit(void) {
    pDebugBufferRead = AT_GC_DebugBufferCurrent;
    pDebugBufferWrite = AT_GC_DebugBufferCurrent;
    pDebugBufferStart = AT_GC_DebugBufferCurrent;
    pDebugBufferEnd = AT_GC_DebugBufferCurrent + AT_GC_DebugBufferSize;
    DebugBufferFreeSize = AT_GC_DebugBufferSize;
    if (AT_CreateSemaphore(&DebugBufferSemaId, AT_GC_DebugBufferCurrent, AT_GC_DebugBufferSize) < 0) {
        return -1;
    }
    pdump_init();
    return 0;
}



void pdump_init(void) {
    PdumpSnapLen = 0;
    PdumpCnt = 0;
    PdumpOverrideFlag = 0;
    if ((u32) AT_GC_PdumpBuffer != 0U) {
        pPdumpBufferRead = AT_GC_PdumpBuffer;
        pPdumpBufferWrite = AT_GC_PdumpBuffer;
        pPdumpBufferStart = AT_GC_PdumpBuffer;
        pPdumpBufferEnd = AT_GC_PdumpBuffer + AT_GC_PdumpBufferSize;
        PdumpBufferFreeSize = AT_GC_PdumpBufferSize;
        return;
    }
    pPdumpBufferRead = 0U;
    pPdumpBufferWrite = 0U;
    pPdumpBufferStart = 0U;
    pPdumpBufferEnd = 0;
    PdumpBufferFreeSize = 0;
}
