// main.dol 0x80032A70-0x80032B5C: TFHBase::operator delete, a one-line
// wrapper around the game's heap free (fn_80018378). TFHBase's deleting
// destructor (in TFHFCurve.cpp) is its only caller. The unit sits right
// before TFHFCurve.cpp, so it is presumably TFHBase.cpp.
#include "game/main/TFHFCurve.h"

extern "C" void fn_80018378(void* p);

void TFHBase::operator delete(void* p) {
    fn_80018378(p);
}
