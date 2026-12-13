/* AVE-TCP: ppp_dial_2 (m2c draft; see docs/avetcp.md).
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
extern s32 pDebugBufferStart;
extern s32 DebugBufferSemaId;
extern s32 lbl_804D8D08;
extern s32 pDebugBufferRead;
extern s32 pDebugBufferWrite;
extern s32 pDebugBufferEnd;
extern s32 DebugBufferFreeSize;
extern s32 pPdumpBufferEnd;
extern s32 lbl_804D8D24;
extern s32 pPdumpBufferStart;
extern s32 PdumpBufferFreeSize;
extern s32 PdumpSnapLen;
extern s32 lbl_804D8D40;
extern u32 PdumpOverrideFlag;
extern u32 lbl_804D8D28;
extern u32 pPdumpBufferRead;
extern u32 pPdumpBufferWrite;
extern u8 ArgTypeTbl[];
extern u8 lbl_800F57D8[];
extern void *lbl_804A1FE8[]; /* the PPP lock */
extern u8 AT_PppDialParam[];
extern u8 lbl_804D9FA4[2]; /* "%" */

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

/* Runs a modem script, one command per line: a command word, then its
 * arguments. Returns 0 at the end of the script, else the failing code. */
s16 PP_GoScript(u8 *arg0, u8 *arg1) {
    s16 nstr;
    s16 nnum;
    u8 *p;
    s16 i;
    s16 ret;
    s16 cmd;
    s16 w;
    s16 more;
    u8 *line;
    u8 *src;
    u8 *dst;
    u8 c;
    u8 *tab = ArgTypeTbl;
    u8 *g = AT_PppDialParam;

    FIELD(FIELD(g, u8 **, 0), s32 *, 0) = FIELD(arg1, s32 *, 0x14);
    FIELD(FIELD(g, u8 **, 0), s32 *, 4) = FIELD(arg1, s32 *, 0xC);
    FIELD(FIELD(g, u8 **, 0), s32 *, 8) = FIELD(arg1, s32 *, 0x10);
    FIELD(FIELD(g, u8 **, 0), s32 **, 0x10) = (void *)lbl_804D9FA4;
    ScriptDrain();
    line = arg0;
    for (;;) {
        more = 0;
        src = line;
        FIELD(FIELD(g, u8 **, 0x10), s32 *, 0xC) = 0;
        FIELD(FIELD(g, u8 **, 0x10), s32 *, 8) = 0;
        FIELD(FIELD(g, u8 **, 0x10), s32 *, 4) = 0;
        FIELD(FIELD(g, u8 **, 0x10), s32 *, 0) = 0;
        dst = FIELD(g, u8 **, 0x20);
        if (*line != 0) {
            while ((c = *src++) != 0) {
                if (c == '\n') {
                    src++;
                    break;
                }
                *dst++ = c;
            }
            *dst = 0;
            line = src - 1;
            more = 1;
        }
        if (more == 0) {
            break;
        }
        p = FIELD(g, u8 **, 0x20);
        if (get_word(p, FIELD(g, u8 **, 0x24), &p) == 0) {
            continue;
        }
        cmd = ScriptFindCmd(tab, FIELD(g, u8 **, 0x24));
        if (cmd == -1) {
            ScriptDrain();
            return 4;
        }
        nstr = 0;
        i = 0;
        nnum = 0;
        for (; i < *(s32 *)(tab + cmd * 0x14); i++) {
            if (get_word(p, FIELD(g, u8 **, 0x24), &p) == 0) {
                break;
            }
            get_arg(cmd, i, FIELD(g, u8 **, 0x24), &nstr, &nnum);
        }
        switch (cmd) {
        case 0:
            ret = go_dial(arg1 + 0x88);
            break;
        case 1:
            ret = go_send();
            break;
        case 2:
            ret = go_wait(arg1 + 0x88);
            break;
        case 3:
            ret = go_delay(arg1 + 0x88);
            break;
        case 4:
            PPP_ConnectionStatus = 9;
            w = 0;
            for (;;) {
                if ((s16)PPP_ConnectionStatus == 2) {
                    break;
                }
                if ((s16)PPP_CloseRequest != 0 || (s16)PPP_ConnectionStatus != 9) {
                    w = 4;
                    break;
                }
                AT_SignalSemaphore(lbl_804A1FE8[0]);
                AT_WaitTaskWithMiliSec(0x64);
                AT_WaitSemaphore(lbl_804A1FE8[0]);
            }
            ret = w;
            break;
        default:
            ret = 4;
            break;
        }
        if (ret != 0) {
            ScriptDrain();
            return ret;
        }
    }
    ScriptDrain();
    return 0;
}



s32 go_delay(u8 *arg0) {
    s32 sp10;
    s32 spC;
    s16 *temp_r3;
    u32 var_r30;
    s32 var_r29;

    var_r29 = 0;
    AT_GetCurrentMiliSec(&sp10);
    temp_r3 = *FIELD(AT_PppDialParam, s16 ***, 0x10);
    if (temp_r3 == NULL) {
        var_r30 = FIELD(arg0, s16 *, 4) * 0x3E8;
    } else {
        var_r30 = *temp_r3 * 0x3E8;
    }
loop_4:
    if ((s16) PPP_CloseRequest != 0) {
        var_r29 = 4;
    } else {
        AT_GetCurrentMiliSec(&spC);
        if ((u32) (spC - sp10) <= var_r30) {
            AT_SignalSemaphore(lbl_804A1FE8[0]);
            AT_WaitTaskWithMiliSec(0x64);
            AT_WaitSemaphore(lbl_804A1FE8[0]);
            goto loop_4;
        }
    }
    return var_r29;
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
#define DIAL_MACROS ((u8 **)lbl_800F57D8)


s16 go_wait(u8 *arg0) {
    s16 len;
    s32 o;
    s32 n;
    s32 i;
    s16 tmo;
    struct DialState *st;
    s16 r;
    u8 **rx;
    u8 c;

    st = DIAL;
    o = 0;
    n = 0;
    *DIAL->mOut = 0;
    while ((*DIAL->mCmd)[n] != 0) {
        i = 0;
        for (; DIAL_MACROS[i] != NULL; i++) {
            if (AT_strncmp(DIAL_MACROS[i], *DIAL->mCmd + n, AT_strlen(DIAL_MACROS[i])) == 0) {
                break;
            }
        }
        if (DIAL_MACROS[i] == NULL) {
            c = (*DIAL->mCmd)[n];
            n++;
            DIAL->mOut[o] = c;
            o++;
        } else {
            AT_strcat(DIAL->mOut + o, DIAL->mValues[i]);
            o += AT_strlen(DIAL->mValues[i]);
            n += AT_strlen(DIAL_MACROS[i]);
        }
    }
    DIAL->mOut[o] = 0;
    if (DIAL->mCmd[1] == NULL) {
        tmo = *(s16 *)(arg0 + 4);
    } else {
        tmo = *(s16 *)DIAL->mCmd[1];
    }
    len = AT_strlen(DIAL->mOut);
    arg0 = DIAL->mOut;
    AT_GetCurrentMiliSec(&pp_wait_time_start);
    pp_wait_time_count = tmo * 1000;
    if (len > st->mMax) {
        len = st->mMax;
    }
    rx = &st->mRx;
    if (WaitNstrRecv((s32)*rx, len) != 0) {
        r = -1;
    } else {
        while (AT_strnicmp(*rx, arg0, len) != 0) {
            AT_memmove(*rx, *rx + 1, len - 1);
            if (WaitNstrRecv((s32)(*rx + (len - 1)), 1) != 0) {
                r = -1;
                goto done;
            }
        }
        r = 0;
    }
done:
    if (r != 0) {
        return 4;
    }
    return 0;
}



/* Send the dial command with its macros expanded, after draining
   whatever the modem still has to say. */
s16 go_send(void) {
    s32 drop;
    u16 n;
    s32 o;
    s32 m;
    s32 i;
    u8 c;

    o = 0;
    m = 0;
    *DIAL->mDial = 0;
    while ((*DIAL->mCmd)[m] != 0) {
        i = 0;
        for (; DIAL_MACROS[i] != NULL; i++) {
            if (AT_strncmp(DIAL_MACROS[i], *DIAL->mCmd + m, AT_strlen(DIAL_MACROS[i])) == 0) {
                break;
            }
        }
        if (DIAL_MACROS[i] == NULL) {
            c = (*DIAL->mCmd)[m];
            m++;
            DIAL->mDial[o] = c;
            o++;
        } else {
            AT_strcat(DIAL->mDial + o, DIAL->mValues[i]);
            o += AT_strlen(DIAL->mValues[i]);
            m += AT_strlen(DIAL_MACROS[i]);
        }
    }
    DIAL->mDial[o] = 0;
    while (PP_direct_pk_stat(&n) == 0 && n != 0 && PP_direct_pk_recv(&drop, 1) == 0) {
    }
    if (PP_direct_pk_send(DIAL->mDial, (u16)AT_strlen(DIAL->mDial)) != 0) {
        return 4;
    }
    return 0;
}


/* The dial-string state (AT_PppDialParam): the values, the template, the output. */
typedef struct CfgState {
    char **mValues; /* 0x00: one per key in lbl_800F57D8 */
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
#define CFG_KEYS ((char **)lbl_800F57D8)


s32 go_dial(u8 *arg0) {
    u16 spC;
    s32 sp10;
    CfgArg *a;
    CfgState *g;
    u8 *ent;
    s32 k;
    char **key;
    s32 pos;
    s32 len;
    u8 c;

    a = (CfgArg *)arg0;
    g = (CfgState *)AT_PppDialParam;
    ent = ppp_get_modem_property(arg0);
    if (ent == NULL) {
        return -3;
    }
    *g->mOut = 0;
    if (a->m0 == 0) {
        if (*(char **)(ent + 0xC) != NULL) {
            AT_strcpy(g->mOut, *(char **)(ent + 0xC));
        }
    } else if (*(char **)(ent + 0x10) != NULL) {
        AT_strcpy(g->mOut, *(char **)(ent + 0x10));
    }
    if (a->m2 != 0) {
        AT_strcat(g->mOut, a->mC);
    }
    len = AT_strlen(g->mOut);
    pos = 0;
    while ((*CFG.mTmpl)[pos] != 0) {
        k = 0;
        key = &CFG_KEYS[k];
        while (*key != NULL) {
            if (AT_strncmp(*key, *CFG.mTmpl + pos, AT_strlen(*key)) == 0) {
                break;
            }
            key++;
            k++;
        }
        key = &CFG_KEYS[k];
        if (*key == NULL) {
            g->mOut[len] = (*CFG.mTmpl)[pos++];
            len++;
        } else {
            AT_strcat(g->mOut + len, g->mValues[k]);
            len += AT_strlen(g->mValues[k]);
            pos += AT_strlen(*key);
        }
    }
    if (len > 0) {
        c = ent[0x38];
        if (c != (u8)g->mOut[len - 1]) {
            g->mOut[len++] = c;
        }
    }
    g->mOut[len] = 0;
    while (PP_direct_pk_stat(&spC) == 0 && spC != 0) {
        if (PP_direct_pk_recv(&sp10, 1) != 0) {
            break;
        }
    }
    if (PP_direct_pk_send(g->mOut, (u16)AT_strlen(g->mOut)) != 0) {
        return 4;
    }
    return WaitStringConnect(a->m4);
}



/* Stores a script command's argument k: a string (kind 0) into the next
 * string slot, a decimal number (kind 1) into the next number slot; the
 * argument list points at it. */
void get_arg(s16 cmd, s16 k, u8 *word, s16 *nstr, s16 *nnum) {
    s32 *kind = (s32 *)(ArgTypeTbl + cmd * 0x14) + k;
    u8 *g = AT_PppDialParam;
    s16 n;
    u8 *dst;
    s16 i;
    s16 v;

    if (kind[1] == 0) {
        n = *nstr;
        dst = FIELD(g, u8 **, 8) + n * FIELD(g, s16 *, 0xE);
        AT_strcpy(dst, word);
        FIELD(g, u8 ***, 0x10)[k] = dst;
        *nstr = n + 1;
    }
    if (kind[1] == 1) {
        n = *nnum;
        v = 0;
        for (i = 0; word[i] != 0; i++) {
            v = word[i] + v * 10 - '0';
        }
        FIELD(g, s16 **, 0x18)[n] = v;
        FIELD(g, s16 ***, 0x10)[k] = &FIELD(g, s16 **, 0x18)[n];
        *nnum = n + 1;
    }
}


static inline s16 CfgSkipSpaces(u8 *p) {
    s16 n = 0;
    while (*p++ == ' ') {
        n++;
    }
    return n;
}


s16 get_word(u8 *arg0, u8 *arg1, u8 **arg2) {
    u8 c;
    s32 esc;
    s32 hex;
    s32 v;

    arg0 += CfgSkipSpaces(arg0);
    c = *arg0;
    if (c == 0) {
        return 0;
    }
    if (c == '"') {
        esc = 0;
        hex = 0;
        v = 0;
        arg0++;
        while ((c = *arg0++) != 0 && c != '\n') {
            if (hex != 0) {
                if (c >= '0' && c <= '9') {
                    v = c + (v << 4) - 0x30;
                    if (--hex == 0) {
                        *arg1++ = c;
                    }
                } else if (c >= 'a' && c <= 'f') {
                    v = c + (v << 4) - 0x26;
                    if (--hex == 0) {
                        *arg1++ = c;
                    }
                } else {
                    hex = 0;
                }
            } else if (esc != 0) {
                if (c == 'r') {
                    *arg1++ = '\r';
                } else if (c == 'n') {
                    *arg1++ = '\n';
                } else if (c == '\\') {
                    *arg1++ = '\\';
                } else if (c == '"') {
                    *arg1++ = '"';
                } else if (c == 'x') {
                    hex = 2;
                    v = 0;
                }
                esc = 0;
            } else if (c == '\\') {
                esc = 1;
            } else if (c == '"') {
                arg0++;
                break;
            } else {
                *arg1++ = c;
            }
        }
    } else {
        while ((c = *arg0++) != 0 && c != '\n') {
            if (c == ' ' || c == ',' || c == '"') {
                break;
            }
            *arg1++ = c;
        }
    }
    *arg1 = 0;
    arg0--;
    arg0 += CfgSkipSpaces(arg0);
    if (*arg0 == ',') {
        arg0++;
    }
    *arg2 = arg0;
    return 1;
}



s32 WaitStringConnect(s16 arg0) {
    s16 var_r4;
    s32 temp_r3_2;
    s32 temp_r3_3;
    s32 temp_r3_4;
    s32 temp_r3_5;
    s32 temp_r3_6;
    s32 temp_r3_7;
    s32 var_r28;
    u8 *var_r3;
    u8 *var_r4_2;
    u8 temp_r0;
    u8 temp_r3_8;
    u8 *temp_r3;

    temp_r3 = ppp_get_modem_property();
    if (temp_r3 == NULL) {
        return 1;
    }
    AT_GetCurrentMiliSec(&pp_wait_time_start);
    if (arg0 == 0x7FFF) {
        pp_wait_time_count = -1;
    } else {
        pp_wait_time_count = arg0 * 0x3E8;
    }
    AT_memset(FIELD(AT_PppDialParam, u8 **, 0x38), 0, FIELD(AT_PppDialParam, s16 *, 0x48));
loop_6:
    AT_memmove(FIELD(AT_PppDialParam, u8 **, 0x38), FIELD(AT_PppDialParam, u8 **, 0x38) + 1, FIELD(AT_PppDialParam, s16 *, 0x48) - 1);
    if (WaitNstrRecv((s32)(&FIELD(&FIELD(AT_PppDialParam, u8 **, 0x38)[FIELD(AT_PppDialParam, s16 *, 0x48)], u8 *, -1)), (s16)(1)) != 0) {
        return 4;
    }
    temp_r3_2 = AT_strlen(FIELD(temp_r3, s32 *, 0x1C));
    if (AT_strnicmp(&FIELD(AT_PppDialParam, u8 **, 0x38)[FIELD(AT_PppDialParam, s16 *, 0x48)] - temp_r3_2, FIELD(temp_r3, s32 *, 0x1C), temp_r3_2) != 0) {
        temp_r3_3 = AT_strlen(FIELD(temp_r3, s32 *, 0x20));
        if (AT_strnicmp(&FIELD(AT_PppDialParam, u8 **, 0x38)[FIELD(AT_PppDialParam, s16 *, 0x48)] - temp_r3_3, FIELD(temp_r3, s32 *, 0x20), temp_r3_3) == 0) {
            return 2;
        }
        temp_r3_4 = AT_strlen(FIELD(temp_r3, s32 *, 0x24));
        if (AT_strnicmp(&FIELD(AT_PppDialParam, u8 **, 0x38)[FIELD(AT_PppDialParam, s16 *, 0x48)] - temp_r3_4, FIELD(temp_r3, s32 *, 0x24), temp_r3_4) == 0) {
            return 2;
        }
        temp_r3_5 = AT_strlen(FIELD(temp_r3, s32 *, 0x28));
        if (AT_strnicmp(&FIELD(AT_PppDialParam, u8 **, 0x38)[FIELD(AT_PppDialParam, s16 *, 0x48)] - temp_r3_5, FIELD(temp_r3, s32 *, 0x28), temp_r3_5) == 0) {
            return 2;
        }
        temp_r3_6 = AT_strlen(FIELD(temp_r3, s32 *, 0x2C));
        if (AT_strnicmp(&FIELD(AT_PppDialParam, u8 **, 0x38)[FIELD(AT_PppDialParam, s16 *, 0x48)] - temp_r3_6, FIELD(temp_r3, s32 *, 0x2C), temp_r3_6) == 0) {
            return 3;
        }
        temp_r3_7 = AT_strlen(FIELD(temp_r3, s32 *, 0x30));
        if (AT_strnicmp(&FIELD(AT_PppDialParam, u8 **, 0x38)[FIELD(AT_PppDialParam, s16 *, 0x48)] - temp_r3_7, FIELD(temp_r3, s32 *, 0x30), temp_r3_7) == 0) {
            return 3;
        }
        goto loop_6;
    }
    if ((s16) FIELD(temp_r3, s16 *, 8) != 0) {
        PP_ConnectRate = 0;
        var_r28 = 0;
loop_25:
        if (var_r28 >= (s32) (FIELD(AT_PppDialParam, s16 *, 0x48) - 1)) {
            goto block_26;
        }
        if (WaitNstrRecv((s32)(&FIELD(AT_PppDialParam, u8 **, 0x38)[var_r28]), (s16)(1)) != 0) {
            return 4;
        }
        if ((u8) FIELD(temp_r3, u8 *, 0x38) != (u8) FIELD(AT_PppDialParam, u8 **, 0x38)[var_r28]) {
            var_r28 += 1;
            goto loop_25;
        }
block_26:
        var_r4 = 0;
        FIELD(AT_PppDialParam, u8 **, 0x38)[var_r28] = 0;
        var_r3 = FIELD(AT_PppDialParam, u8 **, 0x38);
loop_28:
        temp_r0 = *var_r3;
        var_r3 += 1;
        if (temp_r0 == 0x20) {
            var_r4 += 1;
            goto loop_28;
        }
        var_r4_2 = &FIELD(AT_PppDialParam, u8 **, 0x38)[var_r4];
loop_30:
        temp_r3_8 = *var_r4_2;
        var_r4_2 += 1;
        if (((s32) temp_r3_8 >= 0x30) && ((s32) temp_r3_8 <= 0x39)) {
            PP_ConnectRate = (temp_r3_8 + (PP_ConnectRate * 0xA)) - 0x30;
            goto loop_30;
        }
        goto block_33;
    }
block_33:
    PP_ConnectCarrier = PP_ConnectRate;
    return 0;
}



s16 WaitNstrRecv(arg0, arg1)
s32 arg0;
s16 arg1;
{
    u16 sp18;
    s32 sp14;
    s16 var_r29;
    s32 var_r28;
    u16 var_r30;

    var_r29 = arg1;
    var_r28 = arg0;
loop_13:
    if (var_r29 <= 0) {
        return 0;
    }
    PP_direct_pk_stat(&sp18);
    var_r30 = sp18;
    if (var_r30 != 0) {
        if (var_r29 < (s32) var_r30) {
            var_r30 = (u16) var_r29;
        }
        if (PP_direct_pk_recv(var_r28, var_r30) == 0) {
            var_r28 += var_r30;
            var_r29 -= var_r30;
            goto loop_13;
        }
        goto block_6;
    }
block_6:
    AT_GetCurrentMiliSec(&sp14);
    if (((s16) PPP_CloseRequest != 0) || ((u32) pp_wait_time_count == 0U)) {
        pp_wait_time_count = 0U;
        return -1;
    }
    if (((u32) (pp_wait_time_count) != 0xFFFFFFFF) && ((u32) (sp14 - pp_wait_time_start) > (u32) pp_wait_time_count)) {
        pp_wait_time_count = 0U;
        return -1;
    }
    AT_SignalSemaphore(lbl_804A1FE8[0]);
    AT_WaitTaskWithMiliSec(0x64);
    AT_WaitSemaphore(lbl_804A1FE8[0]);
    goto loop_13;
}



void sp_skip(void) {
    AT_DeleteSemaphore(DebugBufferFreeSize);
}
