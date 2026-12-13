#ifndef GEN5_DOWNLOAD_HOST_H
#define GEN5_DOWNLOAD_HOST_H

typedef struct
{
  unsigned int data[20];
  struct
  {
    void *buffer;
    unsigned int length;
  } read;
} FSFile;

void FS_InitFile(FSFile *file);
int FS_OpenFile(FSFile *file, const char *path);
int FS_CloseFile(FSFile *file);
int FS_SeekFile(FSFile *file, int offset, int whence);
unsigned int FS_GetLength(FSFile *file);
unsigned int FS_TellFile(FSFile *file);
int FSi_SendCommand(FSFile *file, unsigned int command, int synchronous);

static inline int FS_ReadFileAsync(FSFile *file, void *buffer, int length)
{
  file->read.buffer = buffer;
  file->read.length = length;
  file->data[4] = (unsigned int)&file->read;
  return FSi_SendCommand(file, 0, 0) ? length : -1;
}

#define FS_IsBusy(file) (((volatile FSFile *)(file))->data[3] & 1)
#define FS_GetResultCode(file) (((volatile FSFile *)(file))->data[5])

void *Native_AllocAligned32(unsigned short heap, unsigned int size, const char *file, unsigned short line);
void Native_FreeAligned32(void *memory);

static inline void *NNS_FndAllocFromExpHeapEx(void *heap, unsigned int size, int alignment)
{
  (void)alignment;
  return Native_AllocAligned32((unsigned int)heap, size, "mbp.c", 0);
}

static inline void NNS_FndFreeToExpHeap(void *heap, void *memory)
{
  (void)heap;
  Native_FreeAligned32(memory);
}
int WM_SetMPDataToPortEx(void (*callback)(void *), void *argument, const void *data,
                       unsigned short size, unsigned short destinations, unsigned short port,
                       unsigned short priority);
int WM_SetPortCallback(unsigned short port, void (*callback)(void *), void *argument);
unsigned int OS_DisableInterrupts(void);
unsigned int OS_RestoreInterrupts(unsigned int interrupts);

static inline void FS_CancelFile(FSFile *file)
{
  unsigned int interrupts = OS_DisableInterrupts();
  if (FS_IsBusy(file))
  {
    file->data[3] |= 2;
    ((unsigned int *)file->data[2])[5] |= 0x20;
  }
  OS_RestoreInterrupts(interrupts);
}

void Native_GetOwnerInfo(void *info);

static inline void OS_GetOwnerInfo(void *info)
{
  unsigned int native[21];
  unsigned char *source = (unsigned char *)native;
  unsigned char *target = info;
  unsigned int i;
  Native_GetOwnerInfo(native);
  for (i = 0; i < 24; i++)
    target[i] = source[i];
  for (i = 24; i < 78; i++)
    target[i] = source[i + 2];
  target[78] = source[82];
  target[79] = source[83];
}

int RTC_GetDate(void *date);
int RTC_GetTime(void *time);

#endif
