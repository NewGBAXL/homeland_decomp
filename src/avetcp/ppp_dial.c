/* AVE-TCP: PPPoE sessions (one, 0xE18 bytes). Finding a session by a
 * discovery tag or a session ID, the session header for outgoing PPP
 * frames (ethertype 0x8864), closing, and the module start/stop. */
#include "avetcp/avetcp.h"

#define PPPOE_MAX 1

extern PppoeSession lbl_804A82F0[]; /* the sessions */
extern u8 AT_PppDialParam[];

s32 AT_memcmp(const void* a, const void* b, u32 size); /* compares bytes */
s32 pppoendi_ethSend(void* frame, u16 len);                   /* sends a frame */
void pppoendi_dispEthernet(int a);
s16 createPacket(PppoeSession* s);
void AT_PPP_DIAL_UnAssign(void* task);
void AT_PPP_DIAL_Assign(void* task);

#define sSessions lbl_804A82F0

typedef struct AveTime {
    s32 mSec;
    s32 mSub;
} AveTime;
void AT_GetCurrentMiliSec(AveTime* now);                /* the current time */
void timeoutproc(PppoeSession* s);            /* a session timed out */
u16 pppoendi_getPacket(u8** frame, u16* len);        /* takes a received frame */
void pppoendi_relPacket(u8* frame);                  /* releases it */
s16 discoveryRecv(u8* frame, u16 len);          /* a discovery frame */

s16 pppoendi_initEthernet(u8* mac); /* the adapter's MAC */

void AT_PPP_DIAL_Term(void) {
    AT_PPP_DIAL_UnAssign(AT_PppDialParam);
}



s32 AT_PPP_DIAL_Init(void) {
    AT_PPP_DIAL_Assign(AT_PppDialParam);
    return 0;
}
