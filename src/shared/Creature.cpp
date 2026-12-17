// alone unk_01CDAC (shared): its code differs a little from the client's and
// it builds gTechniqueClass at start in .bss (NONMATCHING there).
// The technique classes (client Creature.cpp): their table and what a
// class targets. The unit's Creature vtable and RTTI are not written yet
// (they wait for the shared Creature base). Placeholder names.
// NONMATCHING: draft.
// - alone/server __sinit: the original loads each class-name pointer by its own
//   symbol (lis/addi per name), the form the client gets for names defined in
//   another unit. With the names extern here, both sinits score 100%; defined
//   here, MWCC pools them through ...rodata.0 (moving them, static, [1] arrays,
//   one array, string literals: no change; only #pragma pool_data off file-wide
//   helps, and it unpools the header statics too). So the names and strings are
//   most likely a separate data-only unit (like client unk_08BB6C) that the
//   alone/server splits fold into this one; server .rodata has the sinit float
//   before the names, and alone puts gTechniqueClass in Creature_2's .data.
// - fn_3_84C70: the original addresses the flags as (gTechniqueClass + 4) +
//   idx*8 (addi 4 + lhzx; unk_055370 fn_3_553C4 has the same form); ours is add
//   + lhz 4. Tried: u16/int/ref/pointer locals, index casts and locals, helpers
//   returning a reference/pointer/value, the u8-flag shape of
//   MotionStateCCTechnique, sub-struct views, other optimizer pragmas.
#ifdef MODULE_ALONE
#include "alone/Creature.h"
#endif
#ifdef MODULE_SERVER
#include "server/unk_0E3168.h"
#endif
#include "types.h"
#include "game/StateCC.h"
#include "game/common.h"

class CCreature;

extern "C" {
// The class names (unk_08BB6C's messages).
extern const char* const lbl_3_rodata_4AB78;
extern const char* const lbl_3_rodata_4AB7C;
extern const char* const lbl_3_rodata_4AB80;
extern const char* const lbl_3_rodata_4AB84;
extern const char* const lbl_3_rodata_4AB88;
extern const char* const lbl_3_rodata_4AB8C;
extern const char* const lbl_3_rodata_4AB90;
extern const char* const lbl_3_rodata_4AB94;
extern const char* const lbl_3_rodata_4AB98;
extern const char* const lbl_3_rodata_4AB9C;
extern const char* const lbl_3_rodata_4ABA0;
extern const char* const lbl_3_rodata_4ABA4;
extern const char* const lbl_3_rodata_4ABA8;
extern const char* const lbl_3_rodata_4ABAC;
extern const char* const lbl_3_rodata_4ABB0;
extern const char* const lbl_3_rodata_4ABB4;
extern const char* const lbl_3_rodata_4ABB8;
extern const char* const lbl_3_rodata_4ABBC;
extern const char* const lbl_3_rodata_4ABC0;
extern const char* const lbl_3_rodata_4ABC4;
extern const char* const lbl_3_rodata_4ABC8;
extern const char* const lbl_3_rodata_4ABCC;
extern const char* const lbl_3_rodata_4ABD0;
}

TechniqueClass gTechniqueClass[0x1F] = {
    {lbl_3_rodata_4AB78, 0x4000}, {lbl_3_rodata_4AB7C, 0x4041}, {lbl_3_rodata_4AB7C, 0x4041},
    {lbl_3_rodata_4AB7C, 0x41F2}, {lbl_3_rodata_4AB84, 0x5401}, {lbl_3_rodata_4AB80, 0x5201},
    {lbl_3_rodata_4AB88, 0x5081}, {lbl_3_rodata_4ABA4, 0x6081}, {lbl_3_rodata_4AB9C, 0x6801},
    {lbl_3_rodata_4AB80, 0x5011}, {lbl_3_rodata_4AB8C, 0x5032}, {lbl_3_rodata_4AB90, 0x5052},
    {lbl_3_rodata_4AB94, 0x5022}, {lbl_3_rodata_4AB98, 0x6071}, {lbl_3_rodata_4AB9C, 0x6051},
    {lbl_3_rodata_4ABA0, 0x6021}, {lbl_3_rodata_4AB9C, 0x6011}, {lbl_3_rodata_4ABA8, 0x60B1},
    {lbl_3_rodata_4ABA8, 0xE0F1}, {lbl_3_rodata_4ABA8, 0x6072}, {lbl_3_rodata_4ABA8, 0x60B2},
    {lbl_3_rodata_4ABAC, 0x6052}, {lbl_3_rodata_4ABB0, 0x6022}, {lbl_3_rodata_4ABB8, 0x5023},
    {lbl_3_rodata_4ABBC, 0x6023}, {lbl_3_rodata_4ABB4, 0x7022}, {lbl_3_rodata_4ABC0, 0x9011},
    {lbl_3_rodata_4ABC4, 0xA011}, {lbl_3_rodata_4ABC8, 0xA031}, {lbl_3_rodata_4ABCC, 0xA032},
    {lbl_3_rodata_4ABD0, 0xE012},
};

#if defined(MODULE_ALONE) || defined(MODULE_SERVER)
// alone and the server have the class names here (the client's are in unk_08BB6C).
extern u32 lbl_2_data_9550[2] = {0x82C882B5, 0x00000000};
extern u32 lbl_2_data_9558[2] = {0x82B682D4, 0x82F10000};
extern u32 lbl_2_data_9560[2] = {0x82DD82A9, 0x82BD0000};
extern u32 lbl_2_data_9568[2] = {0x82C482AB, 0x00000000};
extern u32 lbl_2_data_9570[4] = {0x819693AE, 0x82A982B9, 0x82E98AE2, 0x00000000};
extern u32 lbl_2_data_9580[4] = {0x82DC82ED, 0x82E882BA, 0x82F182A2, 0x82F10000};
extern u32 lbl_2_data_9590[4] = {0x82DC82ED, 0x82E882CC, 0x82DD82A9, 0x82BD0000};
extern u32 lbl_2_data_95A0[4] = {0x82DC82ED, 0x82E882CC, 0x82C482AB, 0x00000000};
extern u32 lbl_2_data_95B0[4] = {0x82CD82C8, 0x82EA82BD, 0x82A082A2, 0x82C40000};
extern u32 lbl_2_data_95C0[4] = {0x82CD82C8, 0x82EA82BD, 0x82DD82A9, 0x82BD0000};
extern u32 lbl_2_data_95D0[4] = {0x82CD82C8, 0x82EA82BD, 0x82C482AB, 0x00000000};
extern u32 lbl_2_data_95E0[5] = {0x819697A3, 0x82EA82BD, 0x93AE82A9, 0x82B982E9, 0x8AE20000};
extern u32 lbl_2_data_95F4[4] = {0x82A082BD, 0x82E882A2, 0x82BF82DF, 0x82F10000};
extern u32 lbl_2_data_9604[5] = {0x82B182A4, 0x82CD82F1, 0x82A282CC, 0x82DD82A9, 0x82BD0000};
extern u32 lbl_2_data_9618[5] = {0x82B182A4, 0x82CD82F1, 0x82A282CC, 0x82C482AB, 0x00000000};
extern u32 lbl_2_data_962C[4] = {0x82B782D7, 0x82C482CC, 0x82C482AB, 0x00000000};
extern u32 lbl_2_data_963C[6] = {0x82DC82ED, 0x82E882CC, 0x82C482AB, 0x82CC82BE, 0x82EA82A9, 0x00000000};
extern u32 lbl_2_data_9654[7] = {0x82B182A4, 0x82CD82F1, 0x82A282CC, 0x82C482AB, 0x82CC82BE, 0x82EA82A9, 0x00000000};
extern u32 lbl_2_data_9670[6] = {0x82DC82ED, 0x82E882CC, 0x82BD82A8, 0x82EA82BD, 0x82DD82A9, 0x82BD0000};
extern u32 lbl_2_data_9688[5] = {0x82BD82A8, 0x82EA82C4, 0x82A282E9, 0x2082DD82, 0xA982BD00};
extern u32 lbl_2_data_969C[5] = {0x82BD82A8, 0x82EA82C4, 0x82A282E9, 0x2082A082, 0xA282C400};
extern u32 lbl_2_data_96B0[6] = {0x8D4C94CD, 0x88CD82CC, 0x96A195FB, 0x90B68E80, 0x96E282ED, 0x82B80000};
extern const char* const lbl_3_rodata_4AB78 = (const char*)lbl_2_data_9550;
extern const char* const lbl_3_rodata_4AB7C = (const char*)lbl_2_data_9558;
extern const char* const lbl_3_rodata_4AB80 = (const char*)lbl_2_data_9560;
extern const char* const lbl_3_rodata_4AB84 = (const char*)lbl_2_data_9568;
extern const char* const lbl_3_rodata_4AB88 = (const char*)lbl_2_data_9570;
extern const char* const lbl_3_rodata_4AB8C = (const char*)lbl_2_data_9580;
extern const char* const lbl_3_rodata_4AB90 = (const char*)lbl_2_data_9590;
extern const char* const lbl_3_rodata_4AB94 = (const char*)lbl_2_data_95A0;
extern const char* const lbl_3_rodata_4AB98 = (const char*)lbl_2_data_95B0;
extern const char* const lbl_3_rodata_4AB9C = (const char*)lbl_2_data_95C0;
extern const char* const lbl_3_rodata_4ABA0 = (const char*)lbl_2_data_95D0;
extern const char* const lbl_3_rodata_4ABA4 = (const char*)lbl_2_data_95E0;
extern const char* const lbl_3_rodata_4ABA8 = (const char*)lbl_2_data_95F4;
extern const char* const lbl_3_rodata_4ABAC = (const char*)lbl_2_data_9604;
extern const char* const lbl_3_rodata_4ABB0 = (const char*)lbl_2_data_9618;
extern const char* const lbl_3_rodata_4ABB4 = (const char*)lbl_2_data_962C;
extern const char* const lbl_3_rodata_4ABB8 = (const char*)lbl_2_data_963C;
extern const char* const lbl_3_rodata_4ABBC = (const char*)lbl_2_data_9654;
extern const char* const lbl_3_rodata_4ABC0 = (const char*)lbl_2_data_9670;
extern const char* const lbl_3_rodata_4ABC4 = (const char*)lbl_2_data_9688;
extern const char* const lbl_3_rodata_4ABC8 = (const char*)lbl_2_data_969C;
extern const char* const lbl_3_rodata_4ABCC = (const char*)lbl_2_data_9688;
extern const char* const lbl_3_rodata_4ABD0 = (const char*)lbl_2_data_96B0;
#endif


#ifndef MODULE_SERVER // (not in the server's copy)
// The classes for nobody, the user or everyone.
static inline bool IsUntargeted(const int* cls) {
    int k = *cls;
    return k == 2 || k == 0 || k == 3;
}

// An area class that doesn't face its target.
static inline bool IsArea(const int* cls) {
    u32 flags = gTechniqueClass[*cls].mFlags;
    return (flags & 0x3000) == 0x3000 && (flags & 3) != 1;
}

// Whether a technique class needs a target picked.
#pragma push
#pragma opt_common_subs off
extern "C" bool fn_3_84C70(const int* cls) {
    return !(IsUntargeted(cls) || IsArea(cls));
}
#pragma pop

// The target of a class that needs none picked.
extern "C" CCreature* fn_3_84CF4(const int* cls, CCreature* user) {
    if (fn_3_84C70(cls)) {
        while (true) {
        }
    }
    switch (*cls) {
    case 0:
        return 0;
    case 2:
        return user;
    case 3:
        return 0;
    default:
        while (true) {
        }
    }
}

#endif

// A technique's target filter kind (TargetFilter::Create).
extern "C" int fn_3_84D7C(int technique) {
    int kind = 0xFF;
    if (technique == 1) {
        return 0;
    }
    if (technique == 3) {
        return 0x15;
    }
    if (technique == 4) {
        return 0x13;
    }
    if (technique == 5) {
        return 0x16;
    }
    if (technique == 2) {
        return 0x13;
    }
    if (technique == 6) {
        return 6;
    }
    if (technique == 7) {
        return 0xC;
    }
    if (technique == 8) {
        return 0x17;
    }
    if (technique == 0x12) {
        return 0xE;
    }
    u16 flags = gTechniqueClass[technique].mFlags;
    switch (flags & 0x3000) {
    case 0x1000:
        switch (flags & 0xFF0) {
        case 0x50:
            switch (flags & 0xC000) {
            case 0x4000:
                kind = 2;
                break;
            }
            break;
        case 0x10:
            switch (flags & 0xC000) {
            case 0x4000:
                kind = 4;
                break;
            case 0x8000:
                kind = 0x19;
                break;
            }
            break;
        case 0x20:
            switch (flags & 0xC000) {
            case 0x4000:
                kind = 0x13;
                break;
            }
            break;
        case 0x70:
            switch (flags & 0xC000) {
            case 0x4000:
                kind = 1;
                break;
            }
            break;
        case 0x30:
            switch (flags & 0xC000) {
            case 0x4000:
                kind = 5;
                break;
            case 0x8000:
                kind = 0x18;
                break;
            }
            break;
        }
        break;
    case 0x2000:
        switch (flags & 0xFF0) {
        case 0x50:
            kind = 8;
            break;
        case 0x10:
            switch (flags & 0xC000) {
            case 0x4000:
                kind = 0xA;
                break;
            case 0x8000:
                kind = 0x1B;
                break;
            case 0xC000:
                kind = 0xF;
                break;
            }
            break;
        case 0x20:
            kind = 9;
            break;
        case 0x70:
            kind = 7;
            break;
        case 0x30:
            switch (flags & 0xC000) {
            case 0x4000:
                kind = 0xB;
                break;
            case 0x8000:
                kind = 0x1A;
                break;
            }
            break;
        case 0xB0:
            kind = 0xD;
            break;
        case 0x400:
            kind = 0x13;
            break;
        }
        break;
    case 0x3000:
        switch (flags & 0xFF0) {
        case 0x50:
            kind = 0x11;
            break;
        case 0x20:
            kind = 0x12;
            break;
        case 0x70:
            kind = 0x10;
            break;
        }
        break;
    }
    if (kind == 0xFF) {
        while (true) {
        }
    }
    return kind;
}
