/*
 * The HVQM4 player's allocator hooks (start.rel): by default HVQM4Alloc and
 * HVQM4Free use OS heap 3. Names are those of the SDK library.
 */
#include <dolphin/os.h>

static void* _HVQM4Alloc(u32 size)
{
  return OSAllocFromHeap(3, size);
}

static void _HVQM4Free(void* p)
{
  OSFreeToHeap(3, p);
}

static void* (*hvqm4_alloc)(u32 size) = _HVQM4Alloc;
static void (*hvqm4_free)(void* p) = _HVQM4Free;

void* HVQM4Alloc(u32 size)
{
  return hvqm4_alloc(size);
}

void HVQM4Free(void* p)
{
  hvqm4_free(p);
}
