// main.dol 0x8002A6D0-0x8002A8CC: the background music track: which one
// plays (0xFF: none) and at what volume. fn_8002A708 runs every frame from
// the task list (the REL sources name it by address). Names are guesses.

extern "C" {
u8 fn_80023DD4(void);                          // the disc needs attention
void fn_8002998C(int track, int fade);         // stops a track
void fn_80029868(int track, u8 volume, int fade, int arg); // starts a track
void fn_800297D8(int track, u8 volume, int fade); // sets a track's volume
void fn_8002A708(void);
}

static int sTrack = 0xFF;
static u8 sVolume;

void BGMInit() {
    sTrack = 0xFF;
    sVolume = 0;
}

void BGMFadeOut(int fade);

void BGMStop() {
    BGMFadeOut(0);
}

extern "C" void fn_8002A708(void) {
    if (fn_80023DD4()) {
        BGMFadeOut(0);
    }
}

void BGMPlay(int track, u8 volume, int fade) {
    if ((u32)track < 0x78) {
        if (track != sTrack) {
            fn_8002998C(sTrack, fade);
            fn_80029868(track, volume, fade, 0);
        } else if (volume != sVolume) {
            fn_800297D8(track, volume, fade);
        }
        sTrack = track;
        sVolume = volume;
    }
}

void BGMFadeOut(int fade) {
    if (sTrack != 0xFF) {
        fn_8002998C(sTrack, fade);
    }
    sTrack = 0xFF;
}
