/*
 * The HVQM4 movie player (Hudson Soft middleware, "HVQM4PlayerEx.c"), as
 * linked into start.rel. Based on ShulkMaster/mk-da (CC0-1.0), commit
 * 3d6f17751309eb5e7cb5b6162c21360cbb5a35bf, src/hvqm4/HVQM4PlayerEx.c (API
 * names from there); Homeland's is a different version: its player struct
 * is larger, it streams through HVQM4Dvd.c and allocates through HVQM4Alloc.
 * Built with deferred inlining, so functions come out in reverse order.
 * Homeland's additions: a cancel flag (sPaused[0], cleared with
 * SeqFileClearCancel), looping (the thread restarts at the first GOP) and
 * an A/V sync in HVQM4PlayerExViRetrace that shortens or stretches the
 * frame time when video runs ahead of or behind audio.
 */
#include "hvqm4buf.h"
#include "hvqm4snd.h"
#include <dolphin/os.h>

typedef struct SeqFile SeqFile;
typedef struct HVQM4PlayerEx HVQM4PlayerEx;
typedef void (*SeqFileCallback)(HVQM4PlayerEx*, s32, s32);
SeqFile* SeqFileOpen(const char* filename, SeqFileCallback callback, HVQM4PlayerEx* player, s32 argument);
s32 SeqFileRead(void* dst, u32 count, SeqFile* file);
s32 SeqFileGetDvdStatus(SeqFile* file);
u32 SeqFileGetPos(SeqFile* file);
s32 SeqFileSeek(SeqFile* file, u32 pos);
s32 SeqFileCheckBusy(SeqFile* file);
s32 SeqFileClose(SeqFile* file);
void SeqFileClearCancel(void);
void SeqFileShutdown(void);

typedef struct SeqObj {
  void* ws;
  u16 frame_width;
  u16 frame_height;
  u8 h_samp;
  u8 v_samp;
} SeqObj;

typedef struct VideoInfo {
  u16 width;
  u16 height;
  u8 h_sampling_rate;
  u8 v_sampling_rate;
  u8 flags;   /* bits 0-1: interlaced; bit 0: the first field */
  u8 pad;
} VideoInfo;

extern char HVQM4_FILEVERSION[];
void HVQM4InitDecoder(void);
void HVQM4InitSeqObj(SeqObj* obj, VideoInfo* header);
u32 HVQM4BuffSize(SeqObj* obj);
void HVQM4SetBuffer(SeqObj* obj, void* buf);
void HVQM4DecodeIpic(SeqObj* obj, void* code, void* outbuf);
void HVQM4DecodePpic(SeqObj* obj, void* code, void* outbuf, void* ref1);
void HVQM4DecodeBpic(SeqObj* obj, void* code, void* outbuf, void* ref2, void* ref1);
u32 VIGetTvFormat(void);
u32 VIGetNextField(void);
void VIWaitForRetrace(void);
unsigned long strlen(const char* s);
int strncmp(const char* a, const char* b, unsigned long n);

typedef struct MovieHeader {
  u8 version[0x18];       /* 0x00 */
  u32 gops;               /* 0x18 */
  u8 streamInfo[8];       /* 0x1C */
  u32 frameTime;          /* 0x24 */
  u32 maxRecordSize;      /* 0x28 */
  u8 streamTail[4];       /* 0x2C */
  u32 sampleCount;        /* 0x30 */
  VideoInfo video;        /* 0x34 */
  HVQM4SoundInfo sound;   /* 0x3C */
} MovieHeader;

typedef struct MovieFrame {
  s32 valid;
  s32 ready;
  u32 timestamp;
  void* pixels;
  HVQM4BufvNode* node;
} MovieFrame;

typedef struct MovieGop {
  u32 previousSize;
  u32 dataSize;
  u32 videoRecords;
  u32 audioRecords;
  u32 flags;
} MovieGop;

typedef struct MovieRecord {
  u16 type;
  u16 format;
  u32 size;
} MovieRecord;

struct HVQM4PlayerEx {
  SeqFile* file;                 /* 0x000 */
  MovieHeader header;            /* 0x004 */
  SeqObj decoder;                /* 0x048 */
  s32 width;                     /* 0x054 */
  s32 height;                    /* 0x058 */
  s32 bufferCount;               /* 0x05C */
  void* work;                    /* 0x060 */
  HVQM4Bufv* video;              /* 0x064 */
  HVQM4Bufa* audio;              /* 0x068 */
  HVQM4SoundContext* sound;      /* 0x06C */
  s32 track;                     /* 0x070 */
  OSThread thread;               /* 0x078 */
  void* stack;                   /* 0x390 */
  u32 readSize;                  /* 0x394 */
  void* readBuffer;              /* 0x398 */
  s32 started;                   /* 0x39C */
  s32 executing;                 /* 0x3A0 */
  s32 buffering;                 /* 0x3A4 */
  s32 loop;                      /* 0x3A8 */
  u32 control;                   /* 0x3AC */
  s32 step;                      /* 0x3B0 */
  s32 skip;                      /* 0x3B4 */
  s32 wait;                      /* 0x3B8 */
  s32 drop;                      /* 0x3BC */
  s32 exit;                      /* 0x3C0 */
  u32 interlaced;                /* 0x3C4 */
  u32 field;                     /* 0x3C8 */
  u64 elapsed;                   /* 0x3D0 */
  u64 nextTime;                  /* 0x3D8 */
  u32 sync;                      /* 0x3E0: 0 even, 1 video ahead, 2 audio ahead */
  u32 frameTime;                 /* 0x3E4 */
  void (*startCallback)(HVQM4PlayerEx*, s32); /* 0x3E8 */
  s32 startArgument;             /* 0x3EC */
  u32 frameSize;                 /* 0x3F0 */
  MovieFrame* previous;          /* 0x3F4 */
  MovieFrame* current;           /* 0x3F8 */
  MovieFrame* next;              /* 0x3FC */
  MovieFrame frames[3];          /* 0x400 */
  s32 displayCount;              /* 0x43C */
  s32 sendCount;                 /* 0x440 */
  s32 missedFrames;              /* 0x444 */
  u8 _448[0x460 - 0x448];        /* 0x448 */
};

static u32 field_time = 16683;
static s32 sPaused[2];
static volatile s32 lib_link_counter;
static s32 shutdown_request;

static s32 _HVQM4PlayerExClose(HVQM4PlayerEx* player, s32* error);
static void* _HVQM4PlayerExThread(void* argument);
static s32 gop_decode(HVQM4PlayerEx* player, const MovieGop* gop);
static s32 decv_decode(HVQM4PlayerEx* player, u16 type, u32* payload);
static s32 decv_init(HVQM4PlayerEx* player, s32* error);
u32 HVQM4PlayerExSoundBufferSize(const u8* info, u32 samples, u32 frames);

s32 HVQM4PlayerExControlExit(HVQM4PlayerEx* player)
{
  player->exit = 1;
  player->skip = 1;
  return 1;
}

s32 HVQM4PlayerExControlCheckNormal(HVQM4PlayerEx* player)
{
  return player->control == 0;
}

#pragma push
#pragma dont_inline on
u32 HVQM4PlayerExGetSoundFormat(HVQM4PlayerEx* player)
{
  return ((u8*)&player->header)[0x3F] & 0xF;
}
#pragma pop

HVQM4BufaNode* HVQM4PlayerExBufaGetSend(HVQM4PlayerEx* player)
{
  HVQM4BufaNode* node;
  HVQM4BufaNode* next;
  if (player->buffering || !player->started) {
    return NULL;
  }
  if (player->audio == NULL) {
    return NULL;
  }
  if (shutdown_request) {
    while ((node = HVQM4BufaGetSend(player->audio)) != NULL) {
      HVQM4BufaSetFree(player->audio, node);
    }
  } else {
    node = HVQM4BufaGetSend(player->audio);
    if (node != NULL && player->drop) {
      while ((next = HVQM4BufaGetSend(player->audio)) != NULL) {
        HVQM4BufaSetFree(player->audio, node);
        node = next;
      }
    }
  }
  return node;
}

void HVQM4PlayerExBufaSetFree(HVQM4PlayerEx* player, HVQM4BufaNode* node)
{
  HVQM4BufaSetFree(player->audio, node);
}

u32 HVQM4PlayerExBufaGetSize(HVQM4BufaNode* node)
{
  return node->size;
}

void* HVQM4PlayerExBufaGetBuff(HVQM4BufaNode* node)
{
  return node->data;
}

HVQM4BufvNode* HVQM4PlayerExBufvGetDisp(HVQM4PlayerEx* player)
{
  HVQM4BufvNode* node;
  HVQM4BufvNode* next;
  if (player->buffering) {
    return NULL;
  }
  if (shutdown_request || player->exit || sPaused[0]) {
    while ((node = HVQM4BufvGetDisp(player->video)) != NULL) {
      node->refCount = 0;
    }
  } else {
    node = HVQM4BufvGetDisp(player->video);
    if (node != NULL && player->drop) {
      while ((next = HVQM4BufvGetDisp(player->video)) != NULL) {
        node->refCount = 0;
        node = next;
      }
    }
    if (node == NULL) {
      player->missedFrames++;
    }
  }
  return node;
}

void HVQM4PlayerExBufvSetBusyFlag(HVQM4BufvNode* node, s32 busy)
{
  node->refCount = busy;
}

void* HVQM4PlayerExBufvGetBuff(HVQM4BufvNode* node)
{
  return node->data;
}

s32 HVQM4PlayerExGetHeight(HVQM4PlayerEx* player)
{
  return player->height;
}

s32 HVQM4PlayerExGetWidth(HVQM4PlayerEx* player)
{
  return player->width;
}

s32 HVQM4PlayerExCheckExecute(HVQM4PlayerEx* player)
{
  return player->executing;
}

s32 HVQM4PlayerExStart(HVQM4PlayerEx* player)
{
  OSResumeThread(&player->thread);
  return 1;
}

s32 HVQM4PlayerExClose(HVQM4PlayerEx* player, s32* error)
{
  void* result;
  s32 success = 1;
  OSJoinThread(&player->thread, &result);
  if (!_HVQM4PlayerExClose(player, error)) {
    success = 0;
  }
  if (shutdown_request) {
    if (error != NULL) {
      *error = 13;
    }
    success = 0;
  }
  return success;
}

void HVQM4PlayerExSetLoop(HVQM4PlayerEx* player, s32 loop)
{
  player->loop = loop;
}

#pragma push
#pragma dont_inline on
HVQM4PlayerEx* HVQM4PlayerExCreate(const char* filename, s32 buffers, s32 priority,
                                   u32 stackSize, s32 field, SeqFileCallback callback,
                                   s32 callbackArgument, s32* error)
{
  s32 localError;
  BOOL enabled;
  HVQM4PlayerEx* player;
  u32 size;
  s32 success;
  enabled = OSDisableInterrupts();
  sPaused[0] = 0;
  SeqFileClearCancel();
  OSRestoreInterrupts(enabled);
  if (error == NULL) {
    error = &localError;
  }
  if (shutdown_request) {
    *error = 13;
    return NULL;
  }
  enabled = OSDisableInterrupts();
  lib_link_counter++;
  OSRestoreInterrupts(enabled);
  switch (VIGetTvFormat()) {
  case 0:
    field_time = 16683;
    break;
  case 2:
    field_time = 16683;
    break;
  case 1:
    field_time = 20000;
    break;
  }
  player = HVQM4Alloc(sizeof(HVQM4PlayerEx));
  if (player == NULL) {
    *error = 1;
    enabled = OSDisableInterrupts();
    if (lib_link_counter > 0) {
      lib_link_counter--;
    }
    OSRestoreInterrupts(enabled);
    return NULL;
  }
  player->file = NULL;
  player->work = NULL;
  player->audio = NULL;
  player->video = NULL;
  player->sound = NULL;
  player->track = 0;
  player->stack = NULL;
  player->readBuffer = NULL;
  player->readSize = 0;
  player->bufferCount = buffers;
  player->startCallback = NULL;
  player->startArgument = 0;
  player->sync = 0;
  player->control = 0;
  player->step = 0;
  player->skip = 0;
  player->wait = 0;
  player->drop = 0;
  player->missedFrames = 0;
  if ((player->file = SeqFileOpen(filename, callback, player, callbackArgument)) == NULL) {
    _HVQM4PlayerExClose(player, NULL);
    if (sPaused[0]) {
      *error = 14;
    } else {
      *error = 2;
    }
    return NULL;
  }
  if (SeqFileRead(&player->header, 0x44, player->file) <= 0) {
    _HVQM4PlayerExClose(player, NULL);
    if (sPaused[0]) {
      *error = 14;
    } else {
      *error = 3;
    }
    return NULL;
  }
  if (strncmp(HVQM4_FILEVERSION, (char*)&player->header, strlen(HVQM4_FILEVERSION))) {
    _HVQM4PlayerExClose(player, NULL);
    *error = 4;
    return NULL;
  }
  player->interlaced = 0;
  player->field = 1;
  if (player->header.video.flags & 3) {
    if ((VIGetTvFormat() == 0 || VIGetTvFormat() == 2) &&
        (player->header.frameTime == 33366 || player->header.frameTime == 33367)) {
      player->interlaced = 1;
    }
    if (VIGetTvFormat() == 1 && player->header.frameTime == 40000) {
      player->interlaced = 1;
    }
  }
  if (player->interlaced == 1) {
    if (field == -1) {
      player->field = player->header.video.flags & 1;
    } else {
      player->field = field;
    }
  }
  HVQM4InitDecoder();
  HVQM4InitSeqObj(&player->decoder, &player->header.video);
  player->width = player->decoder.frame_width;
  player->height = player->decoder.frame_height;
  if ((player->work = HVQM4Alloc((HVQM4BuffSize(&player->decoder) + 31) & ~31)) == NULL) {
    _HVQM4PlayerExClose(player, NULL);
    *error = 5;
    return NULL;
  }
  HVQM4SetBuffer(&player->decoder, player->work);
  if (!decv_init(player, error)) {
    _HVQM4PlayerExClose(player, NULL);
    return NULL;
  }
  if (player->header.sound.sampleRate == 0 && player->header.sound.channels == 0) {
    success = 1;
  } else if ((player->sound = HVQM4DecSoundCreate(&player->header.sound)) == NULL) {
    *error = 11;
    success = 0;
  } else {
    u32 samples = HVQM4PlayerExSoundBufferSize((u8*)player->sound, player->header.sampleCount,
                                               HVQM4PlayerExGetSoundFormat(player) + 1);
    if (samples == 0) {
      samples = player->header.sound.sampleRate;
      samples *= player->header.frameTime;
      samples = (samples / 1000000 + 64) * 4 & ~127;
    } else {
      samples = (samples + 64) & ~31;
    }
    player->audio = HVQM4BufaCreate(samples, player->bufferCount * 2);
    if (player->audio == NULL) {
      *error = 10;
      success = 0;
    } else {
      success = 1;
    }
  }
  if (!success) {
    _HVQM4PlayerExClose(player, NULL);
    return NULL;
  }
  stackSize = (stackSize + 31) & ~31;
  if ((player->stack = HVQM4Alloc(stackSize)) == NULL) {
    _HVQM4PlayerExClose(player, NULL);
    *error = 6;
    return NULL;
  }
  if (player->header.maxRecordSize <= player->readSize) {
    success = 1;
  } else {
    size = (player->header.maxRecordSize + 32767) & ~32767;
    if (player->readBuffer != NULL) {
      HVQM4Free(player->readBuffer);
      player->readBuffer = NULL;
      player->readSize = 0;
    }
    player->readBuffer = HVQM4Alloc(size);
    if (player->readBuffer == NULL) {
      success = 0;
    } else {
      player->readSize = size;
      success = 1;
    }
  }
  if (!success) {
    _HVQM4PlayerExClose(player, NULL);
    *error = 7;
    return NULL;
  }
  if (!OSCreateThread(&player->thread, _HVQM4PlayerExThread, player,
                      (u8*)player->stack + stackSize, stackSize, priority, 0)) {
    _HVQM4PlayerExClose(player, NULL);
    *error = 8;
    return NULL;
  }
  player->started = 0;
  player->executing = 1;
  player->buffering = 1;
  return player;
}
#pragma pop

static s32 _HVQM4PlayerExClose(HVQM4PlayerEx* player, s32* error)
{
  s32 success = 1;
  BOOL enabled;
  if (player->readBuffer != NULL) {
    HVQM4Free(player->readBuffer);
    player->readBuffer = NULL;
    player->readSize = 0;
  }
  if (player->file != NULL) {
    if (SeqFileGetDvdStatus(player->file) == -1) {
      if (error != NULL) {
        *error = 12;
      }
      success = 0;
    }
    SeqFileClose(player->file);
    player->file = NULL;
  }
  if (player->work != NULL) {
    HVQM4Free(player->work);
    player->work = NULL;
  }
  if (player->video != NULL) {
    HVQM4BufvClose(player->video);
    player->video = NULL;
  }
  if (player->audio != NULL) {
    HVQM4BufaClose(player->audio);
    player->audio = NULL;
  }
  if (player->sound != NULL) {
    HVQM4DecSoundClose(player->sound);
    player->sound = NULL;
  }
  if (player->stack != NULL) {
    HVQM4Free(player->stack);
    player->stack = NULL;
  }
  HVQM4Free(player);
  enabled = OSDisableInterrupts();
  if (lib_link_counter > 0) {
    lib_link_counter--;
  }
  OSRestoreInterrupts(enabled);
  return success;
}

static void* _HVQM4PlayerExThread(void* argument)
{
  HVQM4PlayerEx* player = argument;
  u32 count = player->header.gops;
  u32 index;
  u32 start;
  MovieGop gop;
  player->frameTime = player->header.frameTime;
  player->elapsed = 0;
  player->nextTime = 0;
  player->exit = 0;
  start = SeqFileGetPos(player->file);
  do {
    SeqFileSeek(player->file, start);
    index = 0;
    while (index < count && !player->exit && !shutdown_request && !sPaused[0]) {
      u32 pos = SeqFileGetPos(player->file);
      u32 end;
      u32 previous;
      s32 control;
      if (SeqFileRead(&gop, sizeof(gop), player->file) <= 0) {
        break;
      }
      control = player->control;
      end = sizeof(gop);
      previous = pos - gop.previousSize;
      end += pos + gop.dataSize;
      if (!gop_decode(player, &gop)) {
        break;
      }
      switch (control) {
      case 4:
        if (index == 0) {
          player->control = 2;
          SeqFileSeek(player->file, pos);
        } else {
          SeqFileSeek(player->file, previous);
          index--;
        }
        break;
      case 3:
        if (index + 1 == count) {
          player->control = 2;
          SeqFileSeek(player->file, pos);
        } else {
          SeqFileSeek(player->file, end);
          index++;
        }
        break;
      case 2:
        {
          BOOL enabled;
          SeqFileSeek(player->file, pos);
          enabled = OSDisableInterrupts();
          player->wait++;
          OSRestoreInterrupts(enabled);
          while (1) {
            if (player->wait <= 0) {
              break;
            }
            if (shutdown_request || sPaused[0] || player->exit) {
              player->wait = 0;
              break;
            }
            VIWaitForRetrace();
          }
        }
        break;
      default:
        SeqFileSeek(player->file, end);
        index++;
        break;
      }
    }
  } while (player->loop && !player->exit && !shutdown_request && !sPaused[0]);
  if (player->current->ready == 1) {
    player->current->ready = 0;
    player->current->node->refCount = 1;
    HVQM4BufvSetDisp(player->video, player->current->node);
  } else if (player->previous->ready == 1) {
    player->previous->ready = 0;
    player->previous->node->refCount = 1;
    HVQM4BufvSetDisp(player->video, player->previous->node);
  } else if (player->previous->ready == 0 && player->current->ready == 0 && player->next->ready == 1) {
    player->next->ready = 0;
    player->next->node->refCount = 1;
    HVQM4BufvSetDisp(player->video, player->next->node);
  }
  player->displayCount = HVQM4BufvGetDispNums(player->video);
  if (player->audio == NULL) {
    player->sendCount = 0;
  } else {
    player->sendCount = HVQM4BufaGetSendNums(player->audio);
  }
  player->buffering = 0;
  if (player->started) {
    while (HVQM4BufvChkDisp(player->video) != NULL) {
    }
    if (player->audio != NULL) {
      while (HVQM4BufaChkSend(player->audio) != NULL) {
      }
    }
  }
  player->started = 0;
  while (SeqFileCheckBusy(player->file) && !shutdown_request && !sPaused[0]) {
  }
  player->executing = 0;
  return NULL;
}

static s32 gop_decode(HVQM4PlayerEx* player, const MovieGop* gop)
{
  MovieRecord record;
  u32 size;
  u32* payload;
  u32 count;
  u32 index;
  u32 recordSize;
  u16 format;
  BOOL success;
  HVQM4BufvNode* video;
  HVQM4BufaNode* audio;
  if (player->exit || sPaused[0]) {
    player->skip = 1;
  }
  if (player->control == 4U) {
    player->skip = 1;
  } else if (player->control == 3U) {
    player->skip = 1;
  } else if (player->control == 2U) {
    player->skip = 1;
  } else {
    player->skip = 0;
  }
  index = 0;
  count = gop->videoRecords + gop->audioRecords;
  while (index < count) {
    index++;
    if (shutdown_request) {
      return 0;
    }
    if (sPaused[0]) {
      return 0;
    }
    if (SeqFileRead(&record, sizeof(record), player->file) <= 0) {
      return 0;
    }
    recordSize = record.size;
    if (recordSize <= player->readSize) {
      success = 1;
    } else {
      size = (recordSize + 32767) & ~32767;
      if (player->readBuffer != NULL) {
        HVQM4Free(player->readBuffer);
        player->readBuffer = NULL;
        player->readSize = 0;
      }
      player->readBuffer = HVQM4Alloc(size);
      if (player->readBuffer == NULL) {
        success = 0;
      } else {
        player->readSize = size;
        success = 1;
      }
    }
    if (!success) {
      return 0;
    }
    payload = player->readBuffer;
    if (SeqFileRead(payload, recordSize, player->file) <= 0) {
      return 0;
    }
    format = record.format;
    if (record.type == 1) {
      while ((video = HVQM4BufvGetFree(player->video)) == NULL) {
        player->buffering = 0;
        if (player->executing && player->elapsed == 0 && !SeqFileCheckBusy(player->file)) {
          player->elapsed = 1;
          player->started = 1;
          if (player->startCallback != NULL) {
            player->startCallback(player, player->startArgument);
          }
        }
      }
      HVQM4BufvSetFree(player->video, player->current->node);
      player->current->node = video;
      player->current->pixels = video->data;
      if (!decv_decode(player, format, payload)) {
        return 0;
      }
      if (player->current->ready == 1) {
        player->current->ready = 0;
        player->current->node->refCount = 1;
        HVQM4BufvSetDisp(player->video, player->current->node);
      } else if (player->previous->ready == 1) {
        player->previous->ready = 0;
        player->previous->node->refCount = 1;
        HVQM4BufvSetDisp(player->video, player->previous->node);
      } else if (player->previous->ready == 0 && player->current->ready == 0 && player->next->ready == 1) {
        player->next->ready = 0;
        player->next->node->refCount = 1;
        HVQM4BufvSetDisp(player->video, player->next->node);
      }
    } else if (record.type == 0) {
      while (1) {
        audio = HVQM4BufaGetFree(player->audio);
        if (audio != NULL) {
          break;
        }
        if (shutdown_request) {
          goto record_done;
        }
        VIWaitForRetrace();
      }
      {
        u32 samples = payload[0];
        void* output = audio->data;
        audio->size = samples * 4;
        HVQM4DecSoundDecode(player->sound, (HVQM4SoundFrameHeader*)&record, samples, (u8*)(payload + 1), player->track, output);
        HVQM4BufaSetSend(player->audio, audio);
      }
    }
record_done:
    if (index >= 4 && !(index & 1) && player->skip) {
      break;
    }
    if (!(index & 1)) {
      if (!player->step && player->control == 1U) {
        BOOL enabled = OSDisableInterrupts();
        player->wait++;
        OSRestoreInterrupts(enabled);
        while (1) {
          if (player->wait <= 0) {
            break;
          }
          if (shutdown_request || sPaused[0] || player->exit) {
            player->wait = 0;
            break;
          }
          VIWaitForRetrace();
        }
      }
      player->step = 0;
    }
  }
  return 1;
}

static s32 decv_decode(HVQM4PlayerEx* player, u16 type, u32* payload)
{
  u32 timestamp = payload[0];
  MovieFrame* frame;
  if (type != 0x30) {
    frame = player->previous;
    player->previous = player->next;
    player->next = frame;
    player->next->valid = 0;
  }
  if ((type == 0x20 && !player->previous->valid) ||
      (type == 0x30 && !player->previous->valid && !player->next->valid)) {
    return 0;
  }
  switch (type) {
  case 0x10:
    HVQM4DecodeIpic(&player->decoder, payload + 1, player->current->pixels);
    player->current->valid = 1;
    player->current->ready = 1;
    player->current->timestamp = timestamp;
    break;
  case 0x20:
    HVQM4DecodePpic(&player->decoder, payload + 1, player->current->pixels, player->previous->pixels);
    player->current->valid = 1;
    player->current->ready = 1;
    player->current->timestamp = timestamp;
    break;
  case 0x30:
    HVQM4DecodeBpic(&player->decoder, payload + 1, player->current->pixels, player->previous->pixels, player->next->pixels);
    player->current->valid = 1;
    player->current->ready = 1;
    player->current->timestamp = timestamp;
    break;
  default:
    return 0;
  }
  if (type != 0x30) {
    frame = player->current;
    player->current = player->next;
    player->next = frame;
  }
  return 1;
}

static s32 decv_init(HVQM4PlayerEx* player, s32* error)
{
  u32 sampling = player->decoder.h_samp * player->decoder.v_samp;
  u32 pixels = player->decoder.frame_width * player->decoder.frame_height;
  player->frameSize = pixels * (sampling + 2) / sampling;
  player->video = HVQM4BufvCreate(player->frameSize, player->bufferCount);
  if (player->video == NULL) {
    *error = 9;
    return 0;
  }
  if ((player->frames[0].node = HVQM4BufvGetFree(player->video)) == NULL) {
    OSPanic("HVQM4PlayerEx.c", 309, "decv_open(), buff[0].bufv set error !\n");
    *error = 9;
    return 0;
  }
  if ((player->frames[1].node = HVQM4BufvGetFree(player->video)) == NULL) {
    OSPanic("HVQM4PlayerEx.c", 314, "decv_open(), buff[1].bufv set error !\n");
    *error = 9;
    return 0;
  }
  if ((player->frames[2].node = HVQM4BufvGetFree(player->video)) == NULL) {
    OSPanic("HVQM4PlayerEx.c", 319, "decv_open(), buff[2].bufv set error !\n");
    *error = 9;
    return 0;
  }
  player->frames[0].valid = 0;
  player->frames[0].ready = -1;
  player->frames[1].valid = 0;
  player->frames[1].ready = -1;
  player->frames[2].valid = 0;
  player->frames[2].ready = -1;
  player->frames[0].pixels = player->frames[0].node->data;
  player->frames[1].pixels = player->frames[1].node->data;
  player->frames[2].pixels = player->frames[2].node->data;
  player->previous = &player->frames[0];
  player->current = &player->frames[1];
  player->next = &player->frames[2];
  return 1;
}

s32 HVQM4PlayerExViRetrace(HVQM4PlayerEx* player)
{
  if (!player->started) {
    return 0;
  }
  if (player->buffering) {
    return 0;
  }
  if (player->interlaced == 1) {
    if (player->field == VIGetNextField()) {
      player->elapsed += player->frameTime;
    }
  } else {
    player->elapsed += field_time;
  }
  if (player->elapsed >= player->nextTime) {
    if (player->interlaced == 0 && player->control == 0 && player->audio != NULL) {
      s32 disp = HVQM4BufvGetDispNums(player->video);
      s32 send = HVQM4BufaGetSendNums(player->audio);
      s32 diff = disp - send;
      if (send <= 1 || disp <= 1) {
        player->sync = 0;
      } else if (diff > 2) {
        player->sync = 1;
      } else if (diff < -2) {
        player->sync = 2;
      } else if (player->sync == 1 && diff <= 0) {
        player->sync = 0;
      } else if (player->sync == 2 && diff >= 0) {
        player->sync = 0;
      }
      if (player->sync == 0) {
        player->nextTime += player->frameTime;
      } else if (player->sync == 1) {
        player->nextTime += player->frameTime * 9 / 10;
      } else {
        player->nextTime += player->frameTime * 10 / 9;
      }
    } else {
      player->nextTime += player->frameTime;
    }
    return 1;
  }
  return 0;
}

s32 HVQM4PlayerExIsActive(void)
{
  return lib_link_counter > 0;
}

void HVQM4PlayerExShutdown(void)
{
  shutdown_request = 1;
  SeqFileShutdown();
}

/* The sound buffer size for samples samples of a stream (header at info). */
#pragma push
#pragma dont_inline on
u32 HVQM4PlayerExSoundBufferSize(const u8* info, u32 samples, u32 frames)
{
  u32 bits;
  u32 size;
  if (info == NULL) {
    return 0;
  }
  if (samples == 0) {
    return 0;
  }
  if (frames == 0) {
    return 0;
  }
  switch (*(u32*)(info + 0x20) & 0x7F) {
  case 0:
    bits = 4;
    break;
  case 1:
    bits = 16;
    break;
  case 4:
    bits = 8;
    break;
  default:
    bits = 4;
    break;
  }
  size = samples * 8 / bits;
  size += 2;
  size /= frames;
  if (info[0] == 1) {
    size *= 2;
  }
  size *= 2;
  size += 31;
  size &= ~31;
  if (*(u32*)(info + 0x20) & 0x80) {
    size *= 2;
  }
  return size;
}
#pragma pop
