// main.dol 0x8002E8E8-0x8002EFF4: the 2D texture table. Textures 0-12 come
// from the palette built into main.dol; 13-82 are palette files loaded from
// the disc (or handed over in memory) into slots. Also the demo library's
// UnpackTexPalette and a TEXGetGXTexObjFromPaletteCI variant that picks one
// of several 16-colour palettes. TaskDrawManager calls fn_8002EEE0 by
// address; other names are guesses.

typedef void* Ptr;

// From the Dolphin SDK demo library (texPalette.h).
struct TEXHeader {
    /* 0x00 */ u16 height;
    /* 0x02 */ u16 width;
    /* 0x04 */ u32 format;
    /* 0x08 */ Ptr data;
    /* 0x0C */ u32 wrapS;
    /* 0x10 */ u32 wrapT;
    /* 0x14 */ u32 minFilter;
    /* 0x18 */ u32 magFilter;
    /* 0x1C */ f32 LODBias;
    /* 0x20 */ u8 edgeLODEnable;
    /* 0x21 */ u8 minLOD;
    /* 0x22 */ u8 maxLOD;
    /* 0x23 */ u8 unpacked;
};

struct CLUTHeader {
    /* 0x00 */ u16 numEntries;
    /* 0x02 */ u8 unpacked;
    /* 0x03 */ u8 pad8;
    /* 0x04 */ u32 format;
    /* 0x08 */ Ptr data;
};

struct TEXDescriptor {
    TEXHeader* textureHeader;
    CLUTHeader* CLUTHeader;
};

struct TEXPalette {
    u32 versionNumber;
    u32 numDescriptors;
    TEXDescriptor* descriptorArray;
};

struct GXTexObj {
    u32 dummy[8];
};

struct GXTlutObj {
    u32 dummy[3];
};

extern "C" {
void* memset(void* dst, int c, unsigned long n);
void DCStoreRange(void* addr, u32 size);
TEXDescriptor* TEXGet(TEXPalette* pal, u32 id);
void TEXGetGXTexObjFromPalette(TEXPalette* pal, GXTexObj* to, u32 id);
void TEXGetGXTexObjFromPaletteCI(TEXPalette* pal, GXTexObj* to, GXTlutObj* tlo, int tluts, u32 id);
void GXInitTlutObj(GXTlutObj* tlut, void* lut, int fmt, u16 n);
void GXInitTexObjCI(GXTexObj* obj, void* image, u16 width, u16 height, int format, int wrapS,
                    int wrapT, u8 mipmap, u32 tlut);
void GXInitTexObjLOD(GXTexObj* obj, int minFilter, int magFilter, f32 minLOD, f32 maxLOD,
                     f32 LODBias, u8 biasClamp, u8 edgeLOD, int maxAniso);
void GXInitTexObjTlut(GXTexObj* obj, u32 tlut);
void GXLoadTexObj(GXTexObj* obj, int id);
void GXLoadTlut(GXTlutObj* tlut, u32 id);
// The game heap (heaps.cpp).
void* fn_800182A8(int heap, u32 size);
void fn_80018378(void* p);
// The disc (disc_system.cpp).
void fn_800232C8(void);                                     // locks the disc
u32 fn_80023394(int file);                                  // file size
void fn_80023414(int file, void* dst, u32 offset, int arg); // reads a file
void fn_80023A14(void);                                     // unlocks the disc
// 2D drawing (unk_8002EF60, fades.cpp).
void fn_8002F230(void);
void fn_8002FF78(void);
void fn_8003061C(f32 x, f32 y, f32 z, int texture);
extern u8 lbl_800FBD40[]; // the built-in palette

void fn_8002E8E8(void);
bool fn_8002E97C(int texture);
void fn_8002E9A8(int texture, int file, int heap);
void fn_8002EA54(int texture, TEXPalette* pal);
void fn_8002EAC8(int texture);
void fn_8002EB1C(TEXPalette* pal, GXTexObj* to, GXTlutObj* tlo, int tluts, u32 id, int palette);
void fn_8002EC24(int texture);
void fn_8002EC58(int texture, int palette);
GXTexObj* fn_8002ED08(int texture);
void fn_8002ED1C(TEXPalette** out, int file, int heap);
void fn_8002ED3C(TEXPalette** out, int file, int heap);
void fn_8002EDD4(TEXPalette* pal);
void fn_8002EEC0(int texture);
void fn_8002EEE0(void);
}

#define FIRST_LOADED 13
#define TEXTURE_COUNT 70

// The bss block is addressed from one base; the words before the slots are
// not referenced.
static u8 sUnused[0x24];
static TEXPalette* sLoaded[57]; // from FIRST_LOADED
static GXTexObj sTexObjs[TEXTURE_COUNT];
static GXTlutObj sTluts[TEXTURE_COUNT];
static TEXPalette* sBuiltIn;
static int sOverlay; // the texture fn_8002EEE0 draws (0xFFFF: none)

extern "C" void fn_8002E8E8(void) {
    memset(sTexObjs, 0, sizeof(sTexObjs));
    memset(sLoaded, 0, sizeof(sLoaded));
    sBuiltIn = (TEXPalette*)lbl_800FBD40;
    fn_8002EDD4(sBuiltIn);
    for (int i = 0; i < FIRST_LOADED; i++) {
        TEXGetGXTexObjFromPalette(sBuiltIn, &sTexObjs[i], i);
    }
}

extern "C" bool fn_8002E97C(int texture) {
    u32 i = texture - FIRST_LOADED;
    if (i >= TEXTURE_COUNT) {
        while (true) {
        }
    }
    return sLoaded[i] != 0;
}

extern "C" void fn_8002E9A8(int texture, int file, int heap) {
    TEXPalette** slot = &sLoaded[texture - FIRST_LOADED];
    if (*slot == 0) {
        fn_8002ED1C(slot, file, heap);
        if ((*slot)->descriptorArray->CLUTHeader == 0) {
            TEXGetGXTexObjFromPalette(*slot, &sTexObjs[texture], 0);
        } else {
            TEXGetGXTexObjFromPaletteCI(*slot, &sTexObjs[texture], &sTluts[texture], 0, 0);
        }
    }
}

extern "C" void fn_8002EA54(int texture, TEXPalette* pal) {
    if (sLoaded[(int)(texture - FIRST_LOADED)] == 0) {
        sLoaded[(int)(texture - FIRST_LOADED)] = pal;
        fn_8002EDD4(sLoaded[(int)(texture - FIRST_LOADED)]);
        TEXGetGXTexObjFromPalette(sLoaded[(int)(texture - FIRST_LOADED)], &sTexObjs[texture], 0);
    }
}

extern "C" void fn_8002EAC8(int texture) {
    if (sLoaded[(int)(texture - FIRST_LOADED)]) {
        fn_80018378(sLoaded[(int)(texture - FIRST_LOADED)]);
        sLoaded[(int)(texture - FIRST_LOADED)] = 0;
    }
}

// TEXGetGXTexObjFromPaletteCI for descriptor 0, with the palette'th 16-colour
// block of its colour table.
extern "C" void fn_8002EB1C(TEXPalette* pal, GXTexObj* to, GXTlutObj* tlo, int tluts, u32 id,
                            int palette) {
    TEXDescriptor* tdp = TEXGet(pal, 0);
    u8 mipMap;
    if (tdp->textureHeader->minLOD == tdp->textureHeader->maxLOD) {
        mipMap = 0;
    } else {
        mipMap = 1;
    }
    GXInitTlutObj(tlo, (u8*)tdp->CLUTHeader->data + palette * 32, tdp->CLUTHeader->format,
                  tdp->CLUTHeader->numEntries);
    GXInitTexObjCI(to, tdp->textureHeader->data, tdp->textureHeader->width,
                   tdp->textureHeader->height, tdp->textureHeader->format,
                   tdp->textureHeader->wrapS, tdp->textureHeader->wrapT, mipMap, tluts);
    GXInitTexObjLOD(to, tdp->textureHeader->minFilter, tdp->textureHeader->magFilter,
                    tdp->textureHeader->minLOD, tdp->textureHeader->maxLOD,
                    tdp->textureHeader->LODBias, 0, tdp->textureHeader->edgeLODEnable, 0);
}

extern "C" void fn_8002EC24(int texture) {
    GXLoadTexObj(&sTexObjs[texture], 0);
}

// Loads the texture, with the given palette if it is a colour-indexed one.
extern "C" void fn_8002EC58(int texture, int palette) {
    if (texture >= FIRST_LOADED) {
        TEXPalette* pal = sLoaded[texture - FIRST_LOADED];
        if (pal->descriptorArray->CLUTHeader) {
            fn_8002EB1C(pal, &sTexObjs[texture], &sTluts[texture], 0, 0, palette);
            GXLoadTlut(&sTluts[texture], 0);
            GXInitTexObjTlut(&sTexObjs[texture], 0);
        }
    }
    fn_8002EC24(texture);
}

extern "C" GXTexObj* fn_8002ED08(int texture) {
    return &sTexObjs[texture];
}

extern "C" void fn_8002ED1C(TEXPalette** out, int file, int heap) {
    fn_8002ED3C(out, file, heap);
}

// Reads a palette file into a new heap block and unpacks it.
extern "C" void fn_8002ED3C(TEXPalette** out, int file, int heap) {
    fn_800232C8();
    *out = (TEXPalette*)fn_800182A8(heap, fn_80023394(file));
    fn_80023414(file, *out, 0, heap);
    if (*out == 0) {
        while (true) {
        }
    }
    fn_80023A14();
    DCStoreRange(*out, fn_80023394(file));
    fn_8002EDD4(*out);
}

// UnpackTexPalette (demo library), which leaves a palette that is already
// unpacked alone.
extern "C" void fn_8002EDD4(TEXPalette* pal) {
    u16 i;
    if (pal->versionNumber == 2142001) {
        return;
    }
    if (pal->versionNumber != 2142000) {
        while (true) {
        }
    }
    pal->descriptorArray = (TEXDescriptor*)((u32)pal->descriptorArray + (u32)pal);
    for (i = 0; i < pal->numDescriptors; i++) {
        if (pal->descriptorArray[i].textureHeader) {
            pal->descriptorArray[i].textureHeader =
                (TEXHeader*)((u32)pal->descriptorArray[i].textureHeader + (u32)pal);
            if (!pal->descriptorArray[i].textureHeader->unpacked) {
                pal->descriptorArray[i].textureHeader->data =
                    (Ptr)((u32)pal->descriptorArray[i].textureHeader->data + (u32)pal);
                pal->descriptorArray[i].textureHeader->unpacked = 1;
            }
        }
        if (pal->descriptorArray[i].CLUTHeader) {
            pal->descriptorArray[i].CLUTHeader =
                (CLUTHeader*)((u32)pal->descriptorArray[i].CLUTHeader + (u32)pal);
            if (!pal->descriptorArray[i].CLUTHeader->unpacked) {
                pal->descriptorArray[i].CLUTHeader->data =
                    (Ptr)((u32)pal->descriptorArray[i].CLUTHeader->data + (u32)pal);
                pal->descriptorArray[i].CLUTHeader->unpacked = 1;
            }
        }
    }
    pal->versionNumber = 2142001;
}

extern "C" void fn_8002EEC0(int texture) {
    if (texture != 0xFFFF && texture >= TEXTURE_COUNT) {
        while (true) {
        }
    }
    sOverlay = texture;
}

extern "C" void fn_8002EEE0(void) {
    if (sOverlay != 0xFFFF) {
        fn_8002FF78();
        fn_8002F230();
        fn_8003061C(0.0f, 0.0f, 900.0f, sOverlay);
    }
}
