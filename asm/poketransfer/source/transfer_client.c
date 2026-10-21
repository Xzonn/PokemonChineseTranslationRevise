#include <string.h>

#include "transfer_client.h"
#include "transfer_menu.h"

extern void *NativeHeap_Alloc(unsigned heap, unsigned size);
extern void *NativeHeap_AllocAtEnd(unsigned heap, unsigned size);
extern int NativeHeap_Create(unsigned parent, unsigned child, unsigned size);
extern void NativeHeap_Free(void *memory);
extern void NativeHeap_InitAllocator(void *allocator, unsigned heap, int alignment);
extern void NativeHeap_Resize(void *memory, unsigned size);
extern void NativeGetCurrentDateTime(void *date, void *time);
extern void NativeOS_Terminate(void) __attribute__((noreturn));
extern void NativeFS_InitFile(void *file);
extern int NativeFS_OpenFile(void *file, const char *path);
extern void NativeFS_InitArchive(void *archive);
extern int NativeFS_LoadArchive(void *archive, unsigned base, unsigned fat, unsigned fatSize, unsigned fnt, unsigned fntSize, void *read, void *write);
extern int NativeFS_UnloadArchive(void *archive);
extern int NativeFS_OpenFileDirect(void *file, void *archive, unsigned start, unsigned end, unsigned index);
extern u8 *NativeSound_GetSystem(void);
extern void *NativeSound_GetParam(unsigned parameter);
extern void NativeSound_Stop(void);
extern int NativeSound_LoadGroup(unsigned group);
extern void *NativeSoundHeap_Alloc(void *heap, unsigned size, void *callback, unsigned first, unsigned second);
extern int NativeSoundHeap_SaveState(void *heap);
extern void NativeSoundHeap_LoadState(void *heap, int level);

static u32 memoryArchive[23];
static void *soundHeap;
static int emptySoundState;
static int resourceHeapLevel;
static int *persistentSoundState;

typedef struct TransferAllocation {
    struct TransferAllocation *next;
    struct TransferAllocation **previous;
    unsigned heap;
} TransferAllocation;

static TransferAllocation *allocations;

#if defined(GAME_D) || defined(GAME_P)
extern volatile u16 NativeTP_Busy;

unsigned TransferClient_CheckTouchBusy(unsigned mask)
{
    return NativeTP_Busy & mask;
}
#endif

static unsigned NativeHeap(unsigned heap)
{
    unsigned id = heap & 0x7FFF;
    if (id == 95) {
        return MENU_HEAP_ID;
    }
    return id == 0 || id == 1 || id == 93 || id == 94 ? 91 : id;
}

void TransferClient_OpenHeap(void)
{
    if (!NativeHeap_Create(3, 91, 0xF8000)) {
        NativeOS_Terminate();
    }
    allocations = NULL;
}

void TransferClient_CloseHeap(void)
{
    TransferClient_DestroyHeap(93);
}

void TransferClient_OpenFiles(void)
{
    NativeFS_InitArchive(memoryArchive);
    if (!NativeFS_LoadArchive(memoryArchive, 0, 0, 0, 0, 0, NULL, NULL)) {
        NativeOS_Terminate();
    }
}

void TransferClient_CloseFiles(void)
{
    if (!NativeFS_UnloadArchive(memoryArchive)) {
        NativeOS_Terminate();
    }
}

void TransferClient_OpenSound(void *code)
{
#if defined(GAME_D) || defined(GAME_P)
    soundHeap = *(void **)(NativeSound_GetSystem() + 0x90);
    emptySoundState = *(int *)NativeSound_GetParam(22);
    persistentSoundState = NativeSound_GetParam(23);
#else
    soundHeap = *(void **)(NativeSound_GetSystem() + 0x94);
    emptySoundState = *(int *)NativeSound_GetParam(23);
    persistentSoundState = NativeSound_GetParam(24);
#endif
    NativeSound_Stop();
    NativeSoundHeap_LoadState(soundHeap, emptySoundState);
    void *memory = NativeSoundHeap_Alloc(soundHeap, 196608, NULL, 0, 0);
    if (!memory) {
        NativeOS_Terminate();
    }
    *(void **)((u8 *)code + 0xC44C) = memory;
    *(void **)((u8 *)code + 0xCBB4) = memory;
    resourceHeapLevel = NativeSoundHeap_SaveState(soundHeap);
    if (resourceHeapLevel < 0) {
        NativeOS_Terminate();
    }
}

void TransferClient_CloseSound(void)
{
    NativeSoundHeap_LoadState(soundHeap, emptySoundState);
    if (!NativeSound_LoadGroup(0)) {
        NativeOS_Terminate();
    }
    *persistentSoundState = NativeSoundHeap_SaveState(soundHeap);
    if (*persistentSoundState < 0) {
        NativeOS_Terminate();
    }
}

void *TransferClient_AllocResources(unsigned size)
{
    TransferClient_ReleaseResources();
    void *memory = NativeSoundHeap_Alloc(soundHeap, size, NULL, 0, 0);
    if (!memory) {
        NativeOS_Terminate();
    }
    return memory;
}

void TransferClient_ReleaseResources(void)
{
    NativeSoundHeap_LoadState(soundHeap, resourceHeapLevel);
}

void *TransferClient_Alloc(unsigned heap, unsigned size, int clear, const char *file, unsigned line)
{
    (void)file;
    (void)line;
    unsigned nativeHeap = NativeHeap(heap);
    unsigned allocationSize = size + sizeof(TransferAllocation);
    TransferAllocation *allocation = heap & 0x8000 ? NativeHeap_AllocAtEnd(nativeHeap, allocationSize) : NativeHeap_Alloc(nativeHeap, allocationSize);
    if (!allocation) {
        NativeOS_Terminate();
    }
    allocation->next = allocations;
    allocation->previous = &allocations;
    allocation->heap = nativeHeap;
    if (allocations) allocations->previous = &allocation->next;
    allocations = allocation;
    void *memory = allocation + 1;
    if (clear) {
        memset(memory, 0, size);
    }
    return memory;
}

void TransferClient_Free(void *memory)
{
    TransferAllocation *allocation = (TransferAllocation *)memory - 1;
    *allocation->previous = allocation->next;
    if (allocation->next) allocation->next->previous = allocation->previous;
    NativeHeap_Free(allocation);
}

void TransferClient_CreateHeap(unsigned parent, unsigned child, unsigned size)
{
    if (!NativeHeap_Create(NativeHeap(parent), NativeHeap(child), size)) {
        NativeOS_Terminate();
    }
}

void TransferClient_InitAllocator(void *allocator, unsigned heap, int alignment)
{
    if (alignment < 0) alignment = -alignment;
    if (heap & 0x8000) alignment = -alignment;
    NativeHeap_InitAllocator(allocator, NativeHeap(heap), alignment);
}

void TransferClient_Resize(void *memory, unsigned size)
{
    NativeHeap_Resize((TransferAllocation *)memory - 1, size + sizeof(TransferAllocation));
}

void TransferClient_DestroyHeap(unsigned heap)
{
    unsigned nativeHeap = NativeHeap(heap);
    TransferAllocation *allocation = allocations;
    while (allocation) {
        TransferAllocation *next = allocation->next;
        if (allocation->heap == nativeHeap) TransferClient_Free(allocation + 1);
        allocation = next;
    }
    NativeHeap_Destroy(nativeHeap);
}

int TransferClient_OpenArchive(void *file, unsigned index)
{
    char path[] = "/poketransfer/client/00.narc";
    unsigned position = sizeof("/poketransfer/client/") - 1;
    path[position] += index / 10;
    path[position + 1] += index % 10;
    NativeFS_InitFile(file);
    return NativeFS_OpenFile(file, path);
}

int TransferClient_OpenFile(void *file, const char *path)
{
    if (strncmp(path, "child_rom:", 10) == 0) {
        path += 10;
    }
    return NativeFS_OpenFile(file, path);
}

int TransferClient_OpenMemory(void *file, const void *data, unsigned size)
{
    return NativeFS_OpenFileDirect(file, memoryArchive, (unsigned)data, (unsigned)data + size, 0);
}

int TransferClient_GetLCDPower(int *power)
{
    if (power) *power = *(volatile u16 *)0x04000304 & 1;
    return 0;
}

int TransferClient_GetDateTime(void *date, void *time, void (*callback)(int, void *), void *argument)
{
    NativeGetCurrentDateTime(date, time);
    callback(0, argument);
    return 0;
}
