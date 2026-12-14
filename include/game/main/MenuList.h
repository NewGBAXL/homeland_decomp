#ifndef GAME_MAIN_MENULIST_H
#define GAME_MAIN_MENULIST_H

#include "types.h"

class Menu;

extern "C" {
void* memset(void* dst, int c, unsigned long n);
}

// The menus' pool list (MenuManager.cpp; MenuStack, unk_80015418, is one too,
// and unk_800321D4 inlines the same code for other values).
#define POOL_LIST MenuList
#define POOL_LIST_T Menu*
#define POOL_LIST_N 10
#include "game/main/PoolList.inc"

#endif
