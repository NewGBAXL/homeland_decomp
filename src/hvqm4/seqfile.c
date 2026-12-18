/*
 * The HVQM4 player's streaming DVD reader (Hudson Soft middleware), as linked
 * into start.rel: a 0x210000-byte ring buffer filled by 0x18000-byte async
 * reads. Based on ShulkMaster/mk-da (CC0-1.0), commit
 * 3d6f17751309eb5e7cb5b6162c21360cbb5a35bf, src/movie/seqfile.c (names from
 * there); Homeland's version reports the drive status under disabled
 * interrupts, has a second stop flag and allocates through HVQM4Alloc.
 */
#include <dolphin/dvd.h>
#include <dolphin/os.h>
#include "hvqm4buf.h"

typedef struct HVQM4PlayerEx HVQM4PlayerEx;
typedef void (*SeqFileCallback)(HVQM4PlayerEx*, s32, s32);

typedef struct SeqFile {
  DVDFileInfo info;
  void* raw;
  u8* buffer;
  u8* cursor;
  u8* limit;
  volatile s32 status;
  u32 length;
  volatile u32 pos;
  volatile u32 readEnd;
  u8* readDest;
  volatile u32 loaded;
  volatile s32 state; /* 0: reading, 1: idle, 2: at the end, -1: error */
  s32 seeking;
  SeqFileCallback callback;
  HVQM4PlayerEx* player;
  s32 argument;
} SeqFile;

static s32 cancel_request;
static s32 shutdown_request;

static void callback(s32 result, DVDFileInfo* fileInfo);
s32 SeqFileRead(void* arg0, u32 count, SeqFile* file);

static void fstat_update(SeqFile* file);

static inline void fstat_update_inline(SeqFile* file)
{
  s32 status;
  BOOL enabled = OSDisableInterrupts();
  status = DVDGetCommandBlockStatus(&file->info.cb);
  if (file->callback != NULL) {
    file->callback(file->player, file->argument, status);
  }
  if (status == file->status) {
    OSRestoreInterrupts(enabled);
    return;
  }
  file->status = status;
  OSRestoreInterrupts(enabled);
}


static inline s32 fread_entry(SeqFile* file)
{
  s32 result = 0;
  if (file->seeking != 0) {
    file->state = 1;
  } else if (file->loaded >= file->length) {
    file->state = 2;
  } else {
    u32 windowEnd = file->pos;
    windowEnd /= 0x18000;
    windowEnd *= 0x18000;
    windowEnd += 0x210000;
    if (file->loaded >= windowEnd) {
      file->state = 1;
    } else {
      u32 length = file->length;
      length -= file->loaded;
      if (length > 0x18000) {
        length = 0x18000;
      } else {
        length += 0x1f;
        length &= ~0x1f;
      }
      {
        u32 offset = file->loaded;
        offset %= 0x210000;
        file->readDest = file->buffer + offset;
      }
      file->readEnd = file->loaded + length;
      file->state = 0;
      if (!DVDReadAsyncPrio(&file->info, file->readDest, length, file->loaded, callback, 2)) {
        file->state = -1;
        result = 0;
      } else {
        result = 1;
      }
    }
  }
  return result;
}

void SeqFileClrCancel(void)
{
  cancel_request = 0;
}

s32 SeqFileGetDvdStatus(SeqFile* file)
{
  return DVDGetCommandBlockStatus(&file->info.cb);
}

u32 SeqFileGetPos(SeqFile* file)
{
  return file->pos;
}

s32 SeqFileSeek(SeqFile* file, u32 pos)
{
  u32 start;
  if (file->state == -1) {
    return 0;
  }
  if (pos == file->pos) {
    return 1;
  }
  if (file->loaded > pos && pos >= file->pos) {
    s32 count = pos - file->pos;
    return SeqFileRead(0, count, file) == count;
  }
  file->seeking = 1;
  while (file->state == 0) {
    fstat_update_inline(file);
  }
  file->seeking = 0;
  start = (pos / 0x18000) * 0x18000;
  file->cursor = file->buffer + start % 0x210000;
  file->pos = start;
  file->readEnd = 0;
  file->loaded = start;
  if (file->state == 2) {
    file->state = 1;
  }
  {
    s32 rest = pos - start;
    if (rest != SeqFileRead(0, rest, file)) {
      return 0;
    }
  }
  return 1;
}

s32 SeqFileRead(void* arg0, u32 count, SeqFile* file)
{
  u8* destination = arg0;
  s32 total = 0;
  s32 amount;
  while (total < (s32)count) {
    amount = file->loaded - file->pos;
    if (amount > (s32)count - total) {
      amount = (s32)count - total;
    }
    fstat_update_inline(file);
    if (file->state == 1) {
      fread_entry(file);
    }
    if (file->state == -1) {
      return -1;
    }
    if (shutdown_request || cancel_request) {
      DVDCancel(&file->info.cb);
      amount = 0;
    }
    if (amount > 0) {
      if (destination == 0) {
        u8* cursor = file->cursor;
        u8* base;
        u8* limit = file->limit;
        cursor += amount;
        base = file->buffer;
        if (cursor >= limit) {
          cursor = base + (cursor - limit);
        }
        file->cursor = cursor;
      } else {
        u8* cursor;
        u8* base;
        u8* limit;
        u8* end = destination + amount;
        cursor = file->cursor;
        base = file->buffer;
        limit = file->limit;
        while (destination < end) {
          u8 value = *cursor++;
          *destination++ = value;
          if (cursor == limit) {
            cursor = base;
          }
        }
        file->cursor = cursor;
      }
      total += amount;
      file->pos += amount;
    }
  }
  if (file->state == 1) {
    fread_entry(file);
  }
  if (file->state == -1) {
    return -1;
  }
  fstat_update_inline(file);
  return total;
}

s32 SeqFileCheckBusy(SeqFile* file)
{
  fstat_update_inline(file);
  if (file->state == 0) {
    return 1;
  }
  return 0;
}

s32 SeqFileClose(SeqFile* file)
{
  fstat_update_inline(file);
  while (file->state == 0) {
    if (shutdown_request || cancel_request) {
      DVDCancel(&file->info.cb);
    }
    fstat_update_inline(file);
  }
  DVDClose(&file->info);
  HVQM4Free(file->raw);
  HVQM4Free(file);
  return !shutdown_request;
}

SeqFile* SeqFileOpen(const char* filename, SeqFileCallback callbackArg, HVQM4PlayerEx* player, s32 argument)
{
  SeqFile* file;
  u32* p;
  u32* end;
  if (shutdown_request || cancel_request) {
    return 0;
  }
  file = HVQM4Alloc(0x80);
  if (file == 0) {
    return 0;
  }
  if ((file->raw = HVQM4Alloc(0x210080)) == 0) {
    HVQM4Free(file);
    return 0;
  }
  file->buffer = (u8*)(((u32)file->raw + 0x40) & ~0x3f);
  end = (u32*)(file->buffer + 0x210000);
  for (p = (u32*)file->buffer; p < end; p++) {
    *p = 0;
  }
  DCFlushRange(file->buffer, 0x210000);
  if (!DVDOpen((char*)filename, &file->info)) {
    HVQM4Free(file->raw);
    HVQM4Free(file);
    return 0;
  }
  file->cursor = file->buffer;
  file->limit = file->buffer + 0x210000;
  file->status = 0;
  file->length = file->info.length;
  file->pos = 0;
  file->readEnd = 0;
  file->loaded = 0;
  file->state = 1;
  file->seeking = 0;
  file->length = file->info.length;
  file->callback = callbackArg;
  file->player = player;
  file->argument = argument;
  if (!fread_entry(file)) {
    HVQM4Free(file->raw);
    HVQM4Free(file);
    return 0;
  }
  fstat_update_inline(file);
  return file;
}

#pragma auto_inline off
static void fstat_update(SeqFile* file)
{
  s32 status;
  BOOL enabled = OSDisableInterrupts();
  status = DVDGetCommandBlockStatus(&file->info.cb);
  if (file->callback != NULL) {
    file->callback(file->player, file->argument, status);
  }
  if (status == file->status) {
    OSRestoreInterrupts(enabled);
    return;
  }
  file->status = status;
  OSRestoreInterrupts(enabled);
}
#pragma auto_inline reset

static void callback(s32 result, DVDFileInfo* fileInfo)
{
  SeqFile* file = (SeqFile*)fileInfo;
  fstat_update(file);
  if (file->state != 0) {
    return;
  }
  if (result < 0) {
    file->state = -1;
    return;
  }
  if ((u32)result != (u32)(file->readEnd - file->loaded)) {
    return;
  }
  if (shutdown_request || cancel_request) {
    file->state = -1;
    return;
  }
  file->loaded = file->readEnd;
  fread_entry(file);
}

void SeqFileSetShutdown(void)
{
  shutdown_request = 1;
}
