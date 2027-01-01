#ifndef TRANSFER_CLIENT_H
#define TRANSFER_CLIENT_H

#include <nds/ndstypes.h>
#include "transfer_save.h"

void TransferClient_Start(const TransferSave *save);
int TransferClient_Update(void);
void TransferClient_Stop(void);
void TransferClient_OpenHeap(void);
void TransferClient_CloseHeap(void);
void TransferClient_CommonInit(void *entry);
void TransferClient_OpenFiles(void);
void TransferClient_CloseFiles(void);
void TransferClient_OpenSound(void *code);
void TransferClient_CloseSound(void);
void TransferClient_OpenFont(void);
void TransferClient_CloseFont(void);
unsigned TransferClient_CharacterCode(unsigned unicode);
unsigned TransferClient_GetGlyphWidth(void *context, unsigned unicode);
void *TransferClient_AllocResources(unsigned size);
void TransferClient_ReleaseResources(void);
void *TransferClient_Alloc(unsigned heap, unsigned size, int clear, const char *file, unsigned line);
void TransferClient_Free(void *memory);
void TransferClient_CreateHeap(unsigned parent, unsigned child, unsigned size);
void TransferClient_InitAllocator(void *allocator, unsigned heap, int alignment);
void TransferClient_Resize(void *memory, unsigned size);
void TransferClient_DestroyHeap(unsigned heap);
int TransferClient_OpenArchive(void *file, unsigned index);
int TransferClient_OpenFile(void *file, const char *path);
int TransferClient_OpenMemory(void *file, const void *data, unsigned size);
int TransferClient_GetLCDPower(int *power);
int TransferClient_GetDateTime(void *date, void *time, void (*callback)(int, void *), void *argument);

#endif
