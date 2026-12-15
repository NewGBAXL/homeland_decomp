// CCreature::V5C/V60's flag tests (Creature_2.cpp in alone, CAbio_3.cpp in
// the client). Both functions are built at optimization level 0: every
// inline result keeps its own register and each && converts to bool.
static inline bool HpIsZero(const Creature* c) {
    return c->mHp <= 0; // zero or below
}
static inline u8 Flag22(const Creature* c, u8 mask) {
    u8 on;
    if (c->mFlags22 & mask) {
        on = 1;
    } else {
        on = 0;
    }
    return on;
}
static inline u8 Flag21(const Creature* c, u8 mask) {
    u8 on;
    if (c->mFlags21 & mask) {
        on = 1;
    } else {
        on = 0;
    }
    return on;
}
static inline bool NotFlag22(const Creature* c, u8 mask) {
    return !Flag22(c, mask);
}
static inline bool NotFlag21(const Creature* c, u8 mask) {
    return !Flag21(c, mask);
}

// Shown and free: not held in place, hidden or vanishing.
#define CREATURE_V5C_BODY return NotFlag22(this, 4) && NotFlag21(this, 0x20) && NotFlag21(this, 0x40);
// Can be targeted: present, alive (or a corpse that can be, or bound), and free.
#define CREATURE_V60_BODY                                                                                 \
    return !(s8)m4B && ((!HpIsZero(this) || Flag22(this, 2)) || (V74() || V78())) && NotFlag22(this, 4) && \
           NotFlag21(this, 0x20) && NotFlag21(this, 0x40);
