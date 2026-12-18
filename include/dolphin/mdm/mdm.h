/* Dolphin SDK MDM, the modem adapter driver (Aug 2004). No public header
 * (see src/dolphin/mdm/mdm.c). */
#ifndef _MDM_MDM_H_
#define _MDM_MDM_H_

#include <dolphin/types.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The connection's reported settings, copied out by MDMGetStatus. */
typedef struct MDMStatus {
    /* 0x00 */ s32 speed;  /* CONNECT <speed> */
    /* 0x04 */ s32 txRate; /* +MRR: <tx>,<rx> */
    /* 0x08 */ s32 rxRate;
    /* 0x0C */ char mcr[5]; /* +MCR: (modulation) */
    /* 0x11 */ char er[5];  /* +ER: (error control) */
    /* 0x16 */ char dr[6];  /* +DR: (compression) */
} MDMStatus;

s32 MDMInit(const char* country); /* init */
s32 MDMATCommand(char* command);       /* AT command, waits for the result */
void MDMHangUp(void);               /* hang up */
s32 MDMRecvSync(u8* buf);             /* receive */
s32 MDMSend(u8* buf, s32 len, void (*callback)(s32));
BOOL MDMSendBusy(void);               /* transmit FIFO has room */
s32 MDMDial(const char* number, s32 mode, void (*callback)(s32)); /* dial */
void MDMSetFWT(s32 volume);
s32 MDMConnectMode(s32 mode);            /* AT+MS= modulation */
s32 MDMErrorCorrectMode(s32 mode);            /* AT+ES= error control */
s32 MDMCompressMode(s32 mode);            /* AT%C compression */
s32 MDMGetStatus(MDMStatus* status);
s32 MDMWaitToneMode(s32 mode);            /* ATX */

#ifdef __cplusplus
}
#endif

#endif
