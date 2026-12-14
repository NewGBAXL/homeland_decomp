#ifndef AVETCP_PPP_TASK_H
#define AVETCP_PPP_TASK_H

#include "avetcp/avetcp.h"

typedef struct TimerTask {
    void* mLock;
    void* mThread;
    u8 unk8[8];
} TimerTask;

extern TimerTask AT_PppTaskParam;

#endif
