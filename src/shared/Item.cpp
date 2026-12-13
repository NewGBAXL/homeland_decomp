// Items (client, alone and server; the server lacks the descriptions): an item's base class and the item-table
// queries (category, subtype, the technique an item teaches, power cost),
// and ItemFormat, the printf the game's messages go through (%I an item's
// name, %D a number with separators). Placeholder names.
// NONMATCHING: draft.
#include "types.h"
#ifdef MODULE_SERVER
#include "server/Item.h"
#endif
#ifdef MODULE_ALONE
#include "alone/Item.h"
#endif
#include "game/Item.h"
#include "game/StateCC.h"
#include "game/CCreature.h"
#include "game/common.h"
#include "libc/stdarg.h"

extern "C" {
int sprintf(char* s, const char* format, ...);
char* strchr(const char* s, int c);
char* strcat(char* dst, const char* src);
char* strcpy(char* dst, const char* src);
u32 strlen(const char* s);
int abs(int n);
void fn_8001B56C(int value, char* out); // formats a number (main.dol)
extern unsigned char __ctype_map[];
extern const char* lbl_3_data_3854[]; // the descriptions, by item ID
}

// The techniques items teach: the item and the technique.
struct ItemTechniquePair {
    u16 mItem;
    u8 mTechnique;
};
static const ItemTechniquePair sItemTechniques[4] = {{0x1C, 0xF1}, {0x1A, 0xF2}, {0x2F, 0xF3}, {0x16, 0xF4}};

static const int sKindsA[7] = {0xB, 8, 1, 3, 7, 9, 0x13};

Item::Item(int id) {
    unk8 = -1;
    mId = id;
    mFlags = gItemKind[mId].mFlags;
}

#ifndef MODULE_SERVER // (not in the server's copy)
const char* ItemDescription(int id) {
    return lbl_3_data_3854[id];
}
#endif

#if defined(MODULE_ALONE) || defined(MODULE_SERVER)
extern "C" u8 fn_2_173C(int id) {
    return (gItemKind[id].mFlags >> 8) & 1;
}
#endif

int ItemCategory(int item) {
    if (item == 0x77) {
        return 1;
    }
    if (item == 0x91) {
        return 3;
    }
    if (item >= 0x77 && item <= 0x171) {
        return 2;
    }
    if (item >= 1 && item <= 0x75) {
        return 4;
    }
    if (item >= 0x76 && item <= 0x76) {
        return 5;
    }
    return 0;
}

int ItemSubtype(int item) {
    if (item >= 1 && item <= 0x35) {
        return 0;
    }
    if (item >= 0x36 && item <= 0x55) {
        return 1;
    }
    if (item >= 0x56 && item <= 0x75) {
        return 2;
    }
    return -1;
}

#if defined(MODULE_ALONE) || defined(MODULE_SERVER)
// The technique an item teaches (0: none).
int ItemTechnique(int item) {
    for (int i = 0; i < 4; i++) {
        if (item == sItemTechniques[i].mItem) {
            return sItemTechniques[i].mTechnique;
        }
    }
    return 0;
}
#endif

// The item that teaches a technique (0: none).
#ifndef MODULE_SERVER // (not in the server's copy)
extern "C" int fn_3_1608(int technique) {
    for (int i = 0; i < 4; i++) {
        if (technique == sItemTechniques[i].mTechnique) {
            return sItemTechniques[i].mItem;
        }
    }
    return 0;
}
#endif

extern "C" int fn_3_1698(int kind);

int ItemQueryA(int item) {
    if (ItemSubtype(item) == 0) {
        return fn_3_1698(gItemTable[item - 1].mWeaponKind);
    }
    return 0;
}

extern "C" int fn_3_1698(int kind) {
    int kinds[7] = {0xB, 8, 1, 3, 7, 9, 0x13};
    for (int i = 0; i < 7; i++) {
        if (kind == kinds[i]) {
            return 1;
        }
    }
    return 0;
}

#if defined(MODULE_ALONE) || defined(MODULE_SERVER)
struct ItemCost {
    s16 unk0;
    s16 unk2;
    s16 mCost;
};
extern "C" const ItemCost lbl_2_rodata_20F0[];

extern "C" int fn_2_1958(int item) {
    if (item < 0x77 || item > 0x171) {
        while (true) {
        }
    }
    return lbl_2_rodata_20F0[item - 0x77].mCost;
}
#endif

int ItemPowerCost(int item) {
    switch (item) {
    case 0x1C:
        return 0xD;
    case 0x16:
        return 0xB;
    case 0x1A:
        return 0xF;
    case 0x21:
        return 0xE;
    case 0x17:
        return 8;
    case 0x2F:
        return 0x12;
    case 0x4A:
        return 0xB;
    case 0x40:
        return 8;
    case 0x93:
        return 0xA;
    case 0x94:
        return 0x14;
    case 0x95:
        return 0x14;
    case 0x96:
        return 0x1E;
    case 0x97:
        return 0x19;
    }
    return 0;
}

extern "C" void ItemFormat(char* buf, u32 size, const char* format, ...) {
    va_list ap;
    va_start(ap, format);
    const char* fmt = format;
    while (*fmt) {
        if (*fmt != '%') {
            *buf++ = *fmt++;
            continue;
        }
        char spec[0x80];
        char* p = spec;
        *p++ = *fmt++;
        while (strchr("-+ #0", *fmt)) {
            *p++ = *fmt++;
        }
        if (*fmt == '*') {
            char width[0x20];
            int n = abs(va_arg(ap, int));
            *p = 0;
            fmt++;
            sprintf(width, "%d", n);
            strcat(p, width);
            while (*p) {
                p++;
            }
        } else {
            while (__ctype_map[(u8)*fmt] & 0x10) {
                *p++ = *fmt++;
            }
        }
        switch (*fmt) {
        case 'X':
        case 'c':
        case 'd':
        case 'i':
        case 'o':
        case 'u':
        case 'x': {
            int v = va_arg(ap, int);
            p[0] = *fmt++;
            p[1] = 0;
            buf += sprintf(buf, spec, v);
            break;
        }
        case 'f': {
            double v = va_arg(ap, double);
            p[0] = *fmt++;
            p[1] = 0;
            buf += sprintf(buf, spec, v);
            break;
        }
        case 's': {
            char* v = va_arg(ap, char*);
            p[0] = *fmt++;
            p[1] = 0;
            buf += sprintf(buf, spec, v);
            break;
        }
        case 'p': {
            void* v = va_arg(ap, void*);
            p[0] = *fmt++;
            p[1] = 0;
            buf += sprintf(buf, spec, v);
            break;
        }
        case '%':
            *buf++ = '%';
            break;
        case 'I': {
            const char* name = gItemNames[va_arg(ap, int)];
            strcpy(buf, name);
            buf += strlen(name);
            fmt++;
            break;
        }
        case 'D': {
            char number[0x20];
            fn_8001B56C(va_arg(ap, int), number);
            strcpy(buf, number);
            buf += strlen(number);
            fmt++;
            break;
        }
        default:
            while (true) {
            }
        }
    }
    *buf = 0;
    if (strlen(buf) >= size) {
        while (true) {
        }
    }
}

const char* Item::GetName() {
    return gItemNames[mId];
}

#pragma push
#pragma optimization_level 0
u8 Item::IsFlag0() const {
    return mFlags & 1;
}
#pragma pop
