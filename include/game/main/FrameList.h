#ifndef GAME_MAIN_FRAMELIST_H
#define GAME_MAIN_FRAMELIST_H

#include "types.h"

class Frame;

extern "C" {
void* memset(void* dst, int c, unsigned long n);
}

// The live frames (FrameManager.cpp): the message window and the notice first,
// then the others in creation order.
#define POOL_LIST FrameList
#define POOL_LIST_T Frame*
#define POOL_LIST_N 15
#include "game/main/PoolList.inc"

#endif
