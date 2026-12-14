#ifndef AVETCP_PPP_API_H
#define AVETCP_PPP_API_H

#include "avetcp/avetcp.h"

extern u8 pppcb[];
extern u8 PP_ppp_str[];
extern s16 PPP_pppoeFlag;
extern s16 PPP_iptype;
extern s16 PPP_ComUsing;
extern s16 PPP_AuthErr;
extern s16 PPP_LastError;
extern s16 PPP_Executing;
extern s16 PPP_CloseRequest;
extern s16 PPP_OpenRequest;
extern s16 PPP_ConnectionStatus;
extern s32 (*PPPConnectNotifyCall)(s32, s32);
extern s32 ppp_open_mode;
extern s32 ppp_interval_time;

#endif
