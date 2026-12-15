// main.dol 0x80024600-0x80024A3C: decompression of "COMP" files (an LZSS
// variant with an 8 KiB window; see tools/comp.py). Names are guesses.
// Draft: in fn_800248C8 the original schedules the li r3,4 for the heap
// argument before the load of the decompressed size. Batch 58 tried: a new
// local for the size, the load inside the call, u32 load, heap/size inlines,
// a result temp, pragma levels 1-3 and scheduling off, decomp-permuter on a
// faithful C harness (15 min, ties only).

extern "C" {
void* memmove(void* dst, const void* src, unsigned long n);
int memcmp(const void* a, const void* b, unsigned long n);
unsigned long strlen(const char* s);
// heaps.cpp: the game heap.
void* fn_800182A8(int heap, u32 size);
}

#define WINDOW_SIZE 0x2000

static const u16 sMasks[] = {
    0x0000, 0x0001, 0x0003, 0x0007, 0x000F, 0x001F, 0x003F, 0x007F, 0x00FF,
    0x01FF, 0x03FF, 0x07FF, 0x0FFF, 0x1FFF, 0x3FFF, 0x7FFF, 0xFFFF,
};

static u8 sWindow[WINDOW_SIZE];
static u8* sOut;
static const u8* sIn;
static int sInSize;
static int sInPos;
static int sOutPos;
static u16 sBits;
static u16 sBitCount;

static int ReadByte() {
    if (sInPos >= sInSize) {
        return -1;
    }
    return sIn[sInPos++];
}

static void Output(const u8* data, int size) {
    memmove(sOut + sOutPos, data, size);
    sOutPos += size;
}

static u32 ReadBits(u16 count) {
    int bits = sBits >> (8 - sBitCount);
    while (count > sBitCount) {
        sBits = ReadByte();
        if (sBits == -1) {
            return 0;
        }
        bits |= sBits << sBitCount;
        sBitCount += 8;
    }
    sBitCount -= count;
    return bits & sMasks[count];
}

static void Decode() {
    u32 pos = 0;
    u32 src;
    u32 len;
    while (true) {
        if (ReadBits(1) == 0) {
            sWindow[pos++] = ReadBits(8);
            if (pos == WINDOW_SIZE) {
                Output(sWindow, WINDOW_SIZE);
                pos = 0;
            }
            continue;
        }
        len = ReadBits(4) + 3;
        if (len == 0x12) {
            Output(sWindow, pos);
            return;
        }
        src = (pos - ReadBits(13)) & (WINDOW_SIZE - 1);
        if (pos + len >= WINDOW_SIZE) {
            do {
                sWindow[pos] = sWindow[src];
                src++;
                src &= WINDOW_SIZE - 1;
                pos++;
                if (pos == WINDOW_SIZE) {
                    Output(sWindow, WINDOW_SIZE);
                    pos = 0;
                }
            } while (--len != 0);
        } else if (src + len >= WINDOW_SIZE) {
            do {
                sWindow[pos++] = sWindow[src];
                src++;
                src &= WINDOW_SIZE - 1;
            } while (--len != 0);
        } else {
            do {
                sWindow[pos++] = sWindow[src++];
            } while (--len != 0);
        }
    }
}

static bool IsCompressed(const u8* data) {
    static const char magic[] = "COMP";
    return memcmp(data, magic, strlen(magic)) == 0;
}

// Returns the decompressed copy (from heap 4), or data itself if it is not
// compressed.
extern "C" void* fn_800248C8(const u8* data, int size) {
    sBits = 0;
    sBitCount = 0;
    if (!IsCompressed(data)) {
        return (void*)data;
    }
    sInSize = size;
    sIn = data + 8;
    size = *(int*)(data + 4); // now the decompressed size
    sOut = (u8*)fn_800182A8(4, size);
    if (sOut == 0) {
        return 0;
    }
    sInPos = 0;
    sOutPos = 0;
    Decode();
    if (sOutPos != size) {
        while (true) {
        }
    }
    return sOut;
}
