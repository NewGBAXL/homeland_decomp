// main.dol 0x80007CF4-0x800081BC: Color's constructor and colour
// interpolation: between two colours, and along a list of keyed colours
// (ending with a negative key). The REL sources call fn_80007D08 and
// fn_80007F40 by address. Other names are guesses. Draft: the original
// keeps the result colour in memory (zeroed byte by byte, copied out as a
// word), and mwcc emits fn_800080C4 before the two functions that use
// Color's implicit assignment.

// A colour at a key position.
struct ColorKey {
    /* 0x0 */ f32 t; // negative: the end of the list
    /* 0x4 */ Color color;

    bool IsValid() const { return t >= 0.0f; }
};

extern "C" {
void fn_80007D08(Color* out, Color a, Color b, f32 t);
void fn_80007F40(Color* out, const ColorKey* keys, f32 t);
f32 fn_800080C4(const ColorKey* keys);
}

Color::Color(u8 r, u8 g, u8 b, u8 a) {
    this->r = r;
    this->g = g;
    this->b = b;
    this->a = a;
}

static inline void Clear(Color* c) {
    c->r = 0;
    c->g = 0;
    c->b = 0;
    c->a = 0;
}

static inline u8 LerpChannel(u8 a, u8 b, f32 t) {
    f32 v = (f32)a + t * ((f32)b - (f32)a);
    v = v < 255.0f ? v : 255.0f;
    v = v > 0.0f ? v : 0.0f;
    return (int)v;
}

// The colour t of the way from a to b.
extern "C" void fn_80007D08(Color* out, Color a, Color b, f32 t) {
    Color c;
    Clear(&c);
    c.r = LerpChannel(a.r, b.r, t);
    c.g = LerpChannel(a.g, b.g, t);
    c.b = LerpChannel(a.b, b.b, t);
    c.a = LerpChannel(a.a, b.a, t);
    *out = c;
}

// The colour at t (0 to 1) along keys.
extern "C" void fn_80007F40(Color* out, const ColorKey* keys, f32 t) {
    if (!(keys[0].t >= 0.0f)) {
        while (true) {
        }
    }
    f32 f = 0.0f;
    int i = 0;
    if (t > keys[0].t) {
        for (;; i++) {
            f32 next = keys[i + 1].t;
            if (next < 0.0f) {
                break;
            }
            if (t < next) {
                f = (t - keys[i].t) / (next - keys[i].t);
                break;
            }
        }
    }
    if (!(f >= 0.0f)) {
        while (true) {
        }
    }
    if (!(f < 1.0f)) {
        while (true) {
        }
    }
    Color c;
    c.r = 0;
    c.g = 0;
    c.b = 0;
    c.a = 0;
    if (f == 0.0f) {
        c = keys[i].color;
    } else {
        Color tmp;
        fn_80007D08(&tmp, keys[i].color, keys[i + 1].color, f);
        c = tmp;
    }
    *out = c;
}

// The key position of the end of the list (the last key's).
extern "C" f32 fn_800080C4(const ColorKey* keys) {
    f32 t = keys[0].t;
    int i = 0;
    while (keys[i].IsValid()) {
        t = keys[i].t;
        i++;
    }
    return t;
}
