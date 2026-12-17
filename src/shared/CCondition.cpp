// CCondition, the client's status conditions (client and alone): a
// creature's conditions, the text that floats up when one starts or ends,
// and the conditions' names. Placeholder names.
// NONMATCHING: Play only (91%). The original copies amount to r0 with a
// plain mr and sign-extends it at every use; ours extends once where n is
// set, which frees r0 and shifts the registers of the whole table setup.
// Writing (s8)n at the first compare and the first ItemFormat argument
// reaches 98.5% (only that mr/extsb left), but those casts do nothing on an
// s8, so they are not kept. An int copy with (s8) casts at each use, the
// casts on amount itself, char, and moving lowered first all score lower.
#include "types.h"
#ifdef MODULE_ALONE
#include "alone/CCondition.h"
#endif
#include "game/CCreature.h"
#include "game/StateCC.h"
#include "game/common.h"

extern "C" {
int ItemFormat(char* buf, int size, const char* fmt, ...);
void fn_3_203C0(CCreature* c, int id); // a condition started (CCreature.cpp)
void fn_3_203D8(CCreature* c, int id); // a condition ended (CCreature.cpp)
extern const u32 lbl_3_rodata_367C8; // green (unk_073700.cpp)
extern const u32 lbl_3_rodata_367CC; // magenta (unk_073700.cpp)

// The messages (unk_057F10.cpp).
extern const char* const lbl_3_rodata_26CCC;
extern const char* const lbl_3_rodata_26CD0;
extern const char* const lbl_3_rodata_26CD4;
extern const char* const lbl_3_rodata_26CD8;
extern const char* const lbl_3_rodata_26CDC;
extern const char* const lbl_3_rodata_26CE0;
extern const char* const lbl_3_rodata_26CE4;
extern const char* const lbl_3_rodata_26CE8;
extern const char* const lbl_3_rodata_26CEC;
extern const char* const lbl_3_rodata_26CF0;
extern const char* const lbl_3_rodata_26CF4;
extern const char* const lbl_3_rodata_26CF8;
extern const char* const lbl_3_rodata_26CFC;
extern const char* const lbl_3_rodata_26D00;
extern const char* const lbl_3_rodata_26D04;
extern const char* const lbl_3_rodata_26D08;
extern const char* const lbl_3_rodata_26D0C;
extern const char* const lbl_3_rodata_26D10;
extern const char* const lbl_3_rodata_26D14;
extern const char* const lbl_3_rodata_26D18;
extern const char* const lbl_3_rodata_26D1C;
extern const char* const lbl_3_rodata_26D20;
extern const char* const lbl_3_rodata_26D24;
extern const char* const lbl_3_rodata_26D28;
extern const char* const lbl_3_rodata_26D2C;
extern const char* const lbl_3_rodata_26D30;
extern const char* const lbl_3_rodata_26D34;
extern const char* const lbl_3_rodata_26D38;
extern const char* const lbl_3_rodata_26D3C;
extern const char* const lbl_3_rodata_26D40;
extern const char* const lbl_3_rodata_26D44;
extern const char* const lbl_3_rodata_26D48;
extern const char* const lbl_3_rodata_26D4C;
extern const char* const lbl_3_rodata_26D50;
extern const char* const lbl_3_rodata_26D54;
extern const char* const lbl_3_rodata_26D58;
extern const char* const lbl_3_rodata_26D5C;
extern const char* const lbl_3_rodata_26D60;
extern const char* const lbl_3_rodata_26D64;
extern const char* const lbl_3_rodata_26D68;
extern const char* const lbl_3_rodata_26D6C;
extern const char* const lbl_3_rodata_26D70;
extern const char* const lbl_3_rodata_26D74;
extern const char* const lbl_3_rodata_26D78;
extern const char* const lbl_3_rodata_26D7C;
extern const char* const lbl_3_rodata_26D80;
extern const char* const lbl_3_rodata_26D84;
extern const char* const lbl_3_rodata_26D88;
extern const char* const lbl_3_rodata_26D8C;
extern const char* const lbl_3_rodata_26D90;
extern const char* const lbl_3_rodata_26D94;
extern const char* const lbl_3_rodata_26D98;
extern const char* const lbl_3_rodata_26D9C;
extern const char* const lbl_3_rodata_26DA0;
extern const char* const lbl_3_rodata_26DA4;
extern const char* const lbl_3_rodata_26DA8;
extern const char* const lbl_3_rodata_26DAC;
extern const char* const lbl_3_rodata_26DB0;
extern const char* const lbl_3_rodata_26DB4;
extern const char* const lbl_3_rodata_26DB8;
extern const char* const lbl_3_rodata_26DBC;
extern const char* const lbl_3_rodata_26DC0;
extern const char* const lbl_3_rodata_26DC4;
extern const char* const lbl_3_rodata_26DC8;
extern const char* const lbl_3_rodata_26DCC;
extern const char* const lbl_3_rodata_26DD0;
extern const char* const lbl_3_rodata_26DD4;
}

CCondition::CCondition(CCreature* owner) {
    mOwner = owner;
}

void CCondition::Add(int id) {
    Set(Find(id), id);
}

void CCondition::Drop(int id) {
    Remove(Find(id));
}

void CCondition::DropAll() {
    for (int i = 0; i < 0x11; i++) {
        if (mSlots[i] != CONDITION_NONE) {
            Drop(mSlots[i]);
        }
    }
}

// A condition's text, with whether it's a bad one (shown magenta).
struct ConditionText {
    const char* mText;
    u8 mBad;
};

// The text when a condition starts (the STR/AGI/INT changes with their
// amount).
void CCondition::Play(int id, int amount) {
    s8 n = amount;
    ConditionText names[CONDITION_COUNT] = {
        {lbl_3_rodata_26CCC, 1}, {lbl_3_rodata_26CD0, 1}, {lbl_3_rodata_26CD4, 1}, {lbl_3_rodata_26CD8, 1},
        {lbl_3_rodata_26CDC, 1}, {"", 0},                 {lbl_3_rodata_26CE4, 1}, {lbl_3_rodata_26CE8, 1},
        {lbl_3_rodata_26CEC, 0}, {lbl_3_rodata_26CF4, 1}, {lbl_3_rodata_26CF0, 1}, {lbl_3_rodata_26CF8, 1},
        {lbl_3_rodata_26CFC, 1}, {lbl_3_rodata_26D0C, 0}, {lbl_3_rodata_26D10, 0}, {lbl_3_rodata_26D14, 0},
        {lbl_3_rodata_26D00, 1}, {lbl_3_rodata_26D04, 1}, {lbl_3_rodata_26D08, 1}, {"", 0},
        {"", 0},                 {"", 0},                 {"", 0},                 {lbl_3_rodata_26CE0, 0},
        {"", 0},                 {"", 0},                 {"", 0},
    };
    const char* lowered[3] = {lbl_3_rodata_26D18, lbl_3_rodata_26D1C, lbl_3_rodata_26D20};
    if (id >= 13 && id <= 15) {
        char text[0x100];
        if (n >= 0) {
            ItemFormat(text, 0xFF, names[id].mText, (int)n);
            mOwner->mFloatText.ShowDefault(text);
        } else {
            if (n == -0x80) {
                n = 0;
            }
            ItemFormat(text, 0xFF, lowered[id - 13], -n);
            mOwner->mFloatText.ShowColored(text, lbl_3_rodata_367CC);
        }
    } else if (names[id].mBad) {
        const char* text = names[id].mText;
        mOwner->mFloatText.ShowColored(text, lbl_3_rodata_367CC);
    } else {
        mOwner->mFloatText.ShowDefault(names[id].mText);
    }
}

// The text when a condition ends.
void CCondition::PlayEnd(int id) {
    static const char* sEnded[CONDITION_COUNT] = {
        lbl_3_rodata_26D24, lbl_3_rodata_26D28, lbl_3_rodata_26D2C, lbl_3_rodata_26D30, lbl_3_rodata_26D34,
        lbl_3_rodata_26D38, lbl_3_rodata_26D40, lbl_3_rodata_26D44, lbl_3_rodata_26D48, lbl_3_rodata_26D50,
        lbl_3_rodata_26D4C, lbl_3_rodata_26D54, lbl_3_rodata_26D58, lbl_3_rodata_26D68, lbl_3_rodata_26D6C,
        lbl_3_rodata_26D70, lbl_3_rodata_26D5C, lbl_3_rodata_26D60, lbl_3_rodata_26D64, "",
        "",                 "",                 "",                 lbl_3_rodata_26D3C, "",
        "",                 "",
    };
    const char* text = sEnded[id];
    mOwner->mFloatText.ShowColored(text, lbl_3_rodata_367C8);
}

// A condition's name (in the action list; a kind-4 action of kind 2 has
// its own).
extern "C" const char* fn_3_3A794(int id, const ActionParam* param) {
    const char* names[CONDITION_COUNT] = {
        lbl_3_rodata_26D74, lbl_3_rodata_26D78, lbl_3_rodata_26D7C, lbl_3_rodata_26D80, lbl_3_rodata_26D84,
        lbl_3_rodata_26D88, lbl_3_rodata_26D90, lbl_3_rodata_26D94, lbl_3_rodata_26D98, lbl_3_rodata_26DA0,
        lbl_3_rodata_26D9C, lbl_3_rodata_26DA4, lbl_3_rodata_26DA8, 0,                  0,
        0,                  0,                  0,                  0,                  0,
        0,                  0,                  0,                  lbl_3_rodata_26D8C, 0,
        0,                  0,
    };
    if (param->a == 4 && (u32)param->b == 2) {
        return lbl_3_rodata_26DAC;
    }
    return names[id];
}

// The name of the condition in a condition's slot (0: none).
const char* CCondition::SlotText(int id) {
    int now = mSlots[Find(id)];
    if (now == CONDITION_NONE) {
        return 0;
    }
    const char* names[CONDITION_COUNT] = {
        lbl_3_rodata_26DB0, lbl_3_rodata_26DB4, lbl_3_rodata_26DB8, lbl_3_rodata_26DBC, lbl_3_rodata_26DC0,
        0,                  lbl_3_rodata_26DC8, 0,                  0,                  0,
        lbl_3_rodata_26DCC, lbl_3_rodata_26DD0, lbl_3_rodata_26DD4, 0,                  0,
        0,                  0,                  0,                  0,                  0,
        0,                  0,                  0,                  lbl_3_rodata_26DC4, 0,
        0,                  0,
    };
    return names[now];
}

void CCondition::OnAdd(int id) {
    if (id < 0 || id >= CONDITION_COUNT) {
        while (true) {
        }
    }
    fn_3_203C0(mOwner, id);
}

void CCondition::OnRemove(int id) {
    if (id < 0 || id >= CONDITION_COUNT) {
        while (true) {
        }
    }
    fn_3_203D8(mOwner, id);
}
