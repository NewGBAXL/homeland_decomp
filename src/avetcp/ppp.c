/* AVE-TCP: ppp (m2c draft; see docs/avetcp.md). Names are placeholders.
 * NONMATCHING: m2c draft. */
#include "avetcp/avetcp.h"

/* still largely m2c output: fields are reached by offset */
#define FIELD(expr, type_ptr, offset) (((type_ptr)(expr))[(offset) / sizeof(*(type_ptr)0)])
#define FIELD_B(expr, type_ptr, offset) (*(type_ptr)((s8*)(expr) + (offset)))

extern s16 lbl_804D8B50;
extern s16 lbl_804D8B52;
extern s16 lbl_804D8B54;
extern s16 lbl_804D8B56;
extern s16 lbl_804D8B58;
extern s16 lbl_804D8B5A;
extern s16 lbl_804D8B5C;
extern s16 lbl_804D8B5E;
extern s16 lbl_804D8B60;
extern s32 lbl_804D8B64;
extern s32 lbl_804D8B68;
extern s32 lbl_804D8B6C;
extern s32 lbl_804D8B78;
extern s32 lbl_804D8CF0;
extern s32 lbl_804D8CF4;
extern s32 lbl_804D9F10;
extern u16 lbl_804D8B72;
extern u16 lbl_804D9F14;
extern u8 fn_8007A06C[];
extern u8 fn_8007A1F8[];
extern u8 fn_8007A3B8[];
extern u8 fn_8007A504[];
extern u8 fn_8007AC80[];
extern u8 lbl_800F53E0[];
extern u8 lbl_800F53F0[];
extern u8 lbl_800F5408[];
extern u8 lbl_800F5418[];
extern u8 lbl_804A0748[];
extern u8 lbl_804A0820[];
extern u8 lbl_804A0968[];
extern u8 lbl_804A0AB8[];
extern u8 lbl_804A0AF8[];
extern u8 lbl_804A0B10[];
extern u8 lbl_804A0C90[];
extern void *lbl_804A1FE8[]; /* the PPP lock */
extern u8 lbl_804A9118[];
extern u8 lbl_804D8B70;
extern u8 lbl_804D9F16;
extern u8 lbl_804D9F18[5];
extern u8 lbl_804D9F20[7];
extern u8 lbl_804D9F28[]; // "IPcp" (.sdata2)

s32 fn_80071F20();
s32 fn_80071F24();
s32 * fn_80071F2C();
s32 fn_80071F98();
s32 fn_80071F9C();
s32 fn_80072090();
s32 fn_80072098();
s32 fn_80072270();
s32 fn_8007227C();
s32 fn_80072330();
s16 fn_80072338();
s32 fn_80072340();
s32 fn_800723A0();
s16 fn_80072404();
s16 fn_8007275C();
s16 fn_80072840();
s32 fn_80072A34(s32 arg0);
u16 fn_80072A80();
s32 fn_80072C28();
s32 fn_80073DF8();
s32 fn_80073E4C();
s32 fn_80074188();
s32 fn_800741A8();
s32 fn_800743CC();
s32 fn_800748C0();
u32 fn_800748E0();
s32 fn_80074920();
s32 fn_80074940();
s16 fn_80074980();
s16 fn_800758FC();
s16 fn_8007AFE8();
s32 fn_8007B5D8();
s32 fn_8007C51C();
s32 fn_8007C544();
s32 fn_8007C570();
s32 fn_8007C5D4();
u8 ** fn_8007C640();
s16 fn_8007C680();
s32 fn_8007C760();
s32 fn_8007C794(u8 *arg0);
void * fn_8007C79C();
s32 fn_8007C7E0();
s32 fn_8007C96C();
s32 fn_8007CA5C();
s16 fn_8007D590();
s32 fn_8007D5DC();
s32 fn_8007D5F0();
s32 fn_8007D614();
s32 fn_8007D63C();
s32 fn_8007E214();
s16 fn_8007E288();
s32 fn_8007E318();
s32 fn_8007E3EC();
s16 fn_8007E528();
s16 fn_8007E5A4();
s16 fn_8007E634();
s16 fn_8007E6FC();
s32 fn_8007F944();
s32 fn_8007F94C(s16 mine, s16 his);
s32 fn_8007FA20();
s32 fn_8007FA48();
s16 fn_8007FA74();
s32 fn_8007FB00();
s32 fn_8007FBCC();
s32 fn_8007FC38();
s32 fn_8007FC5C();
s32 fn_80080B30();
s32 fn_80080C5C();
s32 fn_80080F58();
s16 fn_8008489C();
s32 fn_800848F0();
s32 fn_8008499C();
s16 fn_80084A24();
s32 fn_800A2AF8();
s32 fn_800A474C();
s32 fn_800A4774();
s32 fn_800A47A0();

s32 ppp_term(void);
s16 ppp_init(void);
u8 *fn_80075B6C(void);
u8 *fn_80075BB4(u32 arg0);
void fn_80075C40(u8 *stat);
s32 ppp_stop(u8 *arg0);
s32 ppp_start(u8 *arg0);
s32 ppp_stat(u8 *arg0);
s16 fn_80075FA0(u8 *arg0);
s32 fn_8007614C(void);
s32 fn_800761B8(void);
s32 fn_800762BC(void);
void fn_80076B98(void);
s32 fn_80076BC0(void);
s32 fn_80076BEC(struct PppFsmHead *fsm);
void fn_80076D20(u8 *arg0);
s32 fn_80076E60(u8 *arg0);
s32 fn_80076E88(u8 *arg0);
void fn_80076EBC(u8 *arg0, s32 arg1);
s32 fn_800770E4(u8 *arg0, u8 *arg1, u8 *arg2);
void fn_80077188(u8 *arg0);
void fn_800771D8(u8 *arg0);
s32 fn_800772D0(u8 *arg0, u8 *arg1, u8 *arg2);
void fn_800776C0(u8 *arg0, u8 *arg1, u8 *arg2);
u8 *fn_800779F4(u8 *arg0);
s32 fn_80077B3C(u8 *arg0);
void fn_80077B70(void);
s16 fn_80077BBC(void);
s32 fn_80077CFC(s16 arg0, s32 arg1, s32 arg2, s32 arg3);
s32 fn_80077DF0(s16 arg0, s32 arg1, s32 arg2);
typedef struct PppBufPool {
    u8 pad[0xC];
    s16 *mUsed;
    u32 mBase;
    s16 mSize;
    s16 mCount;
} PppBufPool;

s32 fn_80077EE4(s16 arg0, u32 arg1);
s32 fn_80077F70(s16 arg0);
s32 fn_80077F94(s16 arg0);
s32 fn_80077FB8(s16 arg0);
s32 fn_80078008(s16 arg0);
s16 fn_80078040(s16 arg0);
s32 fn_800780C0(s16 arg0);
s16 fn_80078104(s16 arg0, s16 arg1);
s32 fn_8007816C(s16 arg0, u8 *arg1);
void fn_800781F4(u8 *arg0);
void fn_800782AC(u8 *arg0, s32 unused1);
void fn_800783BC(u8 *arg0);
void fn_800784B8(u8 *arg0);
void fn_800785C8(u8 *arg0);
void fn_80078758(u8 *arg0, u8 **arg1);
void fn_80079160(u8 *arg0);
s32 fn_800791B8(u8 *arg0);
s32 fn_8007922C(u8 *fsm, u8 code, u8 id, u8 *buf);
void fn_80079380(s32 arg0);
s32 fn_800793A4(void);
void fn_800793AC(void);
s32 fn_800793B0(u8 *arg0, s32 arg1);
s16 fn_8007941C(u8 *arg0, s32 arg1);
u16 fn_80079494(u8 *p, u8 *pkt, u16 len);
s32 fn_80079558(s32 arg0, u8 *arg1, u16 arg2);
u32 fn_800795E8(u8 *arg0, u8 **arg1);
u8 **fn_8007975C(u8 *arg0, s32 arg1, u16 arg2);
s32 fn_800798D8(u8 *arg0);
void fn_80079AAC(u8 *arg0);

typedef struct PppOptTmpl {
    u32 w[9];
} PppOptTmpl;

typedef struct PppOptSet {
    s16 mCount;
    PppOptTmpl mWant;
    PppOptTmpl mAllow;
} PppOptSet;

// IPCP's FSM definition (lbl_804A0B10): name, protocol, timers, callbacks, option sets.
typedef struct PppFsmDef {
    void *mName;
    s16 mProto;
    s16 mMaxCode;
    s8 m8;
    s8 m9;
    s8 mA;
    s8 mB;
    s32 mTimeout;
    void *mFuncs[11];
    PppOptSet mLocal;
    PppOptSet mPeer;
} PppFsmDef;
s32 fn_80079C98(s16 arg0, u8 *arg1);
s32 fn_80079D14(u8 *arg0, s32 arg1);
s32 fn_80079D4C(u8 *arg0, s32 arg1);
s32 fn_80079D84(u8 *arg0, s32 arg1);
s32 fn_80079DBC(u8 *arg0, s32 arg1);
s32 fn_80079DF4(u8 *arg0, s32 arg1);
s32 fn_80079E2C(u8 *arg0, s32 arg1);
s32 fn_80079E64(u8 *arg0);
void fn_80079EAC(u8 *arg0);
void fn_80079ED4(u8 *arg0);
/* LCP's options on a link (at the FSM's 0x30): what each side wants and
 * what was agreed (0x24 bytes each), and then the link's ACCM state. */
typedef struct PppLcpOpts {
    s16 mFlags;
    u8 unk2[2];
    u32 m4;
    u32 m8;
    u8 unkC[2];
    s16 mE;
    u8 unk10[0x14];
} PppLcpOpts;

typedef struct PppLcpSide {
    s16 mFlags;
    u8 unk2[2];
    PppLcpOpts mWant;
    PppLcpOpts mGot;
} PppLcpSide;

typedef struct PppLcpLink {
    PppLcpSide mLocal;
    PppLcpSide mPeer;
    s32 m98;
} PppLcpLink;

void fn_80079EE4(u8 *arg0);
void fn_80079F90(u8 *arg0);
void fn_80079FC8(s32 arg0);
void fn_80079FEC(u8 *arg0);

s32 ppp_term(void) {
    if (fn_80072338() == 0) {
        return 0;
    }
    if (((s16) lbl_804D8B5A != 0) && ((s16) lbl_804D8B54 != 0)) {
        fn_80072C28();
        lbl_804D8B54 = 0;
    }
    fn_80072340();
    fn_80076B98();
    fn_8007D614();
    fn_80071F20();
    fn_800A474C();
    fn_80077B70();
    fn_8007FA20();
    fn_8007C51C();
    return 0;
}

s16 ppp_init(void) {
    s16 i;
    s16 ret;
    u8 *link;

    fn_8007C544();
    fn_8007FA48();
    ret = fn_80077BBC();
    if (ret < 0) {
        return -1;
    }
    fn_800A4774();
    fn_80071F24();
    fn_8007D63C();
    fn_80076BC0();
    fn_80072098();
    fn_80074940(lbl_804A0748, 0, 0xD8);
    link = lbl_804A0748;
    for (i = 0; i < 1; i++, link += 0xD8) {
        fn_80074960((void*)(link + 0x1C), (const void*)(FIELD(lbl_804A9118, s32 *, 0x4C)), (u32)(0x60));
    }
    lbl_804D8B60 = 0;
    lbl_804D8B5E = 0;
    lbl_804D8B5C = 0;
    lbl_804D8B5A = 0;
    lbl_804D8B58 = 0;
    lbl_804D8B54 = 0;
    if (fn_8007FA74() == 0) {
        fn_80080B30(0);
    }
    fn_800723A0();
    return ret;
}

u8 *fn_80075B6C(void) {
    s32 unused0; /* frame filler */
    fn_800741A8(lbl_804A1FE8[0]);
    fn_80074188(lbl_804A1FE8[0]);
    return lbl_804A0748 + 0x1C;
}

/* Sets the session's 0x60-byte settings block (from the defaults when
 * none is given) and returns it. */
u8 *fn_80075BB4(u32 src) {
    u8 *g;

    fn_800741A8(lbl_804A1FE8[0]);
    g = lbl_804A0748;
    if (src == 0) {
        fn_80074960((void *)(g + 0x1C), (const void *)FIELD(lbl_804A9118, u32 *, 0x4C), 0x60);
    } else {
        fn_80074960((void *)(g + 0x1C), (const void *)src, 0x60);
    }
    fn_80074188(lbl_804A1FE8[0]);
    return g + 0x1C;
}

void fn_80075C40(u8 *stat) {
    ppp_stat(stat);
}

s32 ppp_stop(u8 *arg0) {
    u8 stat[0x38];
    s32 t;

    if (fn_80072338() != 0) {
        fn_800741A8(lbl_804A1FE8[0]);
        lbl_804D8B64 = 0;
        if (lbl_804D8B5A != 0) {
            lbl_804D8B5C = 1;
            lbl_804D8B60 = 6;
        } else {
            lbl_804D8B5E = 0;
            lbl_804D8B60 = 0;
        }
        fn_80074188(lbl_804A1FE8[0]);
    }
    if (arg0 == NULL || *(s16 *)arg0 == 0) {
        return 0;
    }
    for (t = 0; t < 300000; t += 200) {
        fn_800743CC(200);
        ppp_stat(stat);
        if (*(s16 *)(stat + 4) == 0) {
            return 0;
        }
    }
    return -1;
}

s32 ppp_start(u8 *arg0) {
    u8 stat[0x38];
    s32 t;

    if (arg0 == NULL) {
        return -1;
    }
    if (fn_80075FA0(arg0) < 0) {
        return -1;
    }
    if (*(s16 *)(arg0 + 4) == 0) {
        return 0;
    }
    for (t = 0; t < 300000; t += 200) {
        fn_800743CC(200);
        ppp_stat(stat);
        switch (*(s16 *)(stat + 4)) {
        case 4:
            return 0;
        case 8:
            return -2;
        case 5:
            return -3;
        }
    }
    return -1;
}

s32 ppp_stat(u8 *arg0) {
    s32 sp10;
    s32 spC;
    u8 *temp_r31;

    if (fn_80072338() == 0) {
        return 0;
    }
    if (arg0 == NULL) {
        return 0;
    }
    fn_800741A8(lbl_804A1FE8[0]);
    temp_r31 = FIELD(lbl_804A0820, u8 **, 0x104);
    if ((u8) FIELD(lbl_804A0820, u8 *, 0x6C) == 5) {
        FIELD(arg0, s16 *, 0) = 1;
    } else {
        FIELD(arg0, s16 *, 0) = 0;
    }
    FIELD(arg0, s32 *, 0x10) = (s32) FIELD(FIELD(lbl_804A0820, u8 **, 0x9C), s32 *, 8);
    FIELD(arg0, s32 *, 0x14) = (s32) FIELD(FIELD(lbl_804A0820, u8 **, 0x9C), s32 *, 0xC);
    FIELD(arg0, s32 *, 0x18) = (s32) FIELD(FIELD(lbl_804A0820, u8 **, 0x9C), s32 *, 0x18);
    FIELD(arg0, s32 *, 0x1C) = (s32) FIELD(FIELD(lbl_804A0820, u8 **, 0x9C), s32 *, 0x1C);
    FIELD(arg0, s32 *, 0x20) = (s32) FIELD(FIELD(lbl_804A0820, u8 **, 0x9C), s32 *, 0x64);
    FIELD(arg0, s32 *, 0x24) = (s32) FIELD(FIELD(lbl_804A0820, u8 **, 0x9C), s32 *, 0x68);
    if ((u8) FIELD(lbl_804A0820, u8 *, 0xD4) == 5) {
        FIELD(arg0, s16 *, 2) = 1;
    } else {
        FIELD(arg0, s16 *, 2) = 0;
    }
    sp10 = FIELD(temp_r31, s32 *, 8);
    spC = FIELD(temp_r31, s32 *, 0xC);
    fn_80074960(arg0 + 0x28, &sp10, 4);
    fn_80074960(arg0 + 0x2C, &spC, 4);
    sp10 = FIELD(temp_r31, s32 *, 0x10);
    spC = FIELD(temp_r31, s32 *, 0x14);
    fn_80074960(arg0 + 0x30, &sp10, 4);
    fn_80074960(arg0 + 0x34, &spC, 4);
    FIELD(arg0, s16 *, 4) = (s16) lbl_804D8B60;
    FIELD(arg0, s32 *, 8) = (s32) lbl_804D8CF4;
    FIELD(arg0, s16 *, 6) = (s16) lbl_804D8B58;
    FIELD(arg0, s16 *, 0xC) = (s16) lbl_804D8B5A;
    fn_80074188(lbl_804A1FE8[0]);
    return 0;
}

s16 fn_80075FA0(u8 *arg0) {
    s32 var_r30;

    if (fn_80072338() == 0) {
        return -1;
    }
    fn_80073E4C(arg0 + 0x38);
    fn_800741A8(lbl_804A1FE8[0]);
    if ((s16) lbl_804D8B5A == 0) {
        FIELD(lbl_804A0748, u16 *, 0) = (u16) FIELD(arg0, u16 *, 0);
        FIELD(lbl_804A0748, s16 *, 2) = (s16) FIELD(arg0, s16 *, 2);
        lbl_804D8B52 = FIELD(arg0, s16 *, 2);
        FIELD(lbl_804A0748, s16 *, 4) = (s16) FIELD(arg0, s16 *, 4);
        FIELD(lbl_804A0748, s32 *, 0xC) = (s32) FIELD(arg0, s32 *, 8);
        FIELD(lbl_804A0748, s32 *, 0x10) = (s32) FIELD(arg0, s32 *, 0xC);
        FIELD(lbl_804A0748, s32 *, 0x14) = (s32) FIELD(arg0, s32 *, 0x10);
        FIELD(lbl_804A0748, s32 *, 0x18) = (s32) FIELD(arg0, s32 *, 0x14);
        fn_80074960(lbl_804A0748 + 0x7C, arg0 + 0x18, 0xA);
        fn_80074960(lbl_804A0748 + 0x88, arg0 + 0x24, 0x10);
        fn_80074960(lbl_804A0748 + 0x98, arg0 + 0x34, 0x10);
        if ((s16) FIELD(lbl_804A0748, s16 *, 0x9A) == 0) {
            FIELD(lbl_804A0748, s16 *, 0x9A) = (s16) FIELD(lbl_804A0AF8, s16 *, 0x14);
        }
        FIELD(lbl_804A0748, s32 *, 0xA8) = (s32) FIELD(arg0, s32 *, 0x44);
        FIELD(lbl_804A0748, s32 *, 0xAC) = (s32) FIELD(arg0, s32 *, 0x48);
        FIELD(lbl_804A0748, s32 *, 0xB0) = (s32) FIELD(arg0, s32 *, 0x4C);
        FIELD(lbl_804A0748, s32 *, 0xB4) = (s32) FIELD(arg0, s32 *, 0x50);
        FIELD(lbl_804A0748, s32 *, 0xB8) = (s32) FIELD(arg0, s32 *, 0x54);
        FIELD(lbl_804A0748, s32 *, 0xBC) = (s32) FIELD(arg0, s32 *, 0x58);
        fn_80074960(lbl_804A0748 + 0xC0, arg0 + 0x5C, 8);
        fn_80074960(lbl_804A0748 + 0xC8, arg0 + 0x64, 8);
        lbl_804D8B60 = 1;
        lbl_804D8B58 = 0;
        lbl_804D8B5E = 1;
        lbl_804D8B68 = (s32) FIELD(lbl_804A0748, u16 *, 0);
        lbl_804D8B64 = FIELD(lbl_804A0748, s32 *, 0x18);
        if (FIELD(lbl_804A0748, u16 *, 0) & 4) {
            lbl_804D8B50 = 1;
        } else {
            lbl_804D8B50 = 0;
        }
        fn_80072098();
        var_r30 = 0;
    } else {
        var_r30 = -1;
    }
    fn_80074188(lbl_804A1FE8[0]);
    return var_r30;
}

/* Whether the link is down: dropped, closing, or silent for over a
 * minute. */
s32 fn_8007614C(void) {
    u8 *g = lbl_804A0748;
    s32 now;

    fn_80073DF8(&now);
    if (lbl_804D8B60 == 5 || lbl_804D8B5C != 0 || (u32)(now - FIELD(g, s32 *, 8)) > 60000) {
        return 1;
    }
    return 0;
}

/* Close the link: wait out a running negotiation, then drop the
   connection state. */
s32 fn_800761B8(void) {
    u8 *g = lbl_804A0748;
    u8 *state = g + 0xDC;
    u8 *busy = g + 0xD8;
    void **lock;

    fn_800782AC(state, (s32)g);
    if (*state == 6) {
        lock = lbl_804A1FE8;
        while (*busy != 0) {
            fn_80074188(lock[0]);
            fn_8007FB00();
            fn_800743CC(FIELD(lock, s16 *, 8));
            fn_800741A8(lock[0]);
        }
    }
    lbl_804D8B5C = 0;
    lbl_804D8B60 = 7;
    fn_8007E214(0);
    if (FIELD(g, s16 *, 0x22) != 0 && FIELD(g, u8 **, 0x60) != 0 && fn_800748E0(FIELD(g, u8 **, 0x60)) != 0) {
        fn_800A47A0(FIELD(g, u8 **, 0x60), g);
    }
    if ((s16) lbl_804D8B54 != 0) {
        fn_80072C28();
        lbl_804D8B54 = 0;
    }
    lbl_804D8B5A = 0;
    lbl_804D8B5E = 0;
    lbl_804D8B5C = 0;
    lbl_804D8B60 = 0;
    return 0;
}

/* The PPP configuration block: its status callback. */
typedef struct PppCb {
    /* 0x00 */ u16 mFlags; /* 2, 4: see the callers */
    /* 0x02 */ s16 m02;
    /* 0x04 */ u8 unk04[0x8];
    /* 0x0C */ s32 m0C;
    /* 0x10 */ s32 m10;
    /* 0x14 */ u8 unk14[0x4];
    /* 0x18 */ s32 (*mReport)(s16 status, s32 arg);
    /* 0x1C */ s16 m1C;
    /* 0x1E */ s16 m1E;
    /* 0x20 */ s16 m20;
    /* 0x22 */ u8 unk22[0x46];
    /* 0x68 */ s32 m68;
    /* 0x6C */ s32 m6C;
    /* 0x70 */ s32 m70;
    /* 0x74 */ s32 m74;
    /* 0x78 */ s32 m78;
    /* 0x7C */ u8 unk7C[0xE];
    /* 0x8A */ s16 m8A;
    /* 0x8C */ s16 m8C;
    /* 0x8E */ u8 unk8E[0xA];
    /* 0x98 */ u16 m98;
    /* 0x9A */ u16 m9A;
    /* 0x9C */ s32 m9C;
    /* 0xA0 */ u16 mA0;
    /* 0xA2 */ u16 mA2;
    /* 0xA4 */ s16 mA4;
    /* 0xA6 */ u8 unkA6[0x2];
    /* 0xA8 */ s32 mA8;
    /* 0xAC */ s32 mAC;
    /* 0xB0 */ s32 mB0;
    /* 0xB4 */ s32 mB4;
    /* 0xB8 */ s32 mB8;
    /* 0xBC */ s32 mBC;
    /* 0xC0 */ u8 unkC0[0x4C];
    /* 0x10C */ u8 *m10C;
} PppCb;

s32 fn_800762BC(void) {
    struct {
        s32 m00;
        u16 m04;
        u16 mType; /* 4: Ethernet (PPPoE) */
        s32 m08;
        u16 mMtu;
        u16 m0E;
        s32 m10;
        s32 m14;
    } dev;
    s32 sp10;
    s32 spC;
    s16 temp_r3;
    s16 temp_r3_2;
    s16 temp_r3_3;
    s32 var_r0;
    s32 var_r30;
    u32 temp_r29;
    s16 ret;
    u8 *p;
    u8 *q;
    PppCb *cfg = (PppCb *)lbl_804A0748;
    s32 unused; /* the original left one */

    lbl_804D8B60 = 2;
    lbl_804D8B5E = 0;
    fn_80073DF8(&lbl_804D8B6C);
    lbl_804D8B5A = 1;
    if ((fn_8007E6FC(0, 0, cfg) != 0) || ((s16) lbl_804D8B5C != 0)) {
        if ((s16) lbl_804D8B5C != 0) {
            lbl_804D8B58 = 0xD;
        } else {
            lbl_804D8B58 = 1;
        }
        lbl_804D8B60 = 8;
        if (cfg->mReport != NULL) {
            fn_80074188(lbl_804A1FE8[0]);
            cfg->mReport(lbl_804D8B58, 0);
            fn_800741A8(lbl_804A1FE8[0]);
        }
        return 0;
    }
    if (!(cfg->mFlags & 4)) {
        if ((cfg->m8A == 1) && ((s16)fn_80072A34(0) != 0)) {
            lbl_804D8B58 = 1;
            lbl_804D8B60 = 8;
            if (cfg->mReport != NULL) {
                fn_80074188(lbl_804A1FE8[0]);
                cfg->mReport(lbl_804D8B58, 0);
                fn_800741A8(lbl_804A1FE8[0]);
            }
            return 0;
        }
        if (cfg->m1C != 0) {
            var_r0 = fn_80072840(cfg->m68, cfg->m6C, cfg->m70, cfg->m74, cfg->m78);
        } else {
            var_r0 = fn_80072840(0, 0, 0, 0, 0);
        }
        if ((s16)var_r0 != 0) {
            lbl_804D8B58 = 1;
            lbl_804D8B60 = 8;
            if (cfg->mReport != NULL) {
                fn_80074188(lbl_804A1FE8[0]);
                cfg->mReport(lbl_804D8B58, 0);
                fn_800741A8(lbl_804A1FE8[0]);
            }
            return 0;
        }
        if (cfg->mFlags & 2) {
            lbl_804D8B60 = 0xA;
            goto block_50;
        }
        if (cfg->m1E != 0) {
            temp_r3 = fn_800758FC(cfg);
            if (temp_r3 != 0) {
                lbl_804D8B58 = temp_r3;
                lbl_804D8B60 = 8;
                if (cfg->mReport != NULL) {
                    fn_80074188(lbl_804A1FE8[0]);
                    cfg->mReport(lbl_804D8B58, 0);
                    fn_800741A8(lbl_804A1FE8[0]);
                }
                return 0;
            }
        }
        goto block_28;
    }
block_28:
    if (cfg->m20 != 0) {
        temp_r29 = cfg->m8C * 0x3E8;
        fn_80073DF8(&spC);
loop_30:
        if (fn_80072A80() == 0) {
            if (!(cfg->mFlags & 4)) {
                temp_r3_2 = fn_8007275C();
                if (temp_r3_2 >= 0) {
                    if (temp_r3_2 != 0) {
                        lbl_804D8B58 = temp_r3_2;
                        lbl_804D8B60 = 8;
                        if (cfg->mReport != NULL) {
                            fn_80074188(lbl_804A1FE8[0]);
                            cfg->mReport(lbl_804D8B58, 0);
                            fn_800741A8(lbl_804A1FE8[0]);
                        }
                        return 0;
                    }
                    goto block_50;
                }
                goto block_41;
            }
            temp_r3_3 = fn_80072404();
            if (temp_r3_3 != 0) {
                lbl_804D8B58 = temp_r3_3;
                lbl_804D8B60 = 8;
                if (cfg->mReport != NULL) {
                    fn_80074188(lbl_804A1FE8[0]);
                    cfg->mReport(lbl_804D8B58, 0);
                    fn_800741A8(lbl_804A1FE8[0]);
                }
                return 0;
            }
block_41:
            fn_80073DF8(&sp10);
            if (((s16) lbl_804D8B5C != 0) || ((u32) (sp10 - spC) > temp_r29)) {
                if ((s16) lbl_804D8B5C != 0) {
                    lbl_804D8B58 = 0xD;
                } else {
                    lbl_804D8B58 = 0xC;
                }
                lbl_804D8B60 = 8;
                if (cfg->mReport != NULL) {
                    fn_80074188(lbl_804A1FE8[0]);
                    cfg->mReport(lbl_804D8B58, 0);
                    fn_800741A8(lbl_804A1FE8[0]);
                }
                return 0;
            }
            fn_80074188(lbl_804A1FE8[0]);
            fn_800743CC(0x64);
            fn_800741A8(lbl_804A1FE8[0]);
            goto loop_30;
        }
        goto block_50;
    }
block_50:
    if (cfg->mFlags & 2) {
        lbl_804D8B60 = 0xA;
        while ((s16) lbl_804D8B60 == 0xA) {
            fn_80074188(lbl_804A1FE8[0]);
            fn_800743CC(0x64);
            fn_8007FB00();
            fn_800741A8(lbl_804A1FE8[0]);
        }
        if ((s16) lbl_804D8B60 != 1) {
            if (cfg->mReport != NULL) {
                fn_80074188(lbl_804A1FE8[0]);
                lbl_804D8B58 = 1;
                cfg->mReport(lbl_804D8B58, 0);
                fn_800741A8(lbl_804A1FE8[0]);
            }
            return 0;
        }
        goto block_58;
    }
block_58:
    fn_80074188(lbl_804A1FE8[0]);
    fn_800743CC(0x1F4);
    fn_800741A8(lbl_804A1FE8[0]);
    lbl_804D8B60 = 3;
    lbl_804D8B56 = 0;
    fn_80073DF8((u8 *)cfg + 8);
    if (cfg->mFlags & 4) {
        dev.m00 = -1;
        dev.m04 = 1;
        var_r30 = 1;
        dev.mMtu = 0x5AE;
        dev.m0E = 1;
    } else {
        dev.m00 = 0xA0000;
        dev.m04 = cfg->mA0;
        dev.mMtu = cfg->m9A;
        dev.m0E = cfg->mA2;
        var_r30 = cfg->mA4;
    }
    dev.mType = cfg->m98;
    dev.m08 = cfg->m9C;
    dev.m10 = cfg->m0C;
    dev.m14 = cfg->m10;
    if (fn_8007E634(&dev) != 0) {
        lbl_804D8B58 = 5;
        lbl_804D8B60 = 8;
        if (cfg->mReport != NULL) {
            fn_80074188(lbl_804A1FE8[0]);
            cfg->mReport(lbl_804D8B58, 0);
            fn_800741A8(lbl_804A1FE8[0]);
        }
        return 0;
    }
    if ((cfg->m02 == 6) || (cfg->m02 == 0)) {
        fn_8007E318(0, (u8 *)cfg + 0xC0, (u8 *)cfg + 0xC8);
    }
    fn_8007E3EC(var_r30, cfg->mA8, cfg->mAC, cfg->mB0, cfg->mB4, cfg->mB8, cfg->mBC);
    lbl_804D8B78 = 0;
    for (;;) {
        if (fn_8007AFE8((u8 *)cfg + 0xDC) != 0) {
            lbl_804D8B58 = 5;
            lbl_804D8B60 = 8;
            if (cfg->mReport != NULL) {
                fn_80074188(lbl_804A1FE8[0]);
                cfg->mReport(lbl_804D8B58, 0);
                fn_800741A8(lbl_804A1FE8[0]);
            }
            return 0;
        }
        switch ((s16)cfg->m98 & 0x7F) {
        case 0:
            ret = fn_8007E5A4(cfg->m0C, cfg->m10);
            if (ret == -0x12) {
                continue;
            }
            if (ret != 0) {
            if (cfg->mReport != NULL) {
                fn_80074188(lbl_804A1FE8[0]);
                cfg->mReport(lbl_804D8B58, 0);
                fn_800741A8(lbl_804A1FE8[0]);
            }
            return 0;
        }
            break;
        case 2:
            ret = fn_8007E528(cfg->m0C, cfg->m10);
            if (ret == -0x12) {
                continue;
            }
            if (ret != 0) {
            if (cfg->mReport != NULL) {
                fn_80074188(lbl_804A1FE8[0]);
                cfg->mReport(lbl_804D8B58, 0);
                fn_800741A8(lbl_804A1FE8[0]);
            }
            return 0;
        }
            break;
        case 4:
            p = cfg->m10C;
            q = p + 0x34;
            if (*(u16 *)(p + 0x58) == 0xC023) {
                ret = fn_8007E5A4(cfg->m0C, cfg->m10);
                if (ret == -0x12) {
                    continue;
                }
                if (ret != 0) {
            if (cfg->mReport != NULL) {
                fn_80074188(lbl_804A1FE8[0]);
                cfg->mReport(lbl_804D8B58, 0);
                fn_800741A8(lbl_804A1FE8[0]);
            }
            return 0;
        }
            } else if (*(u16 *)(q + 0x24) == 0xC223) {
                ret = fn_8007E528(cfg->m0C, cfg->m10);
                if (ret == -0x12) {
                    continue;
                }
                if (ret != 0) {
            if (cfg->mReport != NULL) {
                fn_80074188(lbl_804A1FE8[0]);
                cfg->mReport(lbl_804D8B58, 0);
                fn_800741A8(lbl_804A1FE8[0]);
            }
            return 0;
        }
            }
            break;
        }
        break;
    }
    if (fn_8007E288() != 0) {
        lbl_804D8B58 = 7;
        lbl_804D8B60 = 8;
        if (cfg->mReport != NULL) {
            fn_80074188(lbl_804A1FE8[0]);
            cfg->mReport(lbl_804D8B58, 0);
            fn_800741A8(lbl_804A1FE8[0]);
        }
        return 0;
    }
    lbl_804D8B60 = 4;
    if (cfg->mReport != NULL) {
        fn_80074188(lbl_804A1FE8[0]);
        cfg->mReport(0, lbl_804D8CF0);
        fn_800741A8(lbl_804A1FE8[0]);
    }
    return 0;
}

void fn_80076B98(void) {
    fn_80071F98(lbl_804A0AB8);
}

s32 fn_80076BC0(void) {
    fn_80071F9C(lbl_804A0AB8);
    return 0;
}

/* The start of a PPP FSM (an LCP, PAP or IPCP state). */
typedef struct PppFsmHead {
    u8 mState;
    u8 unk1[7];
    s16 mFailed;   /* 0x8 */
    u8 unkA[2];
    u8 *mPeer;     /* 0xC */
} PppFsmHead;

/* Brings up CHAP when the flags ask for it (sending the challenge) and
 * waits for it to open, polling the link with the lock let go. */
s32 fn_80076BEC(PppFsmHead *fsm) {
    u8 *peer = fsm->mPeer;

    if (lbl_804D8B68 & 2) {
        fn_80079380((s32)fsm);
        fn_8007922C((u8 *)fsm, 1, 0, fn_800779F4((u8 *)fsm));
    }
    fsm->mFailed = 0;
    while (fsm->mState != 5) {
        if (fn_8007614C() != 0 || fsm->mFailed != 0 || *peer == 4) {
            fsm->mFailed = 0;
            if (lbl_804D8B56 != 0) {
                lbl_804D8B58 = 6;
            } else {
                lbl_804D8B58 = 5;
            }
            lbl_804D8B60 = 8;
            return -0x11;
        }
        if (lbl_804A0820[4] != 5) {
            return -0x12;
        }
        fn_80074188(lbl_804A1FE8[0]);
        fn_800743CC(0x64);
        fn_8007FB00();
        fn_800741A8(lbl_804A1FE8[0]);
    }
    fsm->mFailed = 0;
    return 0;
}

void fn_80076D20(u8 *arg0) {
    u8 *g;
    u8 *fsm;
    u8 *timer;

    g = lbl_804A0968;
    fsm = arg0 + 0xA0;
    if (FIELD(arg0, u32 *, 0xD0) != 0) {
        return;
    }
    ((PppFsmDef *)(g + 0x114))->mName = (void *)lbl_804D9F18;
    *(u16 *)&((PppFsmDef *)(g + 0x114))->mProto = 0xC223;
    ((PppFsmDef *)(g + 0x114))->mMaxCode = 0x70;
    ((PppFsmDef *)(g + 0x114))->m8 = 3;
    ((PppFsmDef *)(g + 0x114))->mB = 0;
    ((PppFsmDef *)(g + 0x114))->m9 = g[0x18C];
    ((PppFsmDef *)(g + 0x114))->mA = g[0x18D];
    ((PppFsmDef *)(g + 0x114))->mTimeout = *(u16 *)(g + 0x18E) * 1000;
    ((PppFsmDef *)(g + 0x114))->mFuncs[0] = (void *)fn_800793AC;
    ((PppFsmDef *)(g + 0x114))->mFuncs[1] = (void *)fn_800793AC;
    ((PppFsmDef *)(g + 0x114))->mFuncs[2] = (void *)fn_800793AC;
    ((PppFsmDef *)(g + 0x114))->mFuncs[3] = (void *)fn_800793AC;
    ((PppFsmDef *)(g + 0x114))->mFuncs[4] = (void *)fn_800793AC;
    ((PppFsmDef *)(g + 0x114))->mFuncs[5] = (void *)fn_800793AC;
    ((PppFsmDef *)(g + 0x114))->mFuncs[6] = (void *)fn_800779F4;
    ((PppFsmDef *)(g + 0x114))->mFuncs[7] = (void *)fn_800793A4;
    ((PppFsmDef *)(g + 0x114))->mFuncs[8] = (void *)fn_800793A4;
    ((PppFsmDef *)(g + 0x114))->mFuncs[9] = (void *)fn_800793A4;
    ((PppFsmDef *)(g + 0x114))->mFuncs[10] = (void *)fn_800793A4;
    timer = fsm + 0x10;
    FIELD(fsm, u8 **, 0xC) = arg0;
    FIELD(fsm, PppFsmDef **, 0x2C) = (PppFsmDef *)(g + 0x114);
    FIELD(fsm, u8 **, 0x30) = g + 0x100;
    fsm[4] = FIELD(fsm, PppFsmDef **, 0x2C)->m9;
    fsm[7] = FIELD(fsm, PppFsmDef **, 0x2C)->mA;
    fsm[5] = FIELD(fsm, PppFsmDef **, 0x2C)->mB;
    fsm[0] = 0;
    fsm[3] = fsm[4];
    fsm[6] = fsm[7];
    FIELD(fsm, void **, 0x20) = (void *)fn_800771D8;
    FIELD(fsm, u8 **, 0x24) = fsm;
    fn_8007FBCC(timer, FIELD(fsm, PppFsmDef **, 0x2C)->mTimeout);
}

s32 fn_80076E60(u8 *arg0) {
    FIELD(arg0, s8 *, 0xA0) = 2;
    FIELD(arg0, u8 *, 0xA2) |= 0x20;
    FIELD(arg0, u8 *, 2) |= 0x20;
    return 0;
}

s32 fn_80076E88(u8 *arg0) {
    u8 *p = arg0 + 0xA0;

    p[0] = 1;
    arg0[0xA2] |= 0x10;
    arg0[2] |= 0x10;
    p[3] = p[4];
    return 0;
}

void fn_80076EBC(u8 *arg0, s32 arg1) {
    s16 sp12;
    u8 sp10;
    s32 spC;
    s16 var_r5;
    s16 var_r5_2;
    u8 temp_r0;
    u8 temp_r0_2;
    u8 temp_r0_3;
    u8 *temp_r30;
    u8 *temp_r30_2;
    u8 *temp_r30_3;
    u8 *temp_r30_4;

    spC = arg1;
    if (fn_8007941C((u8 *)((u8*)&sp10), (s32)((u8*)&spC)) != -1) {
        sp12 -= 4;
        fn_8007C760(&spC, (u16) sp12);
        switch ((s32) sp10) {                       /* irregular */
        case 1:
            fn_800776C0((u8 *)(arg0), (u8 *)((u8*)&sp10), (u8 *)(spC));
            return;
        case 2:
            if (fn_800772D0((u8 *)(arg0), (u8 *)((u8*)&sp10), (u8 *)(spC)) == 0) {
                if (lbl_804D8B68 & 2) {
                    temp_r30 = FIELD(arg0, u8 **, 0xC);
                    fn_8007FC38(arg0 + 0x10);
                    temp_r0 = FIELD(arg0, u8 *, 2) & 0xFFFFFFEF;
                    FIELD(arg0, u8 *, 2) = temp_r0;
                    if (!(temp_r0 & 0x10)) {
                        FIELD(arg0, s8 *, 0) = 5;
                    }
                    FIELD(temp_r30, u8 *, 2) &= 0xFFFFFFEF;
                    FIELD(temp_r30, u8 *, 2) &= 0xFFFFFFDF;
                    fn_8007B5D8(temp_r30);
                    return;
                }
                temp_r30_2 = FIELD(arg0, u8 **, 0xC);
                fn_8007FC38(arg0 + 0x10);
                temp_r0_2 = FIELD(arg0, u8 *, 2) & 0xFFFFFFDF;
                FIELD(arg0, u8 *, 2) = temp_r0_2;
                if (!(temp_r0_2 & 0x10)) {
                    FIELD(arg0, s8 *, 0) = 5;
                }
                FIELD(temp_r30_2, u8 *, 2) &= 0xFFFFFFDF;
                fn_8007B5D8(temp_r30_2);
                return;
            }
            break;
        case 3:
            if ((var_r5 = FIELD(lbl_804A0968, s16 *, 0x18A)) < sp12) {

            } else {
                var_r5 = sp12;
            }
            fn_8007C570(spC, FIELD(lbl_804A0968, s32 *, 0x174), var_r5);
            fn_80072090();
            fn_8007FC38(arg0 + 0x10);
            temp_r30_3 = FIELD(arg0, u8 **, 0xC);
            fn_8007FC38(arg0 + 0x10);
            temp_r0_3 = FIELD(arg0, u8 *, 2) & 0xFFFFFFEF;
            FIELD(arg0, u8 *, 2) = temp_r0_3;
            if (!(temp_r0_3 & 0x10)) {
                FIELD(arg0, s8 *, 0) = 5;
            }
            FIELD(temp_r30_3, u8 *, 2) &= 0xFFFFFFEF;
            FIELD(temp_r30_3, u8 *, 2) &= 0xFFFFFFDF;
            fn_8007B5D8(temp_r30_3);
            return;
        case 4:
            var_r5_2 = FIELD(lbl_804A0968, s16 *, 0x18A);
            if (var_r5_2 < sp12) {

            } else {
                var_r5_2 = sp12;
            }
            fn_8007C570(spC, FIELD(lbl_804A0968, s32 *, 0x174), var_r5_2);
            fn_80072090();
            fn_8007FC38(arg0 + 0x10);
            temp_r30_4 = FIELD(arg0, u8 **, 0xC);
            fn_800782AC(temp_r30_4 + 0xA0, arg1 /* arity */);
            fn_800782AC(temp_r30_4 + 4, arg1 /* arity */);
            FIELD(arg0, s16 *, 8) = 1;
            lbl_804D8B56 = 1;
            break;
        }
    }
}

s32 fn_800770E4(u8 *arg0, u8 *arg1, u8 *arg2) {
    u8 *buf = lbl_804A0968;
    u8 *temp_r30;

    temp_r30 = FIELD(arg2, u8 **, 0x30);
    if (fn_800748E0(arg0) >= 0x80U) {
        FIELD(arg0, s8 *, 0x7F) = 0;
    }
    if (fn_800748E0(arg1) >= 0x80U) {
        FIELD(arg1, s8 *, 0x7F) = 0;
    }
    fn_800748C0(buf, arg0);
    fn_800748C0(buf + 0x80, arg1);
    FIELD(temp_r30, u8 **, 0) = buf;
    FIELD(temp_r30, u8 **, 4) = buf + 0x80;
    return 0;
}

void fn_80077188(u8 *arg0) {
    if ((u32) FIELD(arg0, u32 *, 0x30) != 0U) {
        FIELD(arg0, s8 *, 2) = 0;
        fn_8007FC38(arg0 + 0x10);
        FIELD(arg0, s8 *, 0) = 0;
    }
}

void fn_800771D8(u8 *arg0) {
    s32 temp_r30_2;
    s32 temp_r30_3;
    u8 *temp_r30;

    temp_r30 = FIELD(arg0, u8 **, 0x30);
    if ((s16) FIELD(temp_r30, s16 *, 0xC) != 0) {
        if ((u8) FIELD(arg0, u8 *, 3) != 0) {
            FIELD(temp_r30, void **, 8) = (void *)lbl_800F53E0;
            fn_800791B8(arg0);
            return;
        }
        FIELD(temp_r30, void **, 8) = (void *)lbl_800F53F0;
        temp_r30_2 = FIELD(arg0, s32 *, 0xC);
        fn_800782AC((u8 *)(temp_r30_2 + 0xA0), 0);
        fn_800782AC((u8 *)(temp_r30_2 + 4), 0);
        FIELD(arg0, s16 *, 8) = 1;
        return;
    }
    if ((u8) FIELD(arg0, u8 *, 3) != 0) {
        fn_8007922C((u8 *)(arg0), (u8)(2), (u8)(FIELD(temp_r30, u8 *, 0xE)), (u8 *)(fn_8007C5D4(FIELD(lbl_804A0AB8, s32 *, 0x1C), FIELD(temp_r30, u16 *, 0x10))));
        fn_8007FC5C(arg0 + 0x10);
        FIELD(arg0, u8 *, 3) -= 1;
        return;
    }
    temp_r30_3 = FIELD(arg0, s32 *, 0xC);
    fn_800782AC((u8 *)(temp_r30_3 + 0xA0), 0);
    fn_800782AC((u8 *)(temp_r30_3 + 4), 0);
    FIELD(arg0, s16 *, 8) = 1;
}

s32 fn_800772D0(u8 *arg0, u8 *arg1, u8 *arg2) {
    s32 sp14;
    u8 *sp10;
    s32 *var_r23_2;
    s16 temp_r28;
    s16 var_r0;
    s16 var_r22_3;
    s16 var_r3_2;
    s32 var_r21_2;
    s32 var_r22;
    s32 var_r23;
    s32 var_r3;
    s32 var_r3_3;
    s32 var_r4;
    s32 var_r4_2;
    u8 *temp_r3;
    u8 *temp_r3_2;
    u8 *var_r21;
    u8 *var_r22_2;
    u8 *var_r25;
    u8 *var_r26;
    u8 var_r0_2;
    u8 var_r0_3;
    u8 var_r22_4;
    u8 *temp_r27;

    var_r26 = NULL;
    var_r25 = NULL;
    var_r23_2 = NULL;
    sp10 = arg2;
    temp_r27 = FIELD(arg0, u8 **, 0x30);
    if ((u8) FIELD(arg1, u8 *, 1) != (u8) FIELD(arg0, u8 *, 1)) {
        return -1;
    }
    temp_r28 = FIELD(arg1, s16 *, 2);
    if (fn_8007C680(&sp10, &lbl_804D8B70, 1) != 1) {
        var_r0 = -1;
    } else {
        var_r0 = (s16) lbl_804D8B70;
    }
    if (var_r0 != -1) {
        var_r25 = FIELD(lbl_804A0968, u8 **, 0x160);
        var_r22 = 0;
        var_r21 = var_r25;
loop_19:
        if (var_r22 < var_r0) {
            var_r4 = 0;
            var_r3 = 0;
            if ((&sp10 != NULL) && (sp10 != NULL)) {
                var_r3 = 1;
            }
            if ((var_r3 != 0) && ((u16) FIELD(sp10, u16 *, 4) > 1U)) {
                var_r4 = 1;
            }
            if (var_r4 != 0) {
                FIELD(sp10, u16 *, 4) -= 1;
                temp_r3 = FIELD(sp10, u8 **, 0);
                FIELD(sp10, u8 **, 0) = (u8 *) (temp_r3 + 1);
                var_r0_2 = *temp_r3;
            } else if (fn_8007C680(&sp10, &lbl_804D8B70, 1) != 1) {
                var_r0_2 = -1U;
            } else {
                var_r0_2 = (u8) (s16) lbl_804D8B70;
            }
            *var_r21 = var_r0_2;
            var_r21 += 1;
            var_r22 += 1;
            goto loop_19;
        }
    }
    var_r3_2 = (temp_r28 - var_r0) - 1;
    if (var_r3_2 < 0) {
        var_r3_2 = 0;
    }
    if (var_r3_2 >= 0x80) {
        var_r3_2 = 0x7F;
    }
    if (var_r3_2 != 0) {
        var_r26 = FIELD(lbl_804A0968, u8 **, 0x154);
        var_r21_2 = 0;
        var_r22_2 = var_r26;
loop_38:
        if (var_r21_2 < var_r3_2) {
            var_r4_2 = 0;
            var_r3_3 = 0;
            if ((&sp10 != NULL) && (sp10 != NULL)) {
                var_r3_3 = 1;
            }
            if ((var_r3_3 != 0) && ((u16) FIELD(sp10, u16 *, 4) > 1U)) {
                var_r4_2 = 1;
            }
            if (var_r4_2 != 0) {
                FIELD(sp10, u16 *, 4) -= 1;
                temp_r3_2 = FIELD(sp10, u8 **, 0);
                FIELD(sp10, u8 **, 0) = (u8 *) (temp_r3_2 + 1);
                var_r0_3 = *temp_r3_2;
            } else if (fn_8007C680(&sp10, &lbl_804D8B70, 1) != 1) {
                var_r0_3 = -1U;
            } else {
                var_r0_3 = (u8) (s16) lbl_804D8B70;
            }
            *var_r22_2 = var_r0_3;
            var_r22_2 += 1;
            var_r21_2 += 1;
            goto loop_38;
        }
        *var_r22_2 = 0;
    }
    if (lbl_804D8B68 & 2) {
        var_r23_2 = fn_80071F2C(var_r26);
        if (var_r23_2 == NULL) {
            fn_800748C0(FIELD(lbl_804A0968, s32 **, 0x170), lbl_804D9F20);
            fn_8007922C((u8 *)(arg0), (u8)(4U), (u8)(FIELD(arg1, u8 *, 1)), (u8 *)(fn_8007C5D4(FIELD(lbl_804A0968, s32 **, 0x170), fn_800748E0(FIELD(lbl_804A0968, s32 **, 0x170)))));
            return -1;
        }
    }
    *FIELD(lbl_804A0968, u8 **, 0x168) = FIELD(arg1, u8 *, 1);
    if (lbl_804D8B68 & 2) {
        fn_800748C0(FIELD(lbl_804A0968, u8 **, 0x168) + 1, var_r23_2);
    } else {
        fn_800748C0(FIELD(lbl_804A0968, u8 **, 0x168) + 1, FIELD(temp_r27, s32 **, 4));
    }
    if (lbl_804D8B68 & 2) {
        var_r22_3 = fn_800748E0(var_r23_2);
    } else {
        var_r22_3 = fn_800748E0(FIELD(temp_r27, s32 **, 4));
    }
    fn_8007CA5C(&sp14);
    fn_8007C96C(&sp14, FIELD(lbl_804A0968, u8 **, 0x168), var_r22_3 + 1);
    fn_8007C96C(&sp14, FIELD(lbl_804A0968, s32 *, 0x158) + 1, lbl_804D8B72);
    fn_8007C7E0(FIELD(lbl_804A0968, s32 **, 0x170), &sp14);
    if (fn_80074920(FIELD(lbl_804A0968, s32 **, 0x170), var_r25, 0x10) == 0) {
        fn_800748C0(FIELD(lbl_804A0968, s32 **, 0x170), lbl_800F5408);
        var_r22_4 = 3;
        var_r23 = 0;
    } else if (lbl_804D8B68 & 2) {
        fn_800748C0(FIELD(lbl_804A0968, s32 **, 0x170), lbl_804D9F20);
        var_r22_4 = 4;
        var_r23 = -1;
    } else {
        fn_800748C0(FIELD(lbl_804A0968, s32 **, 0x170), lbl_800F5408);
        var_r22_4 = 3;
        var_r23 = 0;
    }
    fn_8007922C((u8 *)(arg0), (u8)(var_r22_4), (u8)(FIELD(arg1, u8 *, 1)), (u8 *)(fn_8007C5D4(FIELD(lbl_804A0968, s32 **, 0x170), fn_800748E0(FIELD(lbl_804A0968, s32 **, 0x170)))));
    return var_r23;
}

void fn_800776C0(u8 *arg0, u8 *arg1, u8 *arg2) {
    s32 sp14;
    u8 *sp10;
    s16 temp_r30;
    s16 var_r0;
    s32 temp_r23;
    s32 temp_r30_2;
    s32 var_r24_2;
    s32 var_r25;
    s32 var_r3;
    s32 var_r3_2;
    s32 var_r4;
    s32 var_r4_2;
    u16 temp_r22;
    u16 temp_r22_2;
    u16 var_r0_3;
    u8 *temp_r3;
    u8 *temp_r3_2;
    u8 *var_r24;
    u8 *var_r25_2;
    u8 *var_r27;
    u8 temp_r3_3;
    u8 var_r0_2;
    u8 var_r0_4;
    u8 *temp_r28;

    var_r27 = NULL;
    sp10 = arg2;
    temp_r30 = FIELD(arg1, s16 *, 2);
    temp_r28 = FIELD(arg0, u8 **, 0x30);
    if (fn_8007C680(&sp10, &lbl_804D8B70, 1) != 1) {
        var_r0 = -1;
    } else {
        var_r0 = (s16) lbl_804D8B70;
    }
    if (var_r0 != -1) {
        var_r27 = FIELD(lbl_804A0968, u8 **, 0x15C);
        var_r25 = 0;
        var_r24 = var_r27;
loop_17:
        if (var_r25 < var_r0) {
            var_r4 = 0;
            var_r3 = 0;
            if ((&sp10 != NULL) && (sp10 != NULL)) {
                var_r3 = 1;
            }
            if ((var_r3 != 0) && ((u16) FIELD(sp10, u16 *, 4) > 1U)) {
                var_r4 = 1;
            }
            if (var_r4 != 0) {
                FIELD(sp10, u16 *, 4) -= 1;
                temp_r3 = FIELD(sp10, u8 **, 0);
                FIELD(sp10, u8 **, 0) = (u8 *) (temp_r3 + 1);
                var_r0_2 = *temp_r3;
            } else if (fn_8007C680(&sp10, &lbl_804D8B70, 1) != 1) {
                var_r0_2 = -1U;
            } else {
                var_r0_2 = (u8) (s16) lbl_804D8B70;
            }
            *var_r24 = var_r0_2;
            var_r24 += 1;
            var_r25 += 1;
            goto loop_17;
        }
    }
    var_r0_3 = (temp_r30 - var_r0) - 1;
    if (var_r0_3 >= 0x80U) {
        var_r0_3 = 0x7F;
    }
    if (var_r0_3 != 0) {
        var_r25_2 = FIELD(lbl_804A0968, u8 **, 0x150);
        var_r24_2 = 0;
loop_34:
        if (var_r24_2 < (s32) var_r0_3) {
            var_r4_2 = 0;
            var_r3_2 = 0;
            if ((&sp10 != NULL) && (sp10 != NULL)) {
                var_r3_2 = 1;
            }
            if ((var_r3_2 != 0) && ((u16) FIELD(sp10, u16 *, 4) > 1U)) {
                var_r4_2 = 1;
            }
            if (var_r4_2 != 0) {
                FIELD(sp10, u16 *, 4) -= 1;
                temp_r3_2 = FIELD(sp10, u8 **, 0);
                FIELD(sp10, u8 **, 0) = (u8 *) (temp_r3_2 + 1);
                var_r0_4 = *temp_r3_2;
            } else if (fn_8007C680(&sp10, &lbl_804D8B70, 1) != 1) {
                var_r0_4 = -1U;
            } else {
                var_r0_4 = (u8) (s16) lbl_804D8B70;
            }
            *var_r25_2 = var_r0_4;
            var_r25_2 += 1;
            var_r24_2 += 1;
            goto loop_34;
        }
        *var_r25_2 = 0;
    }
    *FIELD(lbl_804A0968, u8 **, 0x164) = FIELD(arg1, u8 *, 1);
    fn_800748C0(FIELD(lbl_804A0968, u8 **, 0x164) + 1, FIELD(temp_r28, u8 **, 4));
    temp_r22 = fn_800748E0(FIELD(temp_r28, u8 **, 4));
    temp_r30_2 = temp_r22 + 1;
    temp_r22_2 = fn_800748E0(FIELD(temp_r28, u8 **, 0));
    fn_80074960(FIELD(lbl_804A0968, u8 **, 0x164) + temp_r30_2, var_r27, var_r0);
    fn_80074940(FIELD(lbl_804A0968, s8 **, 0x16C), 0, FIELD(lbl_804A0968, s16 *, 0x186));
    *FIELD(lbl_804A0968, s8 **, 0x16C) = 0x10;
    fn_8007CA5C(&sp14, FIELD(lbl_804A0968, s8 **, 0x16C));
    fn_8007C96C(&sp14, FIELD(lbl_804A0968, u8 **, 0x164), temp_r30_2 + var_r0);
    fn_8007C7E0(FIELD(lbl_804A0968, s8 **, 0x16C) + 1, &sp14);
    fn_80074960(FIELD(lbl_804A0968, s8 **, 0x16C) + 0x11, FIELD(temp_r28, u8 **, 0), (s16) temp_r22_2);
    FIELD(temp_r28, u8 *, 0xE) = (u8) FIELD(arg1, u8 *, 1);
    FIELD(temp_r28, u16 *, 0x10) = (u16) (temp_r22_2 + 0x11);
    fn_8007922C((u8 *)(arg0), (u8)(2), (u8)(FIELD(temp_r28, u8 *, 0xE)), (u8 *)(fn_8007C5D4(FIELD(lbl_804A0968, s8 **, 0x16C), FIELD(temp_r28, u16 *, 0x10))));
    fn_8007FC5C(arg0 + 0x10);
    FIELD(arg0, u8 *, 3) -= 1;
    temp_r3_3 = FIELD(arg0, u8 *, 6);
    if (temp_r3_3 != 0) {
        FIELD(arg0, u8 *, 6) = (u8) (temp_r3_3 - 1);
        return;
    }
    temp_r23 = FIELD(arg0, s32 *, 0xC);
    fn_800782AC((u8 *)(temp_r23 + 0xA0), 0);
    fn_800782AC((u8 *)(temp_r23 + 4), 0);
}

static inline u16 PppStrSize(void* s) {
    return (u16)fn_800748E0(s) + 1;
}

u8 *fn_800779F4(u8 *arg0) {
    s32 sp14;
    struct {
        s32 a;
        u16 b;
        u8 c;
    } name;
    s16 i;
    u8 *p;
    struct {
        u8 *mData;
        u16 mLen;
    } *pkt;
    u8 *cfg;
    s16 n;

    cfg = FIELD(arg0, u8 **, 0x30);
    name.a = lbl_804D9F10;
    name.b = lbl_804D9F14;
    name.c = lbl_804D9F16;
    if (FIELD(cfg, u32 *, 0) == 0 || FIELD(cfg, u32 *, 4) == 0) {
        return NULL;
    }
    pkt = fn_8007C79C(0);
    if (pkt == NULL) {
        return NULL;
    }
    p = pkt->mData;
    fn_80073E4C(&sp14);
    lbl_804D8B72 = (sp14 & 0x1F) + 0x10;
    *p++ = lbl_804D8B72;
    fn_80073E4C(&sp14);
    for (i = 0; i < lbl_804D8B72; i++) {
        *p++ = sp14;
    }
    fn_800748C0(p, &name);
    pkt->mLen = lbl_804D8B72 + PppStrSize(&name) + pkt->mLen;
    n = pkt->mLen;
    if (n > FIELD(lbl_804A0AB8, s16 *, 0x2C)) {
        n = FIELD(lbl_804A0AB8, s16 *, 0x2C);
    }
    fn_80074960((void*)FIELD(lbl_804A0AB8, s32 *, 8), (const void*)pkt->mData, (u32)n);
    return (u8*)pkt;
}

s32 fn_80077B3C(u8 *arg0) {
    FIELD(arg0, u8 *, 2) &= 0xFFFFFFBF;
    FIELD(arg0, u8 *, 2) |= 0x80;
    if ((u8) FIELD(arg0, u8 *, 0) < 1U) {
        FIELD(arg0, u8 *, 0) = 1U;
    }
    return 0;
}

void fn_80077B70(void) {
    u8 *st = lbl_804A0AF8;

    fn_8008499C(FIELD(st, s16 *, 0));
    FIELD(st, s16 *, 0) = -1;
    FIELD(st, s16 *, 0x16) = 0;
    fn_80072270(st);
}

s16 fn_80077BBC(void) {
    u8 *p;
    s16 id;
    s16 i;
    s16 *used;
    void *ops[11];

    p = lbl_804A0AF8;
    if (fn_80072338() != 0) {
        return -9;
    }
    fn_8007227C(lbl_804A0AF8);
    ops[0] = (void *)fn_8007816C;
    ops[1] = (void *)fn_80078104;
    ops[2] = (void *)fn_800780C0;
    ops[3] = (void *)fn_80078040;
    ops[4] = (void *)fn_80078008;
    ops[5] = (void *)fn_80077FB8;
    ops[6] = (void *)fn_80077F94;
    ops[7] = (void *)fn_80077F70;
    ops[8] = (void *)fn_80077EE4;
    ops[9] = (void *)fn_80077DF0;
    ops[10] = (void *)fn_80077CFC;
    id = fn_80084A24(ops, 2);
    if (id < 0) {
        fn_80072330(0);
        return id;
    }
    *(s16 *)(p + 0) = id;
    *(s16 *)(p + 2) = 0;
    *(s16 *)(p + 4) = 0;
    *(s16 *)(p + 6) = 0;
    *(s16 *)(p + 8) = 0;
    used = *(s16 **)(p + 0xC);
    for (i = 0; i < *(s16 *)(p + 0x16); i++, used++) {
        *used = 0;
    }
    return id;
}

s32 fn_80077CFC(s16 arg0, s32 arg1, s32 arg2, s32 arg3) {
    s16 temp_r3;
    u8 *temp_r31;

    if ((arg0 != 0) && (arg0 != 1)) {
        return -0x112;
    }
    temp_r31 = FIELD(lbl_804A0C90, u8 **, 0x14);
    temp_r3 = fn_8008489C(arg3);
    if ((s16) FIELD(lbl_804A0AF8, s16 *, 0x14) < temp_r3) {
        return -0x112;
    }
    fn_800741A8(lbl_804A1FE8[0]);
    if ((s16) lbl_804D8B60 == 4) {
        u8 *buf = FIELD(lbl_804A0C90, u8 **, 0x14);
        FIELD(temp_r31, s32 *, 0) = (s32) (buf + ((FIELD(lbl_804A0C90, s32 *, 0) + 0x83) & 0xFFFFFFFC));
        FIELD(temp_r31, s16 *, 4) = temp_r3;
        fn_800848F0(FIELD(temp_r31, s32 *, 0), arg3, buf);
        fn_80080C5C(temp_r31, FIELD((lbl_804A0AF8 + (arg0 * 4)), s16 *, 4));
    }
    fn_80074188(lbl_804A1FE8[0]);
    return 0;
}

s32 fn_80077DF0(s16 arg0, s32 arg1, s32 arg2) {
    s32 unused0; /* frame filler */
    s16 temp_r3;
    u8 *temp_r31;

    if ((arg0 != 0) && (arg0 != 1)) {
        return -0x112;
    }
    temp_r31 = FIELD(lbl_804A0C90, u8 **, 0x14);
    temp_r3 = fn_8008489C(arg2);
    if ((s16) FIELD(lbl_804A0AF8, s16 *, 0x14) < temp_r3) {
        return -0x112;
    }
    fn_800741A8(lbl_804A1FE8[0]);
    if ((s16) lbl_804D8B60 == 4) {
        u8 *buf = FIELD(lbl_804A0C90, u8 **, 0x14);
        FIELD(temp_r31, s32 *, 0) = (s32) (buf + ((FIELD(lbl_804A0C90, s32 *, 0) + 0x83) & 0xFFFFFFFC));
        FIELD(temp_r31, s16 *, 4) = temp_r3;
        fn_800848F0(FIELD(temp_r31, s32 *, 0), arg2, buf);
        fn_80080C5C(temp_r31, FIELD((lbl_804A0AF8 + (arg0 * 4)), s16 *, 4));
    }
    fn_80074188(lbl_804A1FE8[0]);
    return 0;
}

s32 fn_80077EE4(s16 kind, u32 addr) {
    s16 i;
    s16 *used;
    PppBufPool *pool = (PppBufPool *)lbl_804A0AF8;
    u32 a;

    if (kind != 0 && kind != 1) {
        return -0x112;
    }
    used = pool->mUsed;
    i = 0;
    a = pool->mBase;
    for (; i < pool->mCount; a += pool->mSize, i++, used++) {
        if (*used != 0 && a <= addr && addr < a + pool->mSize) {
            *used = 0;
            return 0;
        }
    }
    return -0x112;
}

s32 fn_80077F70(s16 arg0) {
    if ((arg0 != 0) && (arg0 != 1)) {
        return -0x112;
    }
    return 0;
}

s32 fn_80077F94(s16 arg0) {
    if ((arg0 != 0) && (arg0 != 1)) {
        return -0x112;
    }
    return 0;
}

s32 fn_80077FB8(s16 arg0) {
    if ((arg0 != 0) && (arg0 != 1)) {
        return -0x112;
    }
    if ((s16) lbl_804D8B50 != 0) {
        fn_800A2AF8(0);
    }
    return 0;
}

s32 fn_80078008(s16 arg0) {
    if ((arg0 != 0) && (arg0 != 1)) {
        return -0x112;
    }
    if ((s16) lbl_804D8B50 != 0) {
        return 6;
    }
    return 0;
}

#define PPP_MIN(a, b) ((a) < (b) ? (a) : (b))
#define PPP_MAX(a, b) ((a) > (b) ? (a) : (b))

/* The MRU to offer: the interface's, capped at 1454 (PPPoE) or 1500,
   and never under 576. */
s16 fn_80078040(s16 arg0) {
    s16 mru;

    if ((arg0 != 0) && (arg0 != 1)) {
        return -0x112;
    }
    mru = FIELD(FIELD(lbl_804A0820, u8 **, 0x34), s16 *, 0x52);
    mru = (s16)lbl_804D8B50 != 0 ? (s16)PPP_MIN(mru, 0x5AE) : (s16)PPP_MIN(mru, 0x5DC);
    return PPP_MAX(mru, 0x240);
}

s32 fn_800780C0(s16 arg0) {
    u8 *temp_r4;

    if ((arg0 != 0) && (arg0 != 1)) {
        return -0x112;
    }
    temp_r4 = lbl_804A0AF8;
    temp_r4 += arg0 * 4;
    FIELD(temp_r4, s16 *, 2) = 0;
    FIELD(temp_r4, s16 *, 4) = 0;
    return 0;
}

s16 fn_80078104(s16 id, s16 val) {
    u8 *p = lbl_804A0AF8;
    s16 slot;

    if (id != *(s16 *)p) {
        return -0x112;
    }
    if (*(s16 *)(p + 2) == 0) {
        slot = 0;
    } else if (*(s16 *)(p + 6) == 0) {
        slot = 1;
    } else {
        return -0x112;
    }
    *(s16 *)(p + slot * 4 + 2) = 1;
    *(s16 *)(p + slot * 4 + 4) = val;
    return slot;
}

/* Gives the addresses IPCP agreed on (ours, then the peer's), as bytes in
 * network order; only while IPCP is open on the session. */
s32 fn_8007816C(s16 id, u8 *out) {
    u8 *fsm;
    u8 *o;
    u32 mine;
    u32 his;

    if (id != *(s16 *)lbl_804A0AF8) {
        return -0x112;
    }
    fsm = lbl_804A0820 + 0xD4;
    o = FIELD(fsm, u8 **, 0x30);
    if (fsm[0] != 5) {
        return -0x112;
    }
    mine = FIELD(o, u32 *, 8);
    his = FIELD(o, u32 *, 0xC);
    *out++ = mine >> 24;
    out[0] = mine >> 16;
    out[1] = mine >> 8;
    out[2] = mine;
    out[3] = his >> 24;
    out[4] = his >> 16;
    out[5] = his >> 8;
    out[6] = his;
    return 0;
}

#pragma push
#pragma optimization_level 1
void fn_800781F4(u8 *arg0) {
    s8 var_r0;
    u8 *temp_r31;
    u8 *temp_r4;

    temp_r31 = arg0 + 0x10;
    FIELD(arg0, u8 *, 4) = (u8) FIELD(FIELD(arg0, u8 **, 0x2C), u8 *, 9);
    FIELD(arg0, u8 *, 7) = (u8) FIELD(FIELD(arg0, u8 **, 0x2C), u8 *, 0xA);
    FIELD(arg0, u8 *, 5) = (u8) FIELD(FIELD(arg0, u8 **, 0x2C), u8 *, 0xB);
    if (FIELD(arg0, u8 *, 2) & 0xC0) {
        var_r0 = 1;
    } else {
        var_r0 = 0;
    }
    FIELD(arg0, s8 *, 0) = var_r0;
    FIELD(arg0, u8 *, 3) = (u8) FIELD(arg0, u8 *, 4);
    FIELD(arg0, u8 *, 6) = (u8) FIELD(arg0, u8 *, 7);
    temp_r4 = FIELD(arg0, u8 **, 0x2C);
    FIELD(temp_r4, s32 (**)(void *, void *), 0x14)(arg0, temp_r4);
    FIELD(temp_r31, void **, 0x10) = (void *)fn_800785C8;
    FIELD(temp_r31, u8 **, 0x14) = arg0;
    fn_8007FBCC(temp_r31, FIELD(FIELD(arg0, u8 **, 0x2C), s32 *, 0xC));
}
#pragma pop

void fn_800782AC(u8 *arg0, s32 unused1) {
    u8 temp_r0;
    u8 temp_r3;
    u8 temp_r3_2;
    u8 *temp_r4;

    if ((u32) FIELD(arg0, u32 *, 0x30) != 0U) {
        temp_r0 = FIELD(arg0, u8 *, 0);
        switch ((s32) temp_r0) {                    /* irregular */
        case 5:
            temp_r4 = FIELD(arg0, u8 **, 0x2C);
            FIELD(temp_r4, s32 (**)(void *, void *), 0x20)(arg0, temp_r4);
            /* fallthrough */
        case 4:
            FIELD(arg0, u8 *, 3) = (u8) FIELD(arg0, u8 *, 5);
            temp_r3 = FIELD(arg0, u8 *, 3);
            if (temp_r3 != 0) {
                FIELD(arg0, u8 *, 3) = (u8) (temp_r3 - 1);
                fn_8007FC5C(arg0 + 0x10);
                fn_8007922C(arg0, 5, 0, 0);
            }
            FIELD(arg0, u8 *, 0) = 6U;
            return;
        default:
            FIELD(arg0, u8 *, 3) = 0U;
            FIELD(arg0, u8 *, 0) = 6U;
            return;
        case 1:
            if (lbl_804D8B68 & 2) {
                temp_r3_2 = FIELD(arg0, u8 *, 3);
                if (temp_r3_2 != 0) {
                    FIELD(arg0, u8 *, 3) = (u8) (temp_r3_2 - 1);
                    fn_8007FC5C(arg0 + 0x10);
                    fn_8007922C(arg0, 5, 0, 0);
                }
            }
            FIELD(arg0, u8 *, 0) = 0U;
            break;
        }
    } else {
    }
}

void fn_800783BC(u8 *arg0) {
    u8 temp_r0;
    u8 var_r0;
    u8 var_r0_2;
    u8 *temp_r4;
    u8 *temp_r4_2;
    u8 *temp_r4_3;

    if ((u32) FIELD(arg0, u32 *, 0x30) != 0U) {
        temp_r0 = FIELD(arg0, u8 *, 0);
        switch ((s32) temp_r0) {                    /* irregular */
        default:
            fn_8007FC38(arg0 + 0x10);
            if (FIELD(arg0, u8 *, 2) & 0xC0) {
                var_r0 = 1;
            } else {
                var_r0 = 0;
            }
            FIELD(arg0, u8 *, 0) = var_r0;
            FIELD(arg0, u8 *, 3) = (u8) FIELD(arg0, u8 *, 4);
            FIELD(arg0, u8 *, 6) = (u8) FIELD(arg0, u8 *, 7);
            temp_r4 = FIELD(arg0, u8 **, 0x2C);
            FIELD(temp_r4, s32 (**)(void *, void *), 0x14)(arg0, temp_r4);
            return;
        case 5:
            temp_r4_2 = FIELD(arg0, u8 **, 0x2C);
            FIELD(temp_r4_2, s32 (**)(void *, void *), 0x20)(arg0, temp_r4_2);
            /* fallthrough */
        case 6:
            if (FIELD(arg0, u8 *, 2) & 0xC0) {
                var_r0_2 = 1;
            } else {
                var_r0_2 = 0;
            }
            FIELD(arg0, u8 *, 0) = var_r0_2;
            FIELD(arg0, u8 *, 3) = (u8) FIELD(arg0, u8 *, 4);
            FIELD(arg0, u8 *, 6) = (u8) FIELD(arg0, u8 *, 7);
            temp_r4_3 = FIELD(arg0, u8 **, 0x2C);
            FIELD(temp_r4_3, s32 (**)(void *, void *), 0x14)(arg0, temp_r4_3);
            break;
        }
    }
}

void fn_800784B8(u8 *arg0) {
    u8 temp_r0;
    u8 temp_r3;
    u8 var_r0;
    u8 *temp_r4;
    u8 *temp_r4_2;
    u8 *temp_r4_3;

    if (((u32) FIELD(arg0, u32 *, 0x30) != 0U) && (FIELD(arg0, u8 *, 2) & 0xC0)) {
        temp_r0 = FIELD(arg0, u8 *, 0);
        if ((s32) temp_r0 != 6) {
            if (((s32) temp_r0 < 6) && ((s32) temp_r0 < 2)) {
                if ((s32) temp_r0 < 0) {
                    return;
                }
                goto block_7;
            }
        } else {
block_7:
            temp_r4 = FIELD(arg0, u8 **, 0x2C);
            FIELD(temp_r4, s32 (**)(void *, void *), 0x18)(arg0, temp_r4);
            if (FIELD(arg0, u8 *, 2) & 0xC0) {
                var_r0 = 1;
            } else {
                var_r0 = 0;
            }
            FIELD(arg0, u8 *, 0) = var_r0;
            FIELD(arg0, u8 *, 3) = (u8) FIELD(arg0, u8 *, 4);
            FIELD(arg0, u8 *, 6) = (u8) FIELD(arg0, u8 *, 7);
            temp_r4_2 = FIELD(arg0, u8 **, 0x2C);
            FIELD(temp_r4_2, s32 (**)(void *, void *), 0x14)(arg0, temp_r4_2);
            if (FIELD(arg0, u8 *, 2) & 0x80) {
                temp_r3 = FIELD(arg0, u8 *, 3);
                if (temp_r3 != 0) {
                    FIELD(arg0, u8 *, 3) = (u8) (temp_r3 - 1);
                    fn_8007FC5C(arg0 + 0x10);
                    temp_r4_3 = FIELD(arg0, u8 **, 0x2C);
                    fn_8007922C((u8 *)(arg0), (u8)(1), (u8)(0), (u8 *)(FIELD(temp_r4_3, s32 (**)(void *, void *), 0x28)(arg0, temp_r4_3)));
                }
                FIELD(arg0, u8 *, 0) = 2U;
            }
        }
    }
}

void fn_800785C8(u8 *arg0) {
    s32 temp_cr0_eq;
    s32 temp_cr0_eq_2;
    u8 temp_r0;
    u8 temp_r3;
    u8 temp_r3_2;
    u8 var_r0;
    u8 var_r0_2;
    u8 *temp_r4;
    u8 *temp_r4_2;
    u8 *temp_r4_3;
    u8 *temp_r4_4;

    temp_r0 = FIELD(arg0, u8 *, 0);
    switch ((s32) temp_r0) {                        /* irregular */
    default:
        temp_r3 = FIELD(arg0, u8 *, 3);
        temp_cr0_eq = temp_r3 == 0;
        if (temp_cr0_eq == 0) {
            if (temp_cr0_eq == 0) {
                FIELD(arg0, u8 *, 3) = (u8) (temp_r3 - 1);
                fn_8007FC5C(arg0 + 0x10);
                temp_r4 = FIELD(arg0, u8 **, 0x2C);
                fn_8007922C((u8 *)(arg0), (u8)(1), (u8)(0), (u8 *)(FIELD(temp_r4, s32 (**)(void *, void *), 0x28)(arg0, temp_r4)));
            }
            if ((u8) FIELD(arg0, u8 *, 0) == 3) {
                FIELD(arg0, u8 *, 0) = 2U;
                return;
            }
        case 5:
            return;
        }
        if (FIELD(arg0, u8 *, 2) & 0xC0) {
            var_r0 = 1;
        } else {
            var_r0 = 0;
        }
        FIELD(arg0, u8 *, 0) = var_r0;
        FIELD(arg0, u8 *, 3) = (u8) FIELD(arg0, u8 *, 4);
        FIELD(arg0, u8 *, 6) = (u8) FIELD(arg0, u8 *, 7);
        temp_r4_2 = FIELD(arg0, u8 **, 0x2C);
        FIELD(temp_r4_2, s32 (**)(void *, void *), 0x14)(arg0, temp_r4_2);
        FIELD(arg0, s16 *, 8) = 1;
        return;
    case 6:
        temp_r3_2 = FIELD(arg0, u8 *, 3);
        temp_cr0_eq_2 = temp_r3_2 == 0;
        if (temp_cr0_eq_2 == 0) {
            if (temp_cr0_eq_2 == 0) {
                FIELD(arg0, u8 *, 3) = (u8) (temp_r3_2 - 1);
                fn_8007FC5C(arg0 + 0x10);
                fn_8007922C(arg0, 5, 0, 0);
                return;
            }
        } else {
            temp_r4_3 = FIELD(arg0, u8 **, 0x2C);
            FIELD(temp_r4_3, s32 (**)(void *, void *), 0x24)(arg0, temp_r4_3);
            if (FIELD(arg0, u8 *, 2) & 0xC0) {
                var_r0_2 = 1;
            } else {
                var_r0_2 = 0;
            }
            FIELD(arg0, u8 *, 0) = var_r0_2;
            FIELD(arg0, u8 *, 3) = (u8) FIELD(arg0, u8 *, 4);
            FIELD(arg0, u8 *, 6) = (u8) FIELD(arg0, u8 *, 7);
            temp_r4_4 = FIELD(arg0, u8 **, 0x2C);
            FIELD(temp_r4_4, s32 (**)(void *, void *), 0x14)(arg0, temp_r4_4);
            FIELD(arg0, s16 *, 8) = 1;
        }
        break;
    }
}

void fn_80078758(u8 *arg0, u8 **arg1) {
    s16 sp1E;
    u8 sp1D;
    u8 sp1C;
    s32 sp1A;
    u8 sp18[0x4];
    u8 **spC;
    s16 var_r0;
    s16 var_r3;
    u8 temp_r0;
    u8 temp_r0_2;
    u8 temp_r0_3;
    u8 temp_r0_4;
    u8 temp_r0_5;
    u8 temp_r0_6;
    u8 temp_r0_7;
    u8 temp_r0_8;
    u8 temp_r3;
    u8 temp_r3_2;
    u8 temp_r3_3;
    u8 temp_r3_4;
    u8 temp_r3_5;
    u8 temp_r3_6;
    u8 temp_r3_7;
    u8 var_r0_2;
    u8 var_r0_3;
    u8 var_r0_4;
    u8 var_r0_5;
    u8 var_r0_6;
    u8 var_r0_7;
    u8 var_r0_8;
    u8 var_r0_9;
    u8 **temp_r3_8;
    u8 *temp_r3_9;
    u8 *temp_r4;
    u8 *temp_r4_10;
    u8 *temp_r4_11;
    u8 *temp_r4_12;
    u8 *temp_r4_13;
    u8 *temp_r4_14;
    u8 *temp_r4_15;
    u8 *temp_r4_16;
    u8 *temp_r4_17;
    u8 *temp_r4_18;
    u8 *temp_r4_19;
    u8 *temp_r4_20;
    u8 *temp_r4_21;
    u8 *temp_r4_22;
    u8 *temp_r4_23;
    u8 *temp_r4_24;
    u8 *temp_r4_25;
    u8 *temp_r4_26;
    u8 *temp_r4_27;
    u8 *temp_r4_28;
    u8 *temp_r4_29;
    u8 *temp_r4_2;
    u8 *temp_r4_30;
    u8 *temp_r4_3;
    u8 *temp_r4_4;
    u8 *temp_r4_5;
    u8 *temp_r4_6;
    u8 *temp_r4_7;
    u8 *temp_r4_8;
    u8 *temp_r4_9;
    u8 *temp_r6;
    u8 *temp_r6_2;
    u8 *temp_r6_3;
    u8 *temp_r6_4;
    u8 *temp_r6_5;
    u8 *temp_r6_6;

    spC = arg1;
    if (&sp1C == NULL) {
        var_r0 = -1;
    } else if (fn_8007C680(&spC, sp18, 4) < 4) {
        var_r0 = -1;
    } else {
        sp1C = (*(u8 *)sp18);
        sp1D = (*(u8 *)(sp18 + 0x1));
        sp1E = fn_8007D590(&sp1A, (*(u8 *)sp18));
        var_r0 = 0;
    }
    if (var_r0 == 0) {
        sp1E -= 4;
        fn_8007C760(&spC, (u16) sp1E);
        switch (sp1C) {                             /* switch 1 */
        case 1:                                     /* switch 1 */
            temp_r0 = FIELD(arg0, u8 *, 0);
            switch (temp_r0) {                      /* switch 2 */
            case 5:                                 /* switch 2 */
                temp_r4 = FIELD(arg0, u8 **, 0x2C);
                FIELD(temp_r4, s32 (**)(void *, void *), 0x20)(arg0, temp_r4);
                if (FIELD(arg0, u8 *, 2) & 0xC0) {
                    var_r0_2 = 1;
                } else {
                    var_r0_2 = 0;
                }
                FIELD(arg0, u8 *, 0) = var_r0_2;
                FIELD(arg0, u8 *, 3) = (u8) FIELD(arg0, u8 *, 4);
                FIELD(arg0, u8 *, 6) = (u8) FIELD(arg0, u8 *, 7);
                temp_r4_2 = FIELD(arg0, u8 **, 0x2C);
                FIELD(temp_r4_2, s32 (**)(void *, void *), 0x14)(arg0, temp_r4_2);
                /* fallthrough */
            case 1:                                 /* switch 2 */
                temp_r4_3 = FIELD(arg0, u8 **, 0x2C);
                FIELD(temp_r4_3, s32 (**)(void *, void *), 0x18)(arg0, temp_r4_3);
                temp_r3 = FIELD(arg0, u8 *, 3);
                if (temp_r3 != 0) {
                    FIELD(arg0, u8 *, 3) = (u8) (temp_r3 - 1);
                    fn_8007FC5C(arg0 + 0x10);
                    temp_r4_4 = FIELD(arg0, u8 **, 0x2C);
                    fn_8007922C((u8 *)(arg0), (u8)(1), (u8)(0U), (u8 *)(FIELD(temp_r4_4, u8 **(**)(void *, void *), 0x28)(arg0, temp_r4_4)));
                }
                /* fallthrough */
            case 2:                                 /* switch 2 */
            case 4:                                 /* switch 2 */
                temp_r6 = FIELD(arg0, u8 **, 0x2C);
                if (FIELD(temp_r6, s16 (**)(void *, u8 *, u8 **, void *), 0x2C)(arg0, &sp1C, spC, temp_r6) == 0) {
                    FIELD(arg0, u8 *, 0) = 4U;
                    return;
                }
                FIELD(arg0, u8 *, 0) = 2U;
                return;
            case 3:                                 /* switch 2 */
                temp_r6_2 = FIELD(arg0, u8 **, 0x2C);
                if (FIELD(temp_r6_2, s16 (**)(void *, u8 *, u8 **, void *), 0x2C)(arg0, &sp1C, spC, temp_r6_2) == 0) {
                    fn_8007FC38(arg0 + 0x10);
                    temp_r4_5 = FIELD(arg0, u8 **, 0x2C);
                    FIELD(temp_r4_5, s32 (**)(void *, void *), 0x1C)(arg0, temp_r4_5);
                    FIELD(arg0, u8 *, 0) = 5U;
                    lbl_804D8B78 += 1;
                    return;
                }
                fn_8007FC5C(arg0 + 0x10);
                return;
            case 0:                                 /* switch 2 */
                fn_8007922C(arg0, 6, sp1D, NULL);
                return;
            }
            break;
        case 2:                                     /* switch 1 */
            temp_r0_2 = FIELD(arg0, u8 *, 0);
            switch ((s32) temp_r0_2) {              /* switch 3; irregular */
            case 2:                                 /* switch 3 */
                temp_r6_3 = FIELD(arg0, u8 **, 0x2C);
                if (FIELD(temp_r6_3, s16 (**)(void *, u8 *, u8 **, void *), 0x30)(arg0, &sp1C, spC, temp_r6_3) == 0) {
                    FIELD(arg0, u8 *, 0) = 3U;
                    return;
                }
                break;
            case 4:                                 /* switch 3 */
                temp_r6_4 = FIELD(arg0, u8 **, 0x2C);
                if (FIELD(temp_r6_4, s16 (**)(void *, u8 *, u8 **, void *), 0x30)(arg0, &sp1C, spC, temp_r6_4) == 0) {
                    fn_8007FC38(arg0 + 0x10);
                    temp_r4_6 = FIELD(arg0, u8 **, 0x2C);
                    FIELD(temp_r4_6, s32 (**)(void *, void *), 0x1C)(arg0, temp_r4_6);
                    FIELD(arg0, u8 *, 0) = 5U;
                    lbl_804D8B78 += 1;
                    return;
                }
                break;
            case 5:                                 /* switch 3 */
                temp_r4_7 = FIELD(arg0, u8 **, 0x2C);
                FIELD(temp_r4_7, s32 (**)(void *, void *), 0x20)(arg0, temp_r4_7);
                temp_r4_8 = FIELD(arg0, u8 **, 0x2C);
                FIELD(temp_r4_8, s32 (**)(void *, void *), 0x18)(arg0, temp_r4_8);
                if (FIELD(arg0, u8 *, 2) & 0xC0) {
                    var_r0_3 = 1;
                } else {
                    var_r0_3 = 0;
                }
                FIELD(arg0, u8 *, 0) = var_r0_3;
                FIELD(arg0, u8 *, 3) = (u8) FIELD(arg0, u8 *, 4);
                FIELD(arg0, u8 *, 6) = (u8) FIELD(arg0, u8 *, 7);
                temp_r4_9 = FIELD(arg0, u8 **, 0x2C);
                FIELD(temp_r4_9, s32 (**)(void *, void *), 0x14)(arg0, temp_r4_9);
                /* fallthrough */
            case 3:                                 /* switch 3 */
                temp_r3_2 = FIELD(arg0, u8 *, 3);
                if (temp_r3_2 != 0) {
                    FIELD(arg0, u8 *, 3) = (u8) (temp_r3_2 - 1);
                    fn_8007FC5C(arg0 + 0x10);
                    temp_r4_10 = FIELD(arg0, u8 **, 0x2C);
                    fn_8007922C((u8 *)(arg0), (u8)(1), (u8)(0U), (u8 *)(FIELD(temp_r4_10, u8 **(**)(void *, void *), 0x28)(arg0, temp_r4_10)));
                }
                FIELD(arg0, u8 *, 0) = 2U;
                return;
            default:                                /* switch 3 */
                fn_8007922C(arg0, 6, sp1D, NULL);
                return;
            }
            break;
        case 3:                                     /* switch 1 */
            temp_r0_3 = FIELD(arg0, u8 *, 0);
            switch ((s32) temp_r0_3) {              /* switch 4; irregular */
            case 4:                                 /* switch 4 */
            case 2:                                 /* switch 4 */
                temp_r6_5 = FIELD(arg0, u8 **, 0x2C);
                if (FIELD(temp_r6_5, s16 (**)(void *, u8 *, u8 **, void *), 0x34)(arg0, &sp1C, spC, temp_r6_5) == 0) {
                    temp_r3_3 = FIELD(arg0, u8 *, 3);
                    if (temp_r3_3 != 0) {
                        FIELD(arg0, u8 *, 3) = (u8) (temp_r3_3 - 1);
                        fn_8007FC5C(arg0 + 0x10);
                        temp_r4_11 = FIELD(arg0, u8 **, 0x2C);
                        fn_8007922C((u8 *)(arg0), (u8)(1), (u8)(0U), (u8 *)(FIELD(temp_r4_11, u8 **(**)(void *, void *), 0x28)(arg0, temp_r4_11)));
                        return;
                    }
                }
                break;
            case 5:                                 /* switch 4 */
                temp_r4_12 = FIELD(arg0, u8 **, 0x2C);
                FIELD(temp_r4_12, s32 (**)(void *, void *), 0x20)(arg0, temp_r4_12);
                temp_r4_13 = FIELD(arg0, u8 **, 0x2C);
                FIELD(temp_r4_13, s32 (**)(void *, void *), 0x18)(arg0, temp_r4_13);
                if (FIELD(arg0, u8 *, 2) & 0xC0) {
                    var_r0_4 = 1;
                } else {
                    var_r0_4 = 0;
                }
                FIELD(arg0, u8 *, 0) = var_r0_4;
                FIELD(arg0, u8 *, 3) = (u8) FIELD(arg0, u8 *, 4);
                FIELD(arg0, u8 *, 6) = (u8) FIELD(arg0, u8 *, 7);
                temp_r4_14 = FIELD(arg0, u8 **, 0x2C);
                FIELD(temp_r4_14, s32 (**)(void *, void *), 0x14)(arg0, temp_r4_14);
                /* fallthrough */
            case 3:                                 /* switch 4 */
                temp_r3_4 = FIELD(arg0, u8 *, 3);
                if (temp_r3_4 != 0) {
                    FIELD(arg0, u8 *, 3) = (u8) (temp_r3_4 - 1);
                    fn_8007FC5C(arg0 + 0x10);
                    temp_r4_15 = FIELD(arg0, u8 **, 0x2C);
                    fn_8007922C((u8 *)(arg0), (u8)(1), (u8)(0U), (u8 *)(FIELD(temp_r4_15, u8 **(**)(void *, void *), 0x28)(arg0, temp_r4_15)));
                }
                FIELD(arg0, u8 *, 0) = 2U;
                return;
            default:                                /* switch 4 */
                fn_8007922C(arg0, 6, sp1D, NULL);
                return;
            }
            break;
        case 4:                                     /* switch 1 */
            temp_r0_4 = FIELD(arg0, u8 *, 0);
            switch ((s32) temp_r0_4) {              /* switch 5; irregular */
            case 4:                                 /* switch 5 */
            case 2:                                 /* switch 5 */
                temp_r6_6 = FIELD(arg0, u8 **, 0x2C);
                if (FIELD(temp_r6_6, s16 (**)(void *, u8 *, u8 **, void *), 0x38)(arg0, &sp1C, spC, temp_r6_6) == 0) {
                    temp_r3_5 = FIELD(arg0, u8 *, 3);
                    if (temp_r3_5 != 0) {
                        FIELD(arg0, u8 *, 3) = (u8) (temp_r3_5 - 1);
                        fn_8007FC5C(arg0 + 0x10);
                        temp_r4_16 = FIELD(arg0, u8 **, 0x2C);
                        fn_8007922C((u8 *)(arg0), (u8)(1), (u8)(0U), (u8 *)(FIELD(temp_r4_16, u8 **(**)(void *, void *), 0x28)(arg0, temp_r4_16)));
                        return;
                    }
                }
                break;
            case 5:                                 /* switch 5 */
                temp_r4_17 = FIELD(arg0, u8 **, 0x2C);
                FIELD(temp_r4_17, s32 (**)(void *, void *), 0x20)(arg0, temp_r4_17);
                temp_r4_18 = FIELD(arg0, u8 **, 0x2C);
                FIELD(temp_r4_18, s32 (**)(void *, void *), 0x18)(arg0, temp_r4_18);
                if (FIELD(arg0, u8 *, 2) & 0xC0) {
                    var_r0_5 = 1;
                } else {
                    var_r0_5 = 0;
                }
                FIELD(arg0, u8 *, 0) = var_r0_5;
                FIELD(arg0, u8 *, 3) = (u8) FIELD(arg0, u8 *, 4);
                FIELD(arg0, u8 *, 6) = (u8) FIELD(arg0, u8 *, 7);
                temp_r4_19 = FIELD(arg0, u8 **, 0x2C);
                FIELD(temp_r4_19, s32 (**)(void *, void *), 0x14)(arg0, temp_r4_19);
                /* fallthrough */
            case 3:                                 /* switch 5 */
                temp_r3_6 = FIELD(arg0, u8 *, 3);
                if (temp_r3_6 != 0) {
                    FIELD(arg0, u8 *, 3) = (u8) (temp_r3_6 - 1);
                    fn_8007FC5C(arg0 + 0x10);
                    temp_r4_20 = FIELD(arg0, u8 **, 0x2C);
                    fn_8007922C((u8 *)(arg0), (u8)(1), (u8)(0U), (u8 *)(FIELD(temp_r4_20, u8 **(**)(void *, void *), 0x28)(arg0, temp_r4_20)));
                }
                FIELD(arg0, u8 *, 0) = 2U;
                return;
            default:                                /* switch 5 */
                fn_8007922C(arg0, 6, sp1D, NULL);
                return;
            }
            break;
        case 5:                                     /* switch 1 */
            temp_r0_5 = FIELD(arg0, u8 *, 0);
            switch ((s32) temp_r0_5) {              /* switch 6; irregular */
            case 5:                                 /* switch 6 */
                fn_8007922C(arg0, 6, sp1D, NULL);
                temp_r4_21 = FIELD(arg0, u8 **, 0x2C);
                FIELD(temp_r4_21, s32 (**)(void *, void *), 0x20)(arg0, temp_r4_21);
                temp_r4_22 = FIELD(arg0, u8 **, 0x2C);
                FIELD(temp_r4_22, s32 (**)(void *, void *), 0x24)(arg0, temp_r4_22);
                if (FIELD(arg0, u8 *, 2) & 0xC0) {
                    var_r0_6 = 1;
                } else {
                    var_r0_6 = 0;
                }
                FIELD(arg0, u8 *, 0) = var_r0_6;
                FIELD(arg0, u8 *, 3) = (u8) FIELD(arg0, u8 *, 4);
                FIELD(arg0, u8 *, 6) = (u8) FIELD(arg0, u8 *, 7);
                temp_r4_23 = FIELD(arg0, u8 **, 0x2C);
                FIELD(temp_r4_23, s32 (**)(void *, void *), 0x14)(arg0, temp_r4_23);
                return;
            default:                                /* switch 6 */
                FIELD(arg0, u8 *, 0) = 2U;
                /* fallthrough */
            case 6:                                 /* switch 6 */
                fn_8007922C(arg0, 6, sp1D, NULL);
                return;
            }
            break;
        case 6:                                     /* switch 1 */
            temp_r0_6 = FIELD(arg0, u8 *, 0);
            switch ((s32) temp_r0_6) {              /* switch 7; irregular */
            case 6:                                 /* switch 7 */
                fn_8007FC38(arg0 + 0x10);
                temp_r4_24 = FIELD(arg0, u8 **, 0x2C);
                FIELD(temp_r4_24, s32 (**)(void *, void *), 0x24)(arg0, temp_r4_24);
                if (FIELD(arg0, u8 *, 2) & 0xC0) {
                    var_r0_7 = 1;
                } else {
                    var_r0_7 = 0;
                }
                FIELD(arg0, u8 *, 0) = var_r0_7;
                FIELD(arg0, u8 *, 3) = (u8) FIELD(arg0, u8 *, 4);
                FIELD(arg0, u8 *, 6) = (u8) FIELD(arg0, u8 *, 7);
                temp_r4_25 = FIELD(arg0, u8 **, 0x2C);
                FIELD(temp_r4_25, s32 (**)(void *, void *), 0x14)(arg0, temp_r4_25);
                return;
            case 5:                                 /* switch 7 */
                temp_r4_26 = FIELD(arg0, u8 **, 0x2C);
                FIELD(temp_r4_26, s32 (**)(void *, void *), 0x20)(arg0, temp_r4_26);
                if (FIELD(arg0, u8 *, 2) & 0xC0) {
                    var_r0_8 = 1;
                } else {
                    var_r0_8 = 0;
                }
                FIELD(arg0, u8 *, 0) = var_r0_8;
                FIELD(arg0, u8 *, 3) = (u8) FIELD(arg0, u8 *, 4);
                FIELD(arg0, u8 *, 6) = (u8) FIELD(arg0, u8 *, 7);
                temp_r4_27 = FIELD(arg0, u8 **, 0x2C);
                FIELD(temp_r4_27, s32 (**)(void *, void *), 0x14)(arg0, temp_r4_27);
                temp_r3_7 = FIELD(arg0, u8 *, 3);
                if (temp_r3_7 == 0) {
                    var_r3 = -1;
                } else {
                    FIELD(arg0, u8 *, 3) = (u8) (temp_r3_7 - 1);
                    fn_8007FC5C(arg0 + 0x10);
                    temp_r4_28 = FIELD(arg0, u8 **, 0x2C);
                    var_r3 = fn_8007922C((u8 *)(arg0), (u8)(1), (u8)(0U), (u8 *)(FIELD(temp_r4_28, u8 **(**)(void *, void *), 0x28)(arg0, temp_r4_28)));
                }
                if (var_r3 == 0) {
                    FIELD(arg0, u8 *, 0) = 2U;
                    return;
                }
                break;
            default:                                /* switch 7 */
                FIELD(arg0, u8 *, 0) = 2U;
                return;
            }
            break;
        case 7:                                     /* switch 1 */
            temp_r4_29 = FIELD(arg0, u8 **, 0x2C);
            FIELD(temp_r4_29, s32 (**)(void *, void *), 0x24)(arg0, temp_r4_29);
            if (FIELD(arg0, u8 *, 2) & 0xC0) {
                var_r0_9 = 1;
            } else {
                var_r0_9 = 0;
            }
            FIELD(arg0, u8 *, 0) = var_r0_9;
            FIELD(arg0, u8 *, 3) = (u8) FIELD(arg0, u8 *, 4);
            FIELD(arg0, u8 *, 6) = (u8) FIELD(arg0, u8 *, 7);
            temp_r4_30 = FIELD(arg0, u8 **, 0x2C);
            FIELD(temp_r4_30, s32 (**)(void *, void *), 0x14)(arg0, temp_r4_30);
            return;
        case 9:                                     /* switch 1 */
            temp_r0_7 = FIELD(arg0, u8 *, 0);
            if ((s32) temp_r0_7 != 5) {
                if (((s32) temp_r0_7 < 5) && ((s32) temp_r0_7 < 2)) {
                    if ((s32) temp_r0_7 < 0) {
                        return;
                    }
                    fn_8007922C(arg0, 6, sp1D, NULL);
                    return;
                }
            } else {
                fn_8007922C((u8 *)(arg0), (u8)(0xA), (u8)(sp1D), (u8 *)(spC));
                return;
            }
            break;
        default:                                    /* switch 1 */
            sp1E += 4;
            temp_r3_8 = fn_8007C640(spC, 4);
            temp_r3_9 = *temp_r3_8;
            FIELD(temp_r3_9, u8 *, 0) = sp1C;
            FIELD(temp_r3_9, u8 *, 1) = sp1D;
            fn_8007D5DC(temp_r3_9 + 2, (u16) sp1E);
            spC = temp_r3_8;
            fn_8007922C((u8 *)(arg0), (u8)(7), (u8)(sp1D), (u8 *)(spC));
            temp_r0_8 = FIELD(arg0, u8 *, 0);
            if (((s32) temp_r0_8 != 6) && ((s32) temp_r0_8 < 6)) {
                if ((s32) temp_r0_8 < 2) {
                    return;
                }
                FIELD(arg0, u8 *, 0) = 1U;
            }
            break;
        }
    } else {
    }
}

void fn_80079160(u8 *arg0) {
    s8 var_r0;
    u8 *temp_r4;

    if (FIELD(arg0, u8 *, 2) & 0xC0) {
        var_r0 = 1;
    } else {
        var_r0 = 0;
    }
    FIELD(arg0, s8 *, 0) = var_r0;
    FIELD(arg0, u8 *, 3) = (u8) FIELD(arg0, u8 *, 4);
    FIELD(arg0, u8 *, 6) = (u8) FIELD(arg0, u8 *, 7);
    temp_r4 = FIELD(arg0, u8 **, 0x2C);
    FIELD(temp_r4, s32 (**)(void *), 0x14)(arg0);
}

s32 fn_800791B8(u8 *arg0) {
    u8 n;
    u8 *ops;

    n = arg0[3];
    if (n == 0) {
        return -1;
    }
    arg0[3] = n - 1;
    fn_8007FC5C(arg0 + 0x10);
    ops = *(u8 **)(arg0 + 0x2C);
    return fn_8007922C(arg0, 1, 0, ((u8 *(*)(u8 *, u8 *))*(void **)(ops + 0x28))(arg0, ops));
}

typedef struct PppFsmStat {
    u8 unk0[0x118];
    s16 mSent; /* 0x118: packets sent with one code (indexed by code * 2) */
} PppFsmStat;

/* Sends an FSM packet: code, id (the next one for requests, else the
 * one answered) and length before the options in buf (a fresh frame from
 * the pool when none is given); counts it per code. */
s32 fn_8007922C(u8 *fsm, u8 code, u8 id, u8 *buf) {
    u8 *st = FIELD(fsm, u8 **, 0xC);
    u8 *pool;
    u8 n;
    s32 len;
    u8 **h;
    u8 *p;
    u8 *c;

    if (buf == NULL) {
        pool = lbl_804A0C90;
        buf = FIELD(pool, u8 **, 0x1C);
        *(u8 **)buf = buf + ((FIELD(pool, s32 *, 0) + 0x83) & ~3);
        FIELD(buf, s16 *, 4) = 0;
    }
    switch (code) {
    case 1:
    case 5:
    case 9:
        fsm[1] = st[1];
        /* fallthrough */
    case 8:
    case 11:
        n = st[1]++;
        break;
    case 2:
    case 3:
    case 4:
    case 6:
    case 7:
    case 10:
        n = id;
        break;
    default:
        return -1;
    }
    if ((s32)code < 12) {
        if ((s32)code >= 9) {
            fn_8007D5F0(*(u8 **)buf, FIELD(FIELD(fsm, u8 **, 0x30), s32 *, 0x28));
        }
    }
    len = fn_8007C794(buf) + 4;
    h = fn_8007C640(buf, 4);
    p = *h;
    p[0] = code;
    p[1] = n;
    fn_8007D5DC(p + 2, len);
    if (h == NULL) {
        return -1;
    }
    c = st + FIELD(fsm, u8 **, 0x2C)[8] * 2;
    ((PppFsmStat *)c)->mSent++;
    /* c is still in r7 at the call, as a fifth argument would be */
    return fn_80080F58(0, 0, FIELD(FIELD(fsm, u8 **, 0x2C), u16 *, 4), h, c);
}

void fn_80079380(s32 arg0) {
    fn_8007FC5C(arg0 + 0x10);
}

s32 fn_800793A4(void) {
    return 0;
}

void fn_800793AC(void) {

}

s32 fn_800793B0(u8 *arg0, s32 arg1) {
    u8 sp10[0x4];

    if (arg0 == NULL) {
        return -1;
    }
    if (fn_8007C680(arg1, sp10, 2) < 2) {
        return -1;
    }
    FIELD(arg0, u8 *, 0) = (*(u8 *)sp10);
    FIELD(arg0, u8 *, 1) = (*(u8 *)(sp10 + 0x1));
    return 0;
}

s16 fn_8007941C(u8 *arg0, s32 arg1) {
    u8 sp10[0x4];

    if (arg0 == NULL) {
        return -1;
    }
    if (fn_8007C680(arg1, sp10, 4) < 4) {
        return -1;
    }
    FIELD(arg0, u8 *, 0) = (*(u8 *)sp10);
    FIELD(arg0, u8 *, 1) = (*(u8 *)(sp10 + 0x1));
    FIELD(arg0, s16 *, 2) = fn_8007D590(sp10 + 2);
    return 0;
}

u16 fn_80079494(u8 *p, u8 *pkt, u16 len) {
    u32 sum = 0;
    s32 i;
    u32 x;

    if (p != NULL) {
        for (i = 0; i < 12; i += 2) {
            sum += p[i] << 8;
            sum += p[i + 1];
        }
    }
    x = fn_80079558(sum, pkt, len);
    x = (x >> 16) + (x & 0xFFFF);
    x += x >> 16;
    return ~x;
}

/* Adds a buffer's first len bytes (at most its length) to a ones'
 * complement sum, as 16-bit big-endian words; an odd last byte is
 * padded with a zero. */
s32 fn_80079558(s32 sum, u8 *buf, u16 len) {
    u16 n = FIELD(buf, u16 *, 4);
    u8 *d = FIELD(buf, u8 **, 0);
    u16 last;
    s32 odd;
    s16 m;

    if (n < len) {
    } else {
        n = len;
    }
    m = n;
    if ((s16)n & 1) {
        last = d[(s16)n - 1];
        odd = 1;
        m--;
    } else {
        odd = 0;
        last = 0;
    }
    for (m = (s16)m >> 1; (s16)m > 0; m--) {
        sum += d[0] << 8;
        sum += d[1];
        d += 2;
    }
    if (odd) {
        sum += last << 8;
    }
    return sum;
}

u32 fn_800795E8(u8 *arg0, u8 **arg1) {
    u8 sp14[0x14];
    s32 temp_r3;
    u32 temp_r31;
    u8 *temp_r31_2;

    temp_r31_2 = *arg1;
    if (fn_8007C680(arg1, sp14, 0x14) != 0x14) {
        return 0xFFFFU;
    }
    FIELD(arg0, s8 *, 0x13) = (s8) ((sp14[0] >> 4U) & 0xF);
    FIELD(arg0, u8 *, 0x14) = (*(u8 *)(sp14 + 0x1));
    FIELD(arg0, u16 *, 8) = (*(u16 *)(sp14 + 0x2));
    FIELD(arg0, u16 *, 0xA) = (*(u16 *)(sp14 + 0x4));
    FIELD(arg0, s16 *, 0xC) = (s16) (((*(u16 *)(sp14 + 0x6)) * 8) & 0xFFF8);
    if ((*(u16 *)(sp14 + 0x6)) & 0x2000) {
        FIELD(arg0, s8 *, 0x12) = 1;
    } else {
        FIELD(arg0, s8 *, 0x12) = 0;
    }
    if ((*(u16 *)(sp14 + 0x6)) & 0x4000) {
        FIELD(arg0, s8 *, 0x11) = 1;
    } else {
        FIELD(arg0, s8 *, 0x11) = 0;
    }
    FIELD(arg0, u8 *, 0x15) = (*(u8 *)(sp14 + 0x8));
    FIELD(arg0, u8 *, 0x16) = (*(u8 *)(sp14 + 0x9));
    FIELD(arg0, u16 *, 0xE) = (*(u16 *)(sp14 + 0xA));
    FIELD(arg0, s32 *, 0) = (*(s32 *)(sp14 + 0xC));
    FIELD(arg0, s32 *, 4) = (*(s32 *)(sp14 + 0x10));
    temp_r3 = FIELD(arg0, u16 *, 8) - 0x14;
    if (temp_r3 < (s32) FIELD(temp_r31_2, u16 *, 4)) {
        FIELD(temp_r31_2, u16 *, 4) = (u16) temp_r3;
    }
    temp_r31 = (sp14[0] * 4) & 0x3C;
    if (temp_r31 < 0x14U) {
        FIELD(arg0, u8 *, 0x17) = 0U;
        return 0xFFFFU;
    }
    FIELD(arg0, u8 *, 0x17) = (u8) (temp_r31 - 0x14);
    if (((u8) FIELD(arg0, u8 *, 0x17) != 0) && (fn_8007C680(arg1, arg0 + 0x18) < (s32) FIELD(arg0, u8 *, 0x17))) {
        return 0xFFFFU;
    }
    return temp_r31;
}

u8 **fn_8007975C(u8 *arg0, s32 arg1, u16 arg2) {
    struct {
        u8 mVhl;
        u8 mTos;
        u16 mLen;
        u16 mId;
        u16 mOff;
        u8 mTtl;
        u8 mProto;
        u16 mSum;
        u32 mSrc;
        u32 mDst;
        u8 mOpt[0x2C];
    } h;
    u8 fill[0xC];
    u16 hlen;
    u8 *hp;
    u8 *data;
    u16 off;
    u32 n;
    u32 sum;

    hp = (u8 *)&h;
    hlen = arg0[0x17] + 0x14;
    if (hlen > 0x40) {
        hlen = 0x40;
    }
    {
        extern u8 **fn_8007C640(s32, u16);
        arg1 = (s32)fn_8007C640(arg1, hlen);
    }
    data = *(u8 **)arg1;
    h.mVhl = (arg0[0x13] << 4) | ((hlen >> 2) & 0x3FFF);
    h.mTos = arg0[0x14];
    h.mLen = *(u16 *)(arg0 + 8);
    h.mId = *(u16 *)(arg0 + 0xA);
    off = *(u16 *)(arg0 + 0xC) >> 3;
    if (arg0[0x11] != 0) {
        off |= 0x4000;
    }
    if (arg0[0x12] != 0) {
        off |= 0x2000;
    }
    h.mOff = off;
    h.mTtl = arg0[0x15];
    h.mProto = arg0[0x16];
    if (arg2 != 0) {
        h.mSum = *(u16 *)(arg0 + 0xE);
    } else {
        h.mSum = 0;
    }
    h.mSrc = *(u32 *)arg0;
    h.mDst = *(u32 *)(arg0 + 4);
    n = arg0[0x17];
    if (n != 0) {
        n = (n < 0x2C) ? n : 0x2C;
        fn_80074960(hp + 0x14, arg0 + 0x18, n);
    }
    fn_80074960(data, hp, hlen);
    if (arg2 == 0) {
        sum = fn_80079558(0, (u8 *)arg1, hlen);
        sum = (sum >> 16) + (sum & 0xFFFF);
        sum += sum >> 16;
        h.mSum = ~sum;
    }
    fn_80074960(data, hp, hlen);
    return (u8 **)arg1;
}

s32 fn_800798D8(u8 *arg0) {
    s16 var_r27;
    u8 *temp_r28;
    u8 *temp_r4;

    var_r27 = 1;
    temp_r28 = FIELD(arg0, u8 **, 0xC);
    FIELD(arg0, s16 *, 8) = 0;
    temp_r4 = lbl_804A0820 + 0xD4;
    FIELD(temp_r4, s16 *, 8) = 0;
loop_6:
    if (((u8) FIELD(arg0, u8 *, 0) == 5) || ((s32) lbl_804D8B78 >= 2)) {
        goto block_8;
    }
    if ((fn_8007614C() != 0) || ((u8) *temp_r28 == 4)) {
        fn_800782AC(arg0, 0 /* arity */);
        FIELD(arg0, s16 *, 8) = 0;
        FIELD(temp_r4, s16 *, 8) = 0;
        return -1;
    }
    if ((s16) FIELD(arg0, s16 *, 8) == 0) {
        var_r27 = fn_80074980(temp_r4);
        fn_80074188(lbl_804A1FE8[0]);
        fn_800743CC(0x64);
        fn_8007FB00();
        fn_800741A8(lbl_804A1FE8[0]);
        goto loop_6;
    }
block_8:
    if (((s16) lbl_804D8B52 != 6) && ((s16) lbl_804D8B52 != 0)) {
        if ((s16) FIELD(arg0, s16 *, 8) != 0) {
            FIELD(temp_r4, s16 *, 8) = 0;
            FIELD(arg0, s16 *, 8) = 0;
            return -1;
        }
        FIELD(temp_r4, s16 *, 8) = 0;
        FIELD(arg0, s16 *, 8) = 0;
        return 0;
    }
loop_15:
    if (var_r27 > 0) {
        var_r27 = fn_80074980(temp_r4);
        fn_80074188(lbl_804A1FE8[0]);
        fn_800743CC(0x64);
        fn_8007FB00();
        fn_800741A8(lbl_804A1FE8[0]);
        goto loop_15;
    }
    switch (var_r27) {                              /* irregular */
    case 0:
        FIELD(arg0, s16 *, 8) = 0;
        FIELD(temp_r4, s16 *, 8) = 0;
        return 0;
    case -2:
        if ((s16) FIELD(arg0, s16 *, 8) == 0) {
            FIELD(arg0, s16 *, 8) = 0;
            FIELD(temp_r4, s16 *, 8) = 0;
            return 0;
        }
    default:
    case -1:
        fn_800782AC(arg0, 0 /* arity */);
        FIELD(temp_r4, s16 *, 8) = 0;
        FIELD(arg0, s16 *, 8) = 0;
        return -1;
    }
}


#define LCP_DEF (*(PppFsmDef *)lbl_804A0B10)
void fn_80079AAC(u8 *arg0) {
    PppFsmDef *d = (PppFsmDef *)lbl_804A0B10;

    d->mName = (void *)lbl_804D9F28;
    d->mProto = 0x8021;
    d->mMaxCode = 0xFE;
    d->m8 = 2;
    d->m9 = 0x14;
    d->mA = 0xA;
    d->mB = 0xA;
    d->mTimeout = 0xBB8;
    d->mFuncs[0] = (void *)fn_80079EAC;
    d->mFuncs[1] = (void *)fn_80079FEC;
    d->mFuncs[2] = (void *)fn_80079ED4;
    d->mFuncs[3] = (void *)fn_80079EE4;
    d->mFuncs[4] = (void *)fn_80079F90;
    d->mFuncs[5] = (void *)fn_80079FC8;
    d->mFuncs[6] = (void *)fn_8007AC80;
    d->mFuncs[7] = (void *)fn_8007A504;
    d->mFuncs[8] = (void *)fn_8007A3B8;
    d->mFuncs[9] = (void *)fn_8007A1F8;
    d->mFuncs[10] = (void *)fn_8007A06C;
    FIELD(arg0, u8 **, 0x78) = arg0;
    FIELD(arg0, void **, 0x98) = d;
    FIELD(arg0, void **, 0x9C) = &d->mLocal;
    d->mLocal.mWant = *(PppOptTmpl *)lbl_800F5418;
    d->mLocal.mCount = 6;
    d->mPeer.mWant = *(PppOptTmpl *)lbl_800F5418;
    d->mPeer.mAllow = *(PppOptTmpl *)lbl_800F5418;
    d->mPeer.mCount = 6;
    fn_800781F4(arg0 + 0x6C);
}

s32 fn_80079C98(s16 arg0, u8 *arg1) {
    if (arg0 == 0) {
        FIELD(arg1, s16 *, 0x10) = 0x2D;
        FIELD(arg1, s16 *, 0x12) = 0x10;
        FIELD(arg1, s8 *, 0x14) = 1;
        FIELD(arg1, s16 *, 4) |= 4;
        FIELD(arg1, s16 *, 0x28) |= 4;
        FIELD(arg1, s16 *, 0) |= 4;
    } else if (arg0 != 0) {
        FIELD(arg1, s16 *, 4) &= 0xFFFFFFFB;
        FIELD(arg1, s16 *, 0) &= 0xFFFFFFFB;
        FIELD(arg1, s16 *, 0x28) &= 0xFFFFFFFB;
    }
    return 0;
}

s32 fn_80079D14(u8 *arg0, s32 arg1) {
    if (arg1 == -1) {
        FIELD(arg0, s32 *, 0x1C) = 0;
        FIELD(arg0, s16 *, 4) &= 0xFFFFF7FF;
    } else {
        FIELD(arg0, s32 *, 0x1C) = arg1;
        FIELD(arg0, s16 *, 4) |= 0x800;
    }
    return 0;
}

s32 fn_80079D4C(u8 *arg0, s32 arg1) {
    if (arg1 == -1) {
        FIELD(arg0, s32 *, 0x18) = 0;
        FIELD(arg0, s16 *, 4) &= 0xFFFFFDFF;
    } else {
        FIELD(arg0, s32 *, 0x18) = arg1;
        FIELD(arg0, s16 *, 4) |= 0x200;
    }
    return 0;
}

s32 fn_80079D84(u8 *arg0, s32 arg1) {
    if (arg1 == -1) {
        FIELD(arg0, s32 *, 0x1C) = 0;
        FIELD(arg0, s16 *, 4) &= 0xFFFFF7FF;
    } else {
        FIELD(arg0, s32 *, 0x1C) = arg1;
        FIELD(arg0, s16 *, 4) |= 0x800;
    }
    return 0;
}

s32 fn_80079DBC(u8 *arg0, s32 arg1) {
    if (arg1 == -1) {
        FIELD(arg0, s32 *, 0x18) = 0;
        FIELD(arg0, s16 *, 4) &= 0xFFFFFDFF;
    } else {
        FIELD(arg0, s32 *, 0x18) = arg1;
        FIELD(arg0, s16 *, 4) |= 0x200;
    }
    return 0;
}

s32 fn_80079DF4(u8 *arg0, s32 arg1) {
    if (arg1 == -1) {
        FIELD(arg0, s32 *, 8) = 0;
        FIELD(arg0, s16 *, 4) &= 0xFFFFFFF7;
    } else {
        FIELD(arg0, s32 *, 8) = arg1;
        FIELD(arg0, s16 *, 4) |= 8;
    }
    return 0;
}

s32 fn_80079E2C(u8 *arg0, s32 arg1) {
    if (arg1 == -1) {
        FIELD(arg0, s32 *, 8) = 0;
        FIELD(arg0, s16 *, 4) &= 0xFFFFFFF7;
    } else {
        FIELD(arg0, s32 *, 8) = arg1;
        FIELD(arg0, s16 *, 4) |= 8;
    }
    return 0;
}

s32 fn_80079E64(u8 *arg0) {
    fn_80077B3C(arg0 /* arity */);
    if ((u8) *FIELD(arg0, u8 **, 0xC) == 3) {
        fn_800784B8(arg0);
    }
    return 0;
}

void fn_80079EAC(u8 *arg0) {
    fn_8007F944(FIELD(FIELD(arg0, u8 **, 0x30), s32 *, 0x98));
}

void fn_80079ED4(u8 *arg0) {
    FIELD(arg0, s8 *, 0xA) = 0;
    FIELD(arg0, s8 *, 0xB) = 0;
}

/* LCP up: sets the async control character maps both sides agreed on. */
void fn_80079EE4(u8 *fsm) {
    PppLcpLink *l;
    s16 mine;
    s16 his;

    mine = 0;
    his = 0;
    l = FIELD(fsm, PppLcpLink **, 0x30);

    fn_8007F944(l->m98);
    l->m98 = 0;
    if (l->mLocal.mGot.mFlags & 4) {
        mine = l->mLocal.mGot.mE;
    }
    if (l->mPeer.mGot.mFlags & 4) {
        his = l->mPeer.mGot.mE;
    }
    if (mine != 0 || his != 0) {
        l->m98 = fn_8007F94C(mine, his);
    }
    fn_8007FC38(fsm + 0x10);
    fsm[0] = 5;
}

typedef struct F90Link { u8 unk0[0x98]; s32 m98; } F90Link;

void fn_80079F90(u8 *arg0) {
    F90Link *temp_r31;

    temp_r31 = FIELD(arg0, F90Link **, 0x30);
    fn_8007F944(temp_r31->m98);
    temp_r31->m98 = 0;
}

void fn_80079FC8(s32 arg0) {
    fn_8007FC38(arg0 + 0x10);
}

/* LCP reset: starts the options to ask for from the wanted ones. */
void fn_80079FEC(u8 *fsm) {
    PppLcpLink *l = FIELD(fsm, PppLcpLink **, 0x30);

    l->mLocal.mGot = l->mLocal.mWant;
    l->mLocal.mGot.m8 = l->mPeer.mWant.m4;
    l->mLocal.mFlags |= l->mLocal.mWant.mFlags;
    l->mPeer.mGot.mFlags = 0;
    l->mPeer.mFlags |= l->mPeer.mWant.mFlags;
}
