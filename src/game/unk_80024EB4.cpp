// main.dol 0x80024EB4: only the per-TU header statics remain (any code was
// dead-stripped at link), so the unit is just its __sinit. The
// TCellArray<AMemManager::AMemCell> destructor before it (0x80024E70) is a
// template instance emitted at the end of AMemManager.cpp, after that TU's
// __sinit, which registers it for AMemManager's global cell array.
