#ifndef GAME_MAIN_MENULIST_H
#define GAME_MAIN_MENULIST_H

#include "types.h"

class Menu;

extern "C" {
void* memset(void* dst, int c, unsigned long n);
}

// The menus' pool list (MenuManager.cpp; MenuStack, menu_stack.cpp, is one too,
// and model_group.cpp inlines the same code for other values).
#define POOL_LIST MenuList
#define POOL_LIST_T Menu*
#define POOL_LIST_N 10
#include "game/main/PoolList.inc"

#endif
