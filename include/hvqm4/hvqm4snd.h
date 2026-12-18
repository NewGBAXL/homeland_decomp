/* HVQM4 sound decoder types. Based on ShulkMaster/mk-da (CC0-1.0),
 * include/hvqm4snd.h; HVQM4SoundContext has Homeland's extra format word. */
#ifndef _HVQM4SND_H
#define _HVQM4SND_H

#include <dolphin/types.h>

typedef struct HVQM4SoundInfo {
  u8 channels;
  u8 unknown01;
  u8 format;
  u8 maxAudioTrack;
  u32 sampleRate;
} HVQM4SoundInfo;

typedef struct HVQM4AdpcmState {
  int sample;
  int index;
} HVQM4AdpcmState;

typedef struct HVQM4SoundContext {
  HVQM4SoundInfo info;        // _00
  HVQM4AdpcmState channel[3]; // _08
  u32 format;                 // _20, copy of info.format (Homeland)
} HVQM4SoundContext;

typedef struct HVQM4SoundFrameHeader {
  u16 recordType;
  u16 flags;
  u32 dataSize;
} HVQM4SoundFrameHeader;

void HVQM4DecodeAdpcmCh1(HVQM4AdpcmState* state, const u8* code, s16* out,
                       u32 flags, u32 samples, int track);
void HVQM4DecodeAdpcmCh2(HVQM4AdpcmState* state, const u8* code, s16* out,
                       u32 flags, u32 samples, int track);
void HVQM4DecodePcm16Ch1(const u8* code, u8* out, u32 flags, int samples,
                       int track);
void HVQM4DecodePcm16Ch2(const u8* code, u8* out, u32 flags, int samples,
                       int track);
void HVQM4DecodeAdp8xCh2(HVQM4AdpcmState* state, const u8* code, s16* out,
                       u32 flags, u32 samples, int track);
void* HVQM4Alloc(u32 size);
void HVQM4Free(void* ptr);
HVQM4SoundContext* HVQM4DecSoundCreate(const HVQM4SoundInfo* info);
int HVQM4DecSoundClose(HVQM4SoundContext* context);
int HVQM4DecSoundDecode(HVQM4SoundContext* context,
                       const HVQM4SoundFrameHeader* header, u32 samples,
                       const u8* code, int track, void* out);
u32 HVQM4DecSoundMaxDecodeSize(const u8* info, u32 samples, u32 tracks);

#endif
