// The worlds (client): 49 groups of worlds, by name; a world's group,
// a group's first world and size, and "group:world". World 5000 is
// "any". Placeholder names.
#ifdef MODULE_SERVER
#include "server/unk_084644.h"
#endif
#ifdef MODULE_ALONE
#include "alone/unk_084644.h"
#endif
#include "types.h"
#include "game/common.h"

extern "C" {
char* strcpy(char* dst, const char* src);
char* strcat(char* dst, const char* src);
}

struct WorldGroup {
    const char* mName;
    int mCount;
};
extern "C" {
extern const WorldGroup lbl_3_rodata_4A368[0x31]; // the groups
extern const char* const lbl_3_rodata_47570[0xB7E]; // the worlds' names
extern const char lbl_3_rodata_3C800[];          // "" (any)
}
// The "any" world's name (Shift-JIS); the tables are a data-only unit
// (<module>/<unit>_worlds.cpp).
extern "C" const char lbl_3_rodata_3C800[12] = "\x82\xBA\x82\xF1\x82\xB1\x82\xAD";

#if !defined(MODULE_SERVER) && !defined(MODULE_ALONE)
static char sSeparator[8] = ":";
#endif
static char sFullName[0x54];

extern "C" s16 fn_3_84644(int group) {
    s16 g = group;
    if (g == 5000) {
        return 5000;
    }
    u32 count = g;
    if (count >= 0x31) {
        while (true) {
        }
    }
    s16 first = 0;
    for (u32 i = 0; i < count; i++) {
        first += lbl_3_rodata_4A368[i].mCount;
    }
    return first;
}

extern "C" int fn_3_8469C(int group) {
    s16 g = group;
    if (g == 5000) {
        return 1;
    }
    if ((u32)g >= 0x31) {
        while (true) {
        }
    }
    return lbl_3_rodata_4A368[g].mCount;
}

#ifndef MODULE_ALONE // (not in alone's copy)
extern "C" int fn_3_846D4(int world) {
    s16 w = world;
    if (w != 5000) {
        if ((u32)w >= 0xB7E) {
            while (true) {
            }
        }
        s16 end = 0;
        for (int i = 0; (u32)(s16)i < 0x31; i++) {
            end += lbl_3_rodata_4A368[(s16)i].mCount;
            if (w < end) {
                return i;
            }
        }
        while (true) {
        }
    }
    return 5000;
}
#endif

extern "C" const char* fn_3_8473C(int world) {
    s16 w = world;
    if (w == 5000) {
        return lbl_3_rodata_3C800;
    }
    if ((u32)w >= 0xB7E) {
        while (true) {
        }
    }
    return lbl_3_rodata_47570[w];
}

extern "C" const char* fn_3_84774(int group) {
    s16 g = group;
    if (g == 5000) {
        return lbl_3_rodata_3C800;
    }
    if ((u32)g >= 0x31) {
        while (true) {
        }
    }
    return lbl_3_rodata_4A368[g].mName;
}

#if !defined(MODULE_SERVER) && !defined(MODULE_ALONE) // (client only)
extern "C" const char* fn_3_847AC(int world) {
    strcpy(sFullName, fn_3_84774(fn_3_846D4(world)));
    strcat(sFullName, sSeparator);
    strcat(sFullName, fn_3_8473C(world));
    return sFullName;
}
#endif
