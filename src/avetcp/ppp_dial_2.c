/* AVE-TCP: ppp_dial_2 (m2c draft; see docs/avetcp.md).
 * NONMATCHING: m2c draft. */
#include "avetcp/avetcp.h"
#include "at_debug.h"
#include "ppp_api.h"
#include "ppp_dial.h"
#include "ppp_task.h"

/* still largely m2c output: fields are reached by offset */
#define FIELD(expr, type_ptr, offset) (((type_ptr)(expr))[(offset) / sizeof(*(type_ptr)0)])
#define FIELD_B(expr, type_ptr, offset) (*(type_ptr)((s8*)(expr) + (offset)))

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
s16 PP_direct_pk_recv(void *buf, u16 len); /* ppp_pkd.c: (u8 *, u16) */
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
    u8 *tab = (u8 *)ArgTypeTbl;
    u8 *g = AT_PppDialParam;

    FIELD(FIELD(g, u8 **, 0), s32 *, 0) = FIELD(arg1, s32 *, 0x14);
    FIELD(FIELD(g, u8 **, 0), s32 *, 4) = FIELD(arg1, s32 *, 0xC);
    FIELD(FIELD(g, u8 **, 0), s32 *, 8) = FIELD(arg1, s32 *, 0x10);
    FIELD(FIELD(g, u8 **, 0), s32 **, 0x10) = (void *)"%";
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
                AT_SignalSemaphore(AT_PppTaskParam.mLock);
                AT_WaitTaskWithMiliSec(0x64);
                AT_WaitSemaphore(AT_PppTaskParam.mLock);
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
            AT_SignalSemaphore(AT_PppTaskParam.mLock);
            AT_WaitTaskWithMiliSec(0x64);
            AT_WaitSemaphore(AT_PppTaskParam.mLock);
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
    u8 *mResp;     /* 0x38: the modem's last bytes, newest at the end */
    u8 pad3C[0xA];
    s16 mMax;
    s16 mRespSize; /* 0x48 */
};
#define DIAL ((struct DialState *)AT_PppDialParam)
#define DIAL_MACROS ((u8 **)scr_macro)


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


/* The dial-string state (AT_PppDialParam), read by offset: the values (one
 * per key in scr_macro), the template, the output buffer. go_dial reads these
 * as subscripts on the cast pointer, which lets MWCC keep each field's address
 * in a register as the original does (g->member access does not). */
#define CFG_VALUES(g) FIELD(g, char ***, 0x00)
#define CFG_TMPL(g) FIELD(g, char ***, 0x10)
#define CFG_OUT(g) FIELD(g, char **, 0x28)
typedef struct CfgArg {
    s16 m0;
    s16 m2;
    s16 m4;
    u8 pad6[6];
    char *mC;
} CfgArg;
#define CFG_KEYS ((char **)scr_macro)


/* Builds the dial command (the modem's prefix, the caller's number, then the
 * template with each scr_macro key replaced by its value), sends it and waits
 * for CONNECT.
 * NONMATCHING (97%): the key search computes &keys[k] from k = 0 without
 * folding it in the original; registers differ from there. */
s32 go_dial(u8 *arg0) {
    CfgArg *a;
    u8 *g;
    u8 *ent;
    s32 k;
    char **key;
    s32 pos;
    s32 len;
    u8 c;

    a = (CfgArg *)arg0;
    g = AT_PppDialParam;
    ent = ppp_get_modem_property(arg0);
    if (ent == NULL) {
        return -3;
    }
    *CFG_OUT(g) = 0;
    if (a->m0 == 0) {
        if (*(char **)(ent + 0xC) != NULL) {
            AT_strcpy(CFG_OUT(g), *(char **)(ent + 0xC));
        }
    } else if (*(char **)(ent + 0x10) != NULL) {
        AT_strcpy(CFG_OUT(g), *(char **)(ent + 0x10));
    }
    if (a->m2 != 0) {
        AT_strcat(CFG_OUT(g), a->mC);
    }
    len = AT_strlen(CFG_OUT(g));
    pos = 0;
    while ((*CFG_TMPL(g))[pos] != 0) {
        k = 0;
        key = CFG_KEYS;
        key += k;
        while (*key != NULL) {
            if (AT_strncmp(*key, *CFG_TMPL(g) + pos, AT_strlen(*key)) == 0) {
                break;
            }
            key++;
            k++;
        }
        key = &CFG_KEYS[k];
        if (*key == NULL) {
            CFG_OUT(g)[len] = (*CFG_TMPL(g))[pos];
            pos++;
            len++;
        } else {
            AT_strcat(CFG_OUT(g) + len, CFG_VALUES(g)[k]);
            len += AT_strlen(CFG_VALUES(g)[k]);
            pos += AT_strlen(*key);
        }
    }
    if (len > 0) {
        c = ent[0x38];
        if (c != (u8)CFG_OUT(g)[len - 1]) {
            CFG_OUT(g)[len++] = c;
        }
    }
    CFG_OUT(g)[len] = 0;
    ScriptDrain();
    if (PP_direct_pk_send(CFG_OUT(g), (u16)AT_strlen(CFG_OUT(g))) != 0) {
        return 4;
    }
    return WaitStringConnect(a->m4);
}



/* Stores a script command's argument k: a string (kind 0) into the next
 * string slot, a decimal number (kind 1) into the next number slot; the
 * argument list points at it. */
void get_arg(s16 cmd, s16 k, u8 *word, s16 *nstr, s16 *nnum) {
    s32 *kind = (s32 *)((u8 *)ArgTypeTbl + cmd * 0x14) + k;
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
        for (i = 0, v = 0; word[i] != 0; i++) {
            v *= 10;
            v += word[i] - '0';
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



/* The modem's settings (0x60 bytes, pppcb + 0x1C): whether it reports the
 * connect rate, the dial strings and the replies it gives. */
typedef struct ModemProp {
    u8 pad0[8];
    s16 mReportRate;  /* 0x08: read the rate after CONNECT */
    u8 padA[0x12];
    u8 *mConnect;     /* 0x1C */
    u8 *mFail[3];     /* 0x20: answers that mean failure (2) */
    u8 *mBusy[2];     /* 0x2C: answers that mean busy (3) */
    u8 pad34[4];
    u8 mRateEnd;      /* 0x38: the byte after the rate */
} ModemProp;

/* 0 if the receive buffer ends with s (ignoring case). */
#define RESP_ENDS_WITH(s)                                                    \
    (n = AT_strlen(s), AT_strnicmp(&DIAL->mResp[DIAL->mRespSize] - n, (s), n))

/* Waits up to tmo seconds (0x7FFF: for ever) for the modem's answer to a
 * dial: 0 on CONNECT (reading the rate after it when asked), 2 on a
 * failure reply, 3 when busy, 4 on a timeout, 1 without settings.
 * NONMATCHING (95%): register choice; the original also forms
 * mResp + (mRespSize - 1) with the subtraction first. */
s32 WaitStringConnect(s16 tmo) {
    ModemProp *m;
    u8 *p;
    s32 n;
    s32 i;
    s16 k;
    s32 c;

    m = ppp_get_modem_property();
    if (m == NULL) {
        return 1;
    }
    AT_GetCurrentMiliSec(&pp_wait_time_start);
    if (tmo == 0x7FFF) {
        pp_wait_time_count = -1;
    } else {
        pp_wait_time_count = tmo * 1000;
    }
    AT_memset(DIAL->mResp, 0, DIAL->mRespSize);
    for (;;) {
        AT_memmove(DIAL->mResp, DIAL->mResp + 1, DIAL->mRespSize - 1);
        if (WaitNstrRecv((s32)(DIAL->mResp + (DIAL->mRespSize - 1)), 1) != 0) {
            return 4;
        }
        if (RESP_ENDS_WITH(m->mConnect) == 0) {
            break;
        }
        if (RESP_ENDS_WITH(m->mFail[0]) == 0) {
            return 2;
        }
        if (RESP_ENDS_WITH(m->mFail[1]) == 0) {
            return 2;
        }
        if (RESP_ENDS_WITH(m->mFail[2]) == 0) {
            return 2;
        }
        if (RESP_ENDS_WITH(m->mBusy[0]) == 0) {
            return 3;
        }
        if (RESP_ENDS_WITH(m->mBusy[1]) == 0) {
            return 3;
        }
    }
    if (m->mReportRate != 0) {
        PP_ConnectRate = 0;
        for (i = 0; i < DIAL->mRespSize - 1; i++) {
            if (WaitNstrRecv((s32)&DIAL->mResp[i], 1) != 0) {
                return 4;
            }
            if (m->mRateEnd == DIAL->mResp[i]) {
                break;
            }
        }
        DIAL->mResp[i] = 0;
        k = 0;
        for (p = DIAL->mResp; *p++ == ' ';) {
            k++;
        }
        p = &DIAL->mResp[k];
        for (;;) {
            c = *p++;
            if (c < '0' || c > '9') {
                break;
            }
            PP_ConnectRate = c + PP_ConnectRate * 10 - '0';
        }
    }
    PP_ConnectCarrier = PP_ConnectRate;
    return 0;
}



/* Reads len bytes from the modem into buf (K&R: callers pass the buffer as
 * an int), polling every 100 ms with the PPP task lock released. -1 if PPP is
 * closing or the wait set by the caller runs out.
 * NONMATCHING (99%): the original tests n != 0 unsigned (cmplwi) though n
 * is compared signed with left; testing avail, or n as u32, is worse. */
s16 WaitNstrRecv(buf, len)
s32 buf;
s16 len;
{
    u16 avail;
    s32 now;
    s32 unused0; /* sizes the original frame */
    s32 n;
    s32 left;
    u8 *p;

    left = len;
    p = (u8 *)buf;
    while (left > 0) {
        PP_direct_pk_stat(&avail);
        n = avail;
        if (n != 0) {
            if (left < n) {
                n = left;
            }
            if (PP_direct_pk_recv(p, n) == 0) {
                p += n;
                left -= n;
                continue;
            }
        }
        AT_GetCurrentMiliSec(&now);
        if ((s16)PPP_CloseRequest != 0 || (u32)pp_wait_time_count == 0) {
            pp_wait_time_count = 0;
            return -1;
        }
        if ((u32)pp_wait_time_count != 0xFFFFFFFF && (u32)(now - pp_wait_time_start) > (u32)pp_wait_time_count) {
            pp_wait_time_count = 0;
            return -1;
        }
        AT_SignalSemaphore(AT_PppTaskParam.mLock);
        AT_WaitTaskWithMiliSec(0x64);
        AT_WaitSemaphore(AT_PppTaskParam.mLock);
    }
    return 0;
}



void sp_skip(void) {
    AT_DeleteSemaphore(DebugBufferSemaId);
}
