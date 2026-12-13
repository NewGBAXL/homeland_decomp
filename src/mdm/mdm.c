/* Dolphin SDK MDM, the modem adapter driver ("<< Dolphin SDK - MDM release
 * build: Aug  2 2004 09:58:27 (0x2301) >>"). No public source: written from
 * the asm. The modem sits on EXI channel 0, device 2. Its registers are read
 * with a 16-bit command (reg << 8) and written with (0x4000 | reg << 8); the
 * receive FIFO is read with 0x28000000 | (n << 8), the transmit FIFO written
 * with 0x68000000 (data) or 0x63000000 (AT commands), and responses come
 * through 0x23000000. Function names are placeholders: AVE-TCP calls them by
 * address (src/avetcp/unk_80072404.c).
 * NONMATCHING: 7 functions; 5 differ only in stack slots or frame size
 * (fn_800A5994, fn_800A5B4C, fn_800A6920, fn_800A7260, fn_800A79CC).
 * Batch 59: with this compiler an unused but assigned local (ReadReg/
 * WriteReg's `ret`) still takes a stack slot; dropping WriteReg's `ret`
 * fixes fn_800A5B4C's frame (0x38 -> 0x30) but breaks fn_800A7260's, so the
 * original probably used different helpers per function. All 24 orders/forms
 * of ReadReg's and WriteReg's locals: the current one scores best overall.
 * fn_800A5994: moving cmd's declaration doesn't move its slot. */
#include <string.h>

#include <dolphin/exi.h>
#include <dolphin/os.h>
#include <mdm/mdm.h>

#include "types.h"

int atoi(const char* s);
int sscanf(const char* s, const char* format, ...);

const char* __MDMVersion = "<< Dolphin SDK - MDM\trelease build: Aug  2 2004 09:58:27 (0x2301) >>";

static BOOL fn_800A82E4(BOOL final);

static OSResetFunctionInfo ResetFunctionInfo = { fn_800A82E4, 127 };

/* The modem's settings (sbss) */
typedef struct MDMRegs {
    /* 0x0 */ u16 fifoLevel; /* receive threshold */
    /* 0x2 */ u16 sendLevel;
    /* 0x4 */ u8 imr;        /* interrupt mask, register 0x01 */
    /* 0x5 */ u8 volume;     /* register 0x13 */
} MDMRegs;

typedef struct MDMLine {
    /* 0x00 */ void (*callback)(s32 result);
    /* 0x04 */ BOOL pending;
    /* 0x08 */ s32 result;
    /* 0x0C */ s32 count;
    /* 0x10 */ s32 len;
    /* 0x14 */ u8 buf[0x80];
} MDMLine;

typedef struct MDMSend {
    /* 0x00 */ BOOL busy;
    /* 0x04 */ u8* ptr;
    /* 0x08 */ s32 remain;
    /* 0x0C */ s32 total;
    /* 0x10 */ u8* head;
    /* 0x14 */ s32 headLen;
    /* 0x18 */ u8* dma;
    /* 0x1C */ s32 dmaLen;
    /* 0x20 */ u8* tail;
    /* 0x24 */ s32 tailLen;
    /* 0x28 */ void (*callback)(s32 len);
} MDMSend;

typedef struct MDMRecv {
    /* 0x00 */ u8* buf;
    /* 0x04 */ u8* head;
    /* 0x08 */ u8* dma;
    /* 0x0C */ u8* tail;
    /* 0x10 */ BOOL last;
    /* 0x14 */ BOOL active;
    /* 0x18 */ s32 received;
    /* 0x1C */ s32 len;
    /* 0x20 */ s32 headLen;
    /* 0x24 */ s32 dmaLen;
    /* 0x28 */ s32 tailLen;
    /* 0x2C */ s32 avail;
    /* 0x30 */ s32 size;
    /* 0x34 */ BOOL first;
    /* 0x38 */ BOOL ready;
    /* 0x3C */ void (*callback)(s32 len);
} MDMRecv;

static MDMStatus Status;
static MDMLine Line;
static MDMSend Send;
static MDMRecv Recv;

static MDMRegs Regs;
static s32 State;
static BOOL InCallback;
static BOOL PulseFix;
static OSThreadQueue ThreadQueue;

static void fn_800A5B4C(s32 chan, OSContext* context);
static void fn_800A5D0C(s32 chan, OSContext* context);
static void fn_800A6300(void);
static void fn_800A78A0(void);
static void fn_800A79CC(s32 chan, OSContext* context);

static inline u8 ReadReg(u8 reg) {
    BOOL ret;
    u16 cmd;
    u8 val;

    cmd = reg << 8;
    ret = EXISelect(0, 2, 4);
    EXIImm(0, &cmd, sizeof(cmd), EXI_WRITE, NULL);
    EXISync(0);
    EXIImm(0, &val, sizeof(val), EXI_READ, NULL);
    EXISync(0);
    EXIDeselect(0);
    return val;
}

static inline void WriteReg(u8 reg, u8 val) {
    BOOL ret;
    u16 cmd;

    cmd = 0x4000 | (reg << 8);
    ret = EXISelect(0, 2, 4);
    EXIImm(0, &cmd, sizeof(cmd), EXI_WRITE, NULL);
    EXISync(0);
    EXIImm(0, &val, sizeof(val), EXI_WRITE, NULL);
    EXISync(0);
    EXIDeselect(0);
}

static inline s32 Min4(s32 x) {
    return x < 4 ? x : 4;
}

static void fn_800A5970(s32 chan, OSContext* context) {
    OSWakeupThread(&ThreadQueue);
}

/* Waits for the EXI lock; fn_800A5970 wakes the thread when it is free. */
static inline void WaitLock(void) {
    BOOL enabled;

    enabled = OSDisableInterrupts();
    while (TRUE) {
        if (EXILock(0, 2, fn_800A5970) == TRUE) {
            OSRestoreInterrupts(enabled);
            return;
        }
        OSSleepThread(&ThreadQueue);
        OSRestoreInterrupts(enabled);
    }
}

/* Starts reading len bytes from the receive FIFO into Recv.buf. */
static void fn_800A5994(s32 len) {
    s32 n;
    u32 start;
    u32 end;
    s32 i;
    u32 cmd;

    Recv.len = len;
    Recv.tail = NULL;
    Recv.dma = NULL;
    Recv.head = NULL;
    Recv.tailLen = 0;
    Recv.dmaLen = 0;
    Recv.headLen = 0;
    start = OSRoundUp32B(Recv.buf);
    end = OSRoundDown32B(Recv.buf + Recv.len);
    if (start >= end) {
        Recv.head = Recv.buf;
        Recv.headLen = Recv.len;
    } else {
        if ((u32)Recv.buf != start) {
            Recv.head = Recv.buf;
            Recv.headLen = start - (u32)Recv.buf;
        }
        Recv.dma = (u8*)start;
        Recv.dmaLen = end - start;
        if (end < (u32)(Recv.buf + Recv.len)) {
            Recv.tail = (u8*)end;
            Recv.tailLen = (u32)(Recv.buf + Recv.len) - end;
        }
    }
    cmd = 0x28000000 | ((u16)Recv.len << 8);
    EXISelect(0, 2, 4);
    EXIImm(0, &cmd, sizeof(cmd), EXI_WRITE, NULL);
    EXISync(0);
    i = 0;
    while (Recv.headLen > 0) {
        n = Min4(Recv.headLen);
        EXIImm(0, Recv.head + i, n, EXI_READ, NULL);
        EXISync(0);
        i += 4;
        Recv.headLen -= 4;
    }
    if (Recv.dmaLen > 0) {
        EXIDma(0, Recv.dma, Recv.dmaLen, EXI_READ, fn_800A5B4C);
        return;
    }
    fn_800A5B4C(0, NULL);
}

static void fn_800A5B4C(s32 chan, OSContext* context) {
    s32 i;
    s32 n;
    void (*callback)(s32);

    i = 0;
    while (Recv.tailLen > 0) {
        n = Min4(Recv.tailLen);
        EXIImm(0, Recv.tail + i, n, EXI_READ, NULL);
        EXISync(0);
        i += 4;
        Recv.tailLen -= 4;
    }
    if (Recv.dmaLen > 0) {
        DCInvalidateRange(Recv.dma, Recv.dmaLen);
        Recv.dmaLen = 0;
    }
    Recv.received += Recv.len;
    Recv.buf += Recv.len;
    EXIDeselect(0);
    WriteReg(0x01, Regs.imr);
    EXIUnlock(0);
    if (Recv.size - Recv.received < Regs.fifoLevel || Recv.last == TRUE) {
        Recv.last = FALSE;
        Recv.active = FALSE;
        if (Recv.callback) {
            callback = Recv.callback;
            Recv.callback = NULL;
            InCallback = TRUE;
            callback(Recv.received);
            InCallback = FALSE;
        }
        Recv.received = 0;
    }
}

/* The modem's EXI interrupt. */
static void fn_800A5D0C(s32 chan, OSContext* context) {
    u8 isr;
    u32 cmd;
    s32 n;
    s32 left;

    if (EXILock(0, 2, fn_800A5D0C)) {
        isr = ReadReg(0x02) & Regs.imr;
        if (isr == 0) {
            EXIUnlock(0);
            return;
        }
        WriteReg(0x01, 0);
        switch (__cntlzw(isr)) {
        case 27:
            fn_800A78A0();
            return;
        case 26:
            if (Recv.first == FALSE) {
                Recv.ready = TRUE;
                Regs.imr &= ~0x20;
                WriteReg(0x01, Regs.imr);
                EXIUnlock(0);
                return;
            }
            if (Recv.active) {
                fn_800A5994(Regs.fifoLevel);
                return;
            }
            Regs.imr &= ~0x20;
            WriteReg(0x01, Regs.imr);
            EXIUnlock(0);
            return;
        case 25:
            Recv.avail = ReadReg(0x0B) << 8;
            Recv.avail += ReadReg(0x0C);
            if (Recv.avail == 0 || Recv.active == FALSE) {
                WriteReg(0x01, Regs.imr);
                EXIUnlock(0);
                return;
            }
            left = Recv.size - Recv.received;
            if (left < Recv.avail) {
                Recv.avail = left;
            }
            Recv.last = TRUE;
            fn_800A5994(Recv.avail);
            return;
        case 30:
            Line.count = ReadReg(0x05);
            cmd = 0x23000000 | ((u8)Line.count << 8);
            EXISelect(0, 2, 4);
            EXIImm(0, &cmd, sizeof(cmd), EXI_WRITE, NULL);
            EXISync(0);
            while (Line.count > 0) {
                n = Min4(Line.count);
                EXIImm(0, Line.buf + Line.len, n, EXI_READ, NULL);
                EXISync(0);
                Line.count -= n;
                Line.len += n;
            }
            EXIDeselect(0);
            fn_800A6300();
            WriteReg(0x01, Regs.imr);
            EXIUnlock(0);
            if (Line.pending == TRUE && Line.callback) {
                Line.pending = FALSE;
                InCallback = TRUE;
                Line.callback(Line.result);
                InCallback = FALSE;
            }
            break;
        }
    }
}

static inline void Notify(s32 result) {
    if (Line.callback) {
        Line.pending = TRUE;
        Line.result = result;
    }
}

/* Parses the result lines in Line.buf. */
static void fn_800A6300(void) {
    u8* buf;
    u8* q;
    u8* p;
    u8* end;
    s32 n;

    p = Line.buf;
    buf = Line.buf;
    end = Line.buf + Line.len;
    while (*p == '\r' || *p == '\n') {
        p++;
    }
    for (q = buf; q < end; q++) {
        if (*q == '\r' && p < q) {
            n = q - p;
            if (n == 2 && memcmp(p, "OK", 2) == 0) {
            } else if (n > 7 && memcmp(p, "CONNECT", 7) == 0) {
                State = 3;
                Notify(3);
                Status.speed = atoi((char*)p + 8);
            } else if (n >= 9 && memcmp(p, "+MCR: ", 6) == 0) {
                memcpy(Status.mcr, p + 6, n - 6);
                Status.mcr[n - 6] = 0;
            } else if (n >= 8 && memcmp(p, "+DR: ", 5) == 0) {
                memcpy(Status.dr, p + 5, n - 5);
                Status.dr[n - 5] = 0;
            } else if (n >= 8 && memcmp(p, "+ER: ", 5) == 0) {
                memcpy(Status.er, p + 5, n - 5);
                Status.er[n - 5] = 0;
            } else if (n > 5 && memcmp(p, "+MRR: ", 5) == 0) {
                sscanf((char*)p + 5, "%d,%d", &Status.txRate, &Status.rxRate);
            } else if (n == 4 && memcmp(p, "ATE0", 4) == 0) {
            } else if (n == 5 && memcmp(p, "ERROR", 5) == 0) {
            } else if (n == 10 && memcmp(p, "NO CARRIER", 10) == 0) {
                State = 1;
                Notify(1);
            } else if (n == 11 && memcmp(p, "NO DIALTONE", 11) == 0) {
                State = 1;
                Notify(0);
            } else if (n == 4 && memcmp(p, "BUSY", 4) == 0) {
                State = 1;
                Notify(2);
            } else if (n == 4 && memcmp(p, "RING", 4) == 0) {
                Notify(4);
            } else if (n == 9 && memcmp(p, "NO ANSWER", 9) == 0) {
                State = 1;
                Notify(5);
            } else if (n >= 7 && memcmp(p, "DELAYED", 7) == 0) {
                State = 1;
                Notify(6);
            } else if (n == 11 && memcmp(p, "BLACKLISTED", 11) == 0) {
                State = 1;
                Notify(7);
            }
            p = q;
            while (*p == '\r' || *p == '\n') {
                p++;
            }
            if (p >= end) {
                p = NULL;
            }
        }
    }
    if (p != NULL && end > p) {
        if (p != buf) {
            Line.len = end - p;
            memmove(buf, p, Line.len);
        }
    } else {
        Line.len = 0;
    }
}

/* Reads the response to a command until OK (1) or ERROR (-6). */
static inline u8 ReadResponse(void) {
    u32 cmd;
    u8 c;

    cmd = 0x23000100;
    EXISelect(0, 2, 4);
    EXIImm(0, &cmd, sizeof(cmd), EXI_WRITE, NULL);
    EXISync(0);
    EXIImm(0, &c, sizeof(c), EXI_READ, NULL);
    EXISync(0);
    EXIDeselect(0);
    return c;
}

static s32 fn_800A678C(void) {
    u8 c;
    u8 count;
    s32 i;
    BOOL o;
    s32 err;
    const char* error;

    o = FALSE;
    err = 0;
    error = "ERROR";
    while (TRUE) {
        count = ReadReg(0x05);
        if (count == 0) {
            OSYieldThread();
            continue;
        }
        for (i = 0; i < count; i++) {
            c = ReadResponse();
            Line.buf[Line.len++] = c;
            if (c == error[err]) {
                err++;
                if (err == 5) {
                    return -6;
                }
            } else {
                err = 0;
            }
            if (c == 'O') {
                o = TRUE;
            } else if (o == TRUE && c == 'K') {
                return 1;
            } else {
                o = FALSE;
            }
        }
    }
}

static void fn_800A7124(const char* s);

static inline u32 GetID(void) {
    u32 id;
    u16 cmd;
    BOOL ret;

    ret = EXISelect(0, 2, 0);
    cmd = 0;
    EXIImm(0, &cmd, sizeof(cmd), EXI_WRITE, NULL);
    EXISync(0);
    EXIImm(0, &id, sizeof(id), EXI_READ, NULL);
    EXISync(0);
    EXIDeselect(0);
    return id;
}

static inline void Reset(void) {
    u16 cmd;
    BOOL ret;

    cmd = 0x8000;
    ret = EXISelect(0, 2, 4);
    EXIImm(0, &cmd, sizeof(cmd), EXI_WRITE, NULL);
    EXISync(0);
    EXIDeselect(0);
}

s32 fn_800A6920(const char* country) {
    static BOOL initialized;
    static BOOL first = TRUE;
    s32 result;
    char buf[0x80];

    if (strcmp(country, "00") == 0 || strcmp(country, "B5") == 0) {
        PulseFix = TRUE;
    }
    if (initialized == FALSE) {
        OSRegisterVersion(__MDMVersion);
        OSRegisterResetFunction(&ResetFunctionInfo);
        initialized = TRUE;
    }
    WaitLock();
    State = 0;
    Regs.fifoLevel = 0x1E0;
    Regs.sendLevel = 0x21;
    Regs.imr = 0x62;
    Regs.volume = 5;
    memset(&Status, 0, sizeof(Status));
    memset(&Recv, 0, sizeof(Recv));
    memset(&Send, 0, sizeof(Send));
    OSInitThreadQueue(&ThreadQueue);
    InCallback = FALSE;
    Recv.last = FALSE;
    Line.pending = FALSE;
    Line.len = 0;
    State = 1;
    Recv.active = FALSE;
    Recv.ready = FALSE;
    Send.busy = FALSE;
    Recv.size = 0;
    Recv.first = TRUE;
    if (GetID() != 0x02020000) {
        EXIUnlock(0);
        return -1;
    }
    if (first) {
        Reset();
        first = FALSE;
    }
    WriteReg(0x13, Regs.volume);
    WriteReg(0x06, 0x32);
    WriteReg(0x07, 0x40);
    WriteReg(0x10, Regs.fifoLevel >> 8);
    WriteReg(0x11, Regs.fifoLevel);
    WriteReg(0x0E, Regs.sendLevel >> 8);
    WriteReg(0x0F, Regs.sendLevel);
    strcpy(buf, "AT+GCI=");
    strcat(buf, country);
    strcat(buf, "\r");
    fn_800A7124(buf);
    result = fn_800A678C();
    fn_800A7124("ATZ\r");
    result = fn_800A678C();
    fn_800A7124("ATE0\r");
    result = fn_800A678C();
    fn_800A7124("ATW1\\V0\r");
    result = fn_800A678C();
    fn_800A7124("ATS95=44\r");
    result = fn_800A678C();
    WriteReg(0x01, Regs.imr);
    EXISetExiCallback(2, fn_800A5D0C);
    EXIUnlock(0);
    return 1;
}

/* Sends an AT command and waits for its result; refuses the commands that
 * would change the driver's settings. */
s32 fn_800A6F1C(char* command) {
    static char* Reserved[] = {
        "Z", "+V", "+G", "&F", "&Y", "&W", "&Z", "E", "Q", "V", "W",
        "L", "M", "&V", "\\V", "*B", "*D", "+MS?", "#UD", "S24", "S95", "!",
    };
    u32 len;
    u32 i;
    s32 result;
    char c;

    len = strlen(command);
    if (len <= 1 || command[len - 1] != '\r') {
        return -8;
    }
    for (i = 0; i < len; i++) {
        c = command[i];
        if (c >= 'a' && c <= 'z') {
            c -= 0x20;
        }
        command[i] = c;
    }
    if (memcmp(command, "AT", 2) != 0) {
        return -8;
    }
    for (i = 0; i < 22; i++) {
        if (memcmp(command + 2, Reserved[i], strlen(Reserved[i])) == 0) {
            return -8;
        }
    }
    WaitLock();
    fn_800A7124(command);
    result = fn_800A678C();
    EXIUnlock(0);
    return result;
}

/* Hangs up. */
void fn_800A7084(void) {

    memset(&Status, 0, sizeof(Status));
    State = 1;
    WaitLock();
    fn_800A7124("ATH0\r");
    EXIUnlock(0);
}

/* Writes a command string to the modem. */
static void fn_800A7124(const char* s) {
    s32 len;
    u32 cmd;
    s32 n;

    len = strlen(s);
    while (ReadReg(0x04) > 0x40 - len) {
    }
    cmd = 0x63000000 | ((u16)len << 8);
    EXISelect(0, 2, 4);
    EXIImm(0, &cmd, sizeof(cmd), EXI_WRITE, NULL);
    EXISync(0);
    while (len > 0) {
        n = len > 4 ? 4 : len;
        EXIImm(0, (void*)s, n, EXI_WRITE, NULL);
        EXISync(0);
        len -= 4;
        s += 4;
    }
    EXIDeselect(0);
}

/* Reads what the modem has received into buf; returns the length. */
s32 fn_800A7260(u8* buf) {
    u32 cmd;
    u32 start;
    u32 end;
    u8* head;
    u8* dma;
    u8* tail;
    s32 headLen;
    s32 dmaLen;
    s32 tailLen;
    s32 len;
    s32 n;

    if (Recv.active) {
        return -5;
    }
    if (Recv.first == FALSE) {
        if (Recv.ready == FALSE) {
            return 0;
        }
        WaitLock();
    } else {
        Recv.first = FALSE;
        Recv.ready = FALSE;
        WaitLock();
        Regs.imr |= 0x20;
        WriteReg(0x01, Regs.imr);
        WriteReg(0x13, 0);
        WriteReg(0x10, 0);
        WriteReg(0x11, 1);
    }
    Recv.ready = FALSE;
    len = ReadReg(0x0B) << 8;
    len += ReadReg(0x0C);
    if (len == 0) {
        EXIUnlock(0);
        return 0;
    }
    cmd = 0x28000000 | ((u16)len << 8);
    EXISelect(0, 2, 4);
    EXIImm(0, &cmd, sizeof(cmd), EXI_WRITE, NULL);
    EXISync(0);
    start = OSRoundUp32B(buf);
    end = OSRoundDown32B(buf + len);
    tail = NULL;
    dma = NULL;
    head = NULL;
    tailLen = 0;
    dmaLen = 0;
    headLen = 0;
    if (start >= end) {
        head = buf;
        headLen = len;
    } else {
        if ((u32)buf != start) {
            head = buf;
            headLen = start - (u32)buf;
        }
        dma = (u8*)start;
        dmaLen = end - start;
        if (end < (u32)(buf + len)) {
            tail = (u8*)end;
            tailLen = (u32)(buf + len) - end;
        }
    }
    while (headLen > 0) {
        n = headLen > 4 ? 4 : headLen;
        EXIImm(0, head, n, EXI_READ, NULL);
        EXISync(0);
        headLen -= 4;
        head += 4;
    }
    if (dmaLen > 0) {
        EXIDma(0, dma, dmaLen, EXI_READ, NULL);
        EXISync(0);
    }
    while (tailLen > 0) {
        EXIImm(0, tail, tailLen > 4 ? 4 : tailLen, EXI_READ, NULL);
        EXISync(0);
        tailLen -= 4;
        tail += 4;
    }
    if (dmaLen > 0) {
        DCInvalidateRange(dma, dmaLen);
    }
    EXIDeselect(0);
    Regs.imr |= 0x20;
    WriteReg(0x01, Regs.imr);
    EXIUnlock(0);
    return len;
}

static void fn_800A7864(s32 chan, OSContext* context);

/* Sends len bytes; callback(len) when done. */
s32 fn_800A77F0(u8* buf, s32 len, void (*callback)(s32)) {
    if (Send.busy) {
        return -4;
    }
    if (State != 3) {
        return -7;
    }
    Send.busy = TRUE;
    Send.ptr = buf;
    Send.total = len;
    Send.remain = len;
    Send.callback = callback;
    fn_800A7864(0, NULL);
    return 1;
}

static void fn_800A7864(s32 chan, OSContext* context) {
    if (EXILock(0, 2, fn_800A7864)) {
        fn_800A78A0();
    }
}

static void fn_800A78A0(void) {
    s32 len;
    s32 room;
    u8* p;
    u32 last;
    u32 start;
    u32 end;
    u32 cmd;

    room = 0x201 - Regs.sendLevel;
    p = Send.ptr;
    len = Send.remain;
    if (len >= room) {
        len = room;
    }
    last = (u32)(p + len);
    Send.remain -= len;
    start = OSRoundUp32B(p);
    end = OSRoundDown32B(last);
    Send.tail = NULL;
    Send.head = NULL;
    Send.dma = NULL;
    Send.tailLen = 0;
    Send.dmaLen = 0;
    Send.headLen = 0;
    if (start >= end) {
        Send.head = p;
        Send.headLen = len;
    } else {
        if ((u32)p != start) {
            Send.head = p;
            Send.headLen = start - (u32)p;
        }
        Send.dma = (u8*)start;
        Send.dmaLen = end - start;
        DCStoreRange(Send.dma, Send.dmaLen);
        if (end < last) {
            Send.tail = (u8*)end;
            Send.tailLen = last - end;
        }
    }
    EXISelect(0, 2, 4);
    cmd = 0x68000000 | ((u16)len << 8);
    EXIImm(0, &cmd, sizeof(cmd), EXI_WRITE, fn_800A79CC);
}

static void fn_800A79CC(s32 chan, OSContext* context) {
    s32 i;
    s32 n;
    void (*callback)(s32);

    i = 0;
    while (Send.headLen > 0) {
        n = Min4(Send.headLen);
        EXIImm(0, Send.head + i, n, EXI_WRITE, NULL);
        EXISync(0);
        i += 4;
        Send.headLen -= 4;
    }
    if (Send.dmaLen > 0) {
        EXIDma(0, Send.dma, Send.dmaLen, EXI_WRITE, fn_800A79CC);
        Send.dmaLen = 0;
        return;
    }
    i = 0;
    while (Send.tailLen > 0) {
        n = Min4(Send.tailLen);
        EXIImm(0, Send.tail + i, n, EXI_WRITE, NULL);
        EXISync(0);
        i += 4;
        Send.tailLen -= 4;
    }
    EXIDeselect(0);
    if (Send.remain > 0) {
        Send.ptr += 0x201 - Regs.sendLevel;
        Regs.imr |= 0x10;
    } else {
        Send.busy = FALSE;
        Send.ptr = NULL;
        Regs.imr &= ~0x10;
    }
    WriteReg(0x01, Regs.imr);
    EXIUnlock(0);
    if (Send.remain == 0 && Send.callback) {
        callback = Send.callback;
        Send.callback = NULL;
        InCallback = TRUE;
        callback(Send.total);
        InCallback = FALSE;
    }
}

/* TRUE if the transmit FIFO has room. */
BOOL fn_800A7C04(void) {
    u16 n;

    if (Send.busy == TRUE) {
        return TRUE;
    }
    if (InCallback == FALSE) {
        WaitLock();
    }
    n = ReadReg(0x09) << 8;
    n += ReadReg(0x0A);
    if (InCallback == FALSE) {
        EXIUnlock(0);
    }
    if (n < Regs.sendLevel) {
        return FALSE;
    }
    return TRUE;
}

/* Dials number: mode 1 tone, 2 and 3 pulse. */
s32 fn_800A7DA0(const char* number, s32 mode, void (*callback)(s32)) {
    char buf[0x40];
    s32 result;

    memset(&Status, 0, sizeof(Status));
    if (mode <= 0 || mode > 3) {
        return -2;
    }
    if (State == 3) {
        return -3;
    }
    Line.callback = callback;
    switch (mode) {
    case 1:
        strcpy(buf, "ATDT");
        break;
    case 2:
        if (PulseFix) {
            result = fn_800A6F1C("AT&P0\r");
        }
        strcpy(buf, "ATDP");
        break;
    case 3:
        if (PulseFix) {
            result = fn_800A6F1C("AT&P2\r");
        }
        strcpy(buf, "ATDP");
        break;
    }
    strcat(buf, number);
    strcat(buf, "\r");
    State = 2;
    WaitLock();
    fn_800A7124(buf);
    EXIUnlock(0);
    return 1;
}

/* Sets the speaker volume (register 0x13). */
void fn_800A7F20(s32 volume) {

    Regs.volume = volume;
    WaitLock();
    WriteReg(0x13, Regs.volume);
    EXIUnlock(0);
}

s32 fn_800A8014(s32 mode) {
    char buf[0x80];
    s32 result;
    char* tbl[6] = { "", "V90", "V34", "V32B", "V22B", "" };

    if (mode <= 0 || mode >= 5) {
        return -2;
    }
    strcpy(buf, "AT+MS=");
    strcat(buf, tbl[mode]);
    strcat(buf, "\r");
    result = fn_800A6F1C(buf);
    return 1;
}

s32 fn_800A80C0(s32 mode) {
    char buf[0x80];
    s32 result;
    char* tbl[4] = { "", "3", "4", "0" };

    if (mode <= 0 || mode > 3) {
        return -2;
    }
    strcpy(buf, "AT+ES=");
    strcat(buf, tbl[mode]);
    strcat(buf, "\r");
    result = fn_800A6F1C(buf);
    return 1;
}

s32 fn_800A815C(s32 mode) {
    char buf[0x80];
    s32 result;
    char* tbl[5] = { "", "2", "1", "0", "3" };

    if (mode <= 0 || mode > 4) {
        return -2;
    }
    strcpy(buf, "AT%C");
    strcat(buf, tbl[mode]);
    strcat(buf, "\r");
    result = fn_800A6F1C(buf);
    return 1;
}

s32 fn_800A8200(MDMStatus* status) {
    if (status) {
        *status = Status;
    }
    return State;
}

s32 fn_800A8250(s32 mode) {
    char buf[0x80];
    char* tbl[3] = { "", "3", "4" };
    s32 result;

    if (mode <= 0 || mode > 2) {
        return -2;
    }
    strcpy(buf, "ATX");
    strcat(buf, tbl[mode]);
    strcat(buf, "\r");
    result = fn_800A6F1C(buf);
    return 1;
}

static BOOL fn_800A82E4(BOOL final) {
    if (final == FALSE) {
        if (State == 3) {
            State = 1;
            if (EXILock(0, 2, NULL) == FALSE) {
                return TRUE;
            }
            fn_800A7124("ATH0\r");
            EXIUnlock(0);
        }
        EXISetExiCallback(2, NULL);
        State = 0;
    }
    return TRUE;
}
