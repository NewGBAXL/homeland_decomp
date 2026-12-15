// main.dol 0x800056A0-0x80005794: the program entry. Sets up the heap
// (heaps.cpp) and the system (system_init.cpp), initializes the game
// (mode_loop.cpp) and runs frames until the frame function returns false.

extern "C" {
void fn_80017E58(void);
int fn_8001AD78(void);
void fn_80005794(void);
bool fn_8000598C(void);
}

extern "C" void main(void) {
    fn_80017E58();
    fn_8001AD78();
    fn_80005794();
    while (fn_8000598C()) {}
    while (true) {}
}
