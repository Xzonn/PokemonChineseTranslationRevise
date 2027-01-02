#include <string.h>

#include "transfer_client.h"
#include "transfer_menu.h"
#include "transfer_protocol.h"
#include "transfer_save.h"
#include "transfer_wireless.h"

typedef struct TransferClientSource {
    TransferSave save;
    int ready;
    int result;
    u16 boxName[20];
    u16 checksums[4];
    u16 currentChecksums[4];
    unsigned checksumIndex;
    int saving;
    int saveResult;
    int firstConfirmed;
    int secondConfirmed;
    unsigned slotCount;
    unsigned itemCount;
    struct {
        unsigned box, slot;
        u32 record[136 / sizeof(u32)];
    } slots[6];
    u16 items[6];
    int changesApplied;
    u32 bagBackup[];
} TransferClientSource;

typedef struct TransferClientMessage {
    void (*receive)(unsigned, unsigned, const void *, void *);
    void *(*buffer)(unsigned, void *);
} TransferClientMessage;

typedef struct TransferClientApplication {
    int (*init)(void *, int *, void *, void *);
    int (*main)(void *, int *, void *, void *);
    int (*exit)(void *, int *, void *, void *);
} TransferClientApplication;

extern u8 OfficialClientBase[];
extern u8 OfficialCommon_Continue[];
extern void OfficialCommon_Update(void);
extern void OfficialCommon_Draw(void);
extern void OfficialCommon_VBlank(void);
extern void OfficialCommon_VBlankCallback(void);
extern void OfficialGraphics_EndFrame(void);
extern void OfficialSound_Init(void);
extern void OfficialFont_InitBuffer(unsigned heap);
extern void OfficialFont_Init(unsigned heap);
extern unsigned OfficialText_CharacterCount;
extern const void *OfficialText_CharacterTable;
extern const u8 TransferClient_Characters[];
extern const u8 TransferClient_CharactersEnd[];
extern void OfficialPersonal_Init(unsigned heap);
extern void *OfficialPersonal_Archives[2];
extern void OfficialArchive_Close(void *archive);
extern void *OfficialSND_SharedWork;
extern void *NativeSND_SharedWork;
extern void OfficialParent_Init(void *data);
extern int OfficialParent_Main(void *manager, int *state, void *args, void *data);
extern void OfficialParent_Exit(void *data);
extern void OfficialFade_Start(unsigned first, unsigned second, unsigned third, unsigned color, unsigned duration, unsigned direction, unsigned heap);
extern int OfficialFade_IsFinished(void);
extern void OfficialMessage_Set(void *message, unsigned index);
extern int OfficialMessage_IsFinished(void *message);
extern void OfficialMessage_SetMode(void *message, unsigned mode);
extern void *OfficialProc_NewData(void *manager, unsigned size, unsigned heap);
extern void OfficialProc_FreeData(void *manager);
extern void OfficialRoot_Set(int overlay, const TransferClientApplication *application, void *args);
extern const TransferClientMessage OfficialNetwork_Template[4];
extern void OfficialNetwork_Show(unsigned x, unsigned y, int child, unsigned heap);
extern void OfficialNetwork_Configure(int display, unsigned heap);
extern void *NativeSave_GetPCBoxes(void *saveData);
extern void *NativeSave_GetBag(void *saveData);
extern unsigned NativeBag_Size(void);
extern unsigned NativeBag_GetItemQuantity(void *bag, unsigned item, unsigned heap);
extern int NativeBag_AddItem(void *bag, unsigned item, unsigned count, unsigned heap);
extern void NativePCBoxes_DeleteBoxMon(void *pcBoxes, unsigned box, unsigned slot);
extern void NativeSave_StateInit(void *saveData, unsigned block);
extern int NativeSave_StateMain(void *saveData);
extern void NativeSave_StateCancel(void *saveData);
extern int NativeSave_HasBackup(void *saveData);
extern int NativeSave_Read(unsigned address, void *data, unsigned size);
extern unsigned OfficialSource_Offset(unsigned index, unsigned type);
extern void NativeSetVBlankCallback(void (*callback)(void *), void *argument);
extern void NativeGetCurrentDateTime(void *date, void *time);
extern unsigned NativeOS_DisableInterrupts(void);
extern void NativeOS_RestoreInterrupts(unsigned state);
extern void NativeOS_Terminate(void) __attribute__((noreturn));

static TransferSave sourceSave;
static int sourceFailed;
static int sentMonCount;
static enum { HOST_SAVE_IDLE, HOST_SAVE_WAITING, HOST_SAVE_COMMITTED } hostSave;
static void *communication;
static int finished;
static int closing;
static struct {
    void *date, *time, *argument;
    void (*callback)(int, void *);
} clockRequest;
static u16 initialChecksums[4];
static void ReadSourceChecksums(unsigned type, u16 *checksums);
static u32 displayModes[2];
static u16 screenPower;
static u8 videoBanks[8];
static const u16 videoControls[] = {0x240, 0x241, 0x242, 0x244, 0x245, 0x246, 0x248, 0x249};

static void Receive(unsigned command, const void *body, unsigned length)
{
    if (hostSave == HOST_SAVE_WAITING && command == 0x400 && length == 8 && ((const u8 *)body)[4] == 3) {
        hostSave = HOST_SAVE_COMMITTED;
    }
    const TransferClientMessage *message = &OfficialNetwork_Template[command - 0x400];
    if (message->buffer) {
        void *destination = message->buffer(0, communication);
        memcpy(destination, body, length);
        body = destination;
    }
    message->receive(0, length, body, communication);
}

static int ClientInit(void *manager, int *state, void *args, void *data)
{
    (void)state;
    (void)args;
    (void)data;
    u8 *context = OfficialProc_NewData(manager, 4624, 93);
    *(u16 *)context = 93;
    OfficialParent_Init(context);
    communication = *(void **)(context + 2276);
    *(u32 *)((u8 *)communication + 4) = 3;
    OfficialFade_Start(0, 1, 1, 0, 6, 1, 93);
    OfficialMessage_Set(*(void **)(context + 2272), 0);
    OfficialMessage_SetMode(*(void **)(context + 2272), 1);
    *(u32 *)(context + 16) = 5;
#if defined(GAME_Pt)
    ReadSourceChecksums(1, initialChecksums);
#elif defined(GAME_HG) || defined(GAME_SS)
    ReadSourceChecksums(2, initialChecksums);
#else
    ReadSourceChecksums(0, initialChecksums);
#endif
    TransferWireless_ConnectApplication();
    return 1;
}

static int ClientExit(void *manager, int *state, void *args, void *data)
{
    (void)state;
    (void)args;
    OfficialParent_Exit(data);
    OfficialProc_FreeData(manager);
    communication = NULL;
    TransferWireless_Stop();
    finished = 1;
    return 1;
}

static int ClientMain(void *manager, int *state, void *args, void *data)
{
    int result = OfficialParent_Main(manager, state, args, data);
    if (result) return result;
    if (*(u32 *)((u8 *)data + 16) != 46) return 0;
    if (!closing) {
        if (!OfficialMessage_IsFinished(*(void **)((u8 *)data + 2272))) return 0;
        OfficialFade_Start(0, 0, 0, 0, 6, 1, 93);
        closing = 1;
        return 0;
    }
    return OfficialFade_IsFinished();
}

static const TransferClientApplication application = {ClientInit, ClientMain, ClientExit};

static void VBlank(void *argument)
{
    (void)argument;
    OfficialCommon_VBlankCallback();
    OfficialCommon_VBlank();
}

void TransferClient_Start(const TransferSave *save)
{
    sourceSave = *save;
    sourceFailed = 0;
    sentMonCount = -1;
    hostSave = HOST_SAVE_IDLE;
    clockRequest.callback = NULL;
    finished = 0;
    closing = 0;
    communication = NULL;
    TransferClient_OpenHeap();
    TransferClient_OpenFiles();
    TransferClient_OpenSound(OfficialClientBase);
    displayModes[0] = *(volatile u32 *)0x04000000;
    displayModes[1] = *(volatile u32 *)0x04001000;
    screenPower = *(volatile u16 *)0x04000304;
    for (unsigned index = 0; index < 8; index++) videoBanks[index] = *(volatile u8 *)(0x04000000 + videoControls[index]);
    TransferClient_CommonInit(OfficialCommon_Continue);
    OfficialFont_InitBuffer(0);
    OfficialFont_Init(1);
    TransferClient_OpenFont();
    OfficialText_CharacterCount = (TransferClient_CharactersEnd - TransferClient_Characters) / 4;
    OfficialText_CharacterTable = TransferClient_Characters;
    OfficialPersonal_Init(93);
    OfficialSound_Init();
    OfficialSND_SharedWork = NativeSND_SharedWork;
    OfficialRoot_Set(-1, &application, NULL);
    NativeSetVBlankCallback(VBlank, NULL);
}

int TransferClient_GetDateTime(void *date, void *time, void (*callback)(int, void *), void *argument)
{
    if (clockRequest.callback) return 1;
    clockRequest.date = date;
    clockRequest.time = time;
    clockRequest.argument = argument;
    clockRequest.callback = callback;
    return 0;
}

int TransferClient_Update(void)
{
    if (!finished) {
        if (clockRequest.callback) {
            void (*callback)(int, void *) = clockRequest.callback;
            unsigned interrupts = NativeOS_DisableInterrupts();
            NativeGetCurrentDateTime(clockRequest.date, clockRequest.time);
            NativeOS_RestoreInterrupts(interrupts);
            clockRequest.callback = NULL;
            callback(0, clockRequest.argument);
        }
        OfficialCommon_Update();
        OfficialCommon_Draw();
        OfficialGraphics_EndFrame();
    }
    return finished;
}

void TransferClient_Stop(void)
{
    *(volatile u16 *)0x0400006C = 0x8010;
    *(volatile u16 *)0x0400106C = 0x8010;
    NativeSetVBlankCallback(NULL, NULL);
    OfficialArchive_Close(OfficialPersonal_Archives[0]);
    OfficialArchive_Close(OfficialPersonal_Archives[1]);
    TransferClient_CloseFont();
    TransferClient_CloseFiles();
    TransferClient_CloseSound();
    TransferClient_CloseHeap();
    *(volatile u32 *)0x04000000 = (displayModes[0] & ~0x30080U) | 0x10000;
    *(volatile u32 *)0x04001000 = (displayModes[1] & ~0x30080U) | 0x10000;
    for (unsigned index = 0; index < 8; index++) *(volatile u8 *)(0x04000000 + videoControls[index]) = videoBanks[index];
    *(volatile u16 *)0x04000304 = screenPower;
}

void TransferClient_PollNetwork(void)
{
    TransferWireless_PollNetwork(communication ? Receive : NULL);
}

int TransferClient_NetworkError(void)
{
    return sourceFailed || TransferWireless_GetState() == TRANSFER_WIRELESS_FAILED;
}

int TransferClient_IsParent(void)
{
    return TransferProtocol_GetAid() == 0;
}

int TransferClient_Send(void *context, unsigned aid, unsigned command, unsigned length, const void *body, int reliable, int pending, unsigned timeout)
{
    (void)context;
    (void)reliable;
    (void)timeout;
    unsigned type = command == 0x400 && length == 8 ? ((const u8 *)body)[4] : 0;
    if (type >= 0x0B && type <= 0x0E && sourceFailed) return 0;
    if (command == 0x402 && (sourceFailed || length < 4 || ((const u8 *)body)[0] > 6 ||
                             length != 4U + ((const u8 *)body)[0] * 136U)) {
        sourceFailed = 1;
        return 0;
    }
    if (!TransferProtocol_Send(aid, command, length, body, pending)) return 0;
    if (command == 0x402) sentMonCount = ((const u8 *)body)[0];
    if (type == 0x0B) hostSave = HOST_SAVE_IDLE;
    // B2W2 can send 0x02 and 0x03 together after receiving 0x0C.
    if (type == 0x0C && hostSave == HOST_SAVE_IDLE) hostSave = HOST_SAVE_WAITING;
    return 1;
}

void TransferClient_BeginSync(void *context, unsigned first, unsigned second)
{
    (void)context;
    TransferProtocol_BeginSync(first, second);
}

void *TransferClient_GetResources(unsigned aid)
{
    (void)aid;
    unsigned length;
    return (void *)TransferProtocol_GetResources(&length);
}

unsigned TransferClient_GetResourceSize(unsigned aid)
{
    (void)aid;
    unsigned length;
    TransferProtocol_GetResources(&length);
    return length;
}

void TransferClient_ShowNetwork(int display, unsigned heap)
{
    OfficialNetwork_Configure(display, heap);
    OfficialNetwork_Show(240, 0, 1, 1);
}

unsigned TransferClient_SourceType(const TransferClientSource *source);

static void ReadSourceChecksum(unsigned type, u16 *checksums, unsigned index)
{
    unsigned footer = type == 2 ? (index % 2 ? 44 : 41) : (index % 2 ? 39 : 37);
    unsigned size = type == 2 ? 16 : 20;
    unsigned address = OfficialSource_Offset(footer, type) + (index / 2) * 0x40000 + size - 2;
    if (!NativeSave_Read(address, &checksums[index], sizeof(checksums[index]))) {
        sourceFailed = 1;
    }
}

static void ReadSourceChecksums(unsigned type, u16 *checksums)
{
    for (unsigned index = 0; index < 4 && !sourceFailed; index++) ReadSourceChecksum(type, checksums, index);
}

void *TransferClient_NewSource(unsigned heap)
{
    TransferClientSource *source = TransferClient_Alloc(heap, sizeof(*source) + NativeBag_Size(), 1, NULL, 0);
    source->save = sourceSave;
    memcpy(source->checksums, initialChecksums, sizeof(initialChecksums));
    return source;
}

void TransferClient_ReadSource(TransferClientSource *source)
{
    source->save.pcBoxes = NativeSave_GetPCBoxes(source->save.saveData);
    source->result = source->save.pcBoxes == NULL;
    source->ready = 1;
    source->checksumIndex = 0;
    source->saving = 0;
    source->saveResult = 0;
    source->firstConfirmed = 0;
    source->secondConfirmed = 0;
}

void TransferClient_StopSource(TransferClientSource *source)
{
    if (source->saving && source->saveResult < 2) {
        NativeSave_StateCancel(source->save.saveData);
    }
    source->saving = 0;
    if (source->changesApplied && (sourceFailed || source->saveResult != 2)) {
        for (unsigned i = 0; i < source->slotCount; i++) {
            void *slot = TransferSave_GetBoxMon(&source->save, source->slots[i].box, source->slots[i].slot);
            memcpy(slot, source->slots[i].record, sizeof(source->slots[i].record));
        }
        memcpy(NativeSave_GetBag(source->save.saveData), source->bagBackup, NativeBag_Size());
    }
    source->changesApplied = 0;
    source->ready = 0;
}

void TransferClient_DeleteSource(TransferClientSource *source)
{
    TransferClient_StopSource(source);
    TransferClient_Free(source);
}

int TransferClient_CheckSource(TransferClientSource *source)
{
    return NativeSave_HasBackup(source->save.saveData);
}

int TransferClient_ReadSourceChecksums(TransferClientSource *source)
{
    ReadSourceChecksum(TransferClient_SourceType(source), source->currentChecksums, source->checksumIndex++);
    if (source->checksumIndex < 4) return 0;
    source->checksumIndex = 0;
    return 1;
}

int TransferClient_CheckSourceChecksums(const TransferClientSource *source)
{
    if (sourceFailed) return 0;
    for (unsigned index = 0; index < 4; index++) {
        if (source->checksums[index] != source->currentChecksums[index]) return 0;
    }
    return 1;
}

void TransferClient_SaveSource(TransferClientSource *source)
{
    if (sourceFailed || TransferWireless_GetState() == TRANSFER_WIRELESS_FAILED) return;
    if (!source->saving) {
        NativeSave_StateInit(source->save.saveData, 2);
        source->saving = 1;
        source->checksumIndex = 0;
    }
    if (source->saveResult == 2) {
        if (source->checksumIndex < 4) {
            ReadSourceChecksum(TransferClient_SourceType(source), source->checksums, source->checksumIndex++);
            if (source->checksumIndex == 4) memcpy(initialChecksums, source->checksums, sizeof(initialChecksums));
        }
        return;
    }
    if (source->saveResult == 1 && !source->firstConfirmed) return;
    source->saveResult = NativeSave_StateMain(source->save.saveData);
    if (source->saveResult == 3) {
        sourceFailed = 1;
        TransferClient_StopSource(source);
    }
}

int TransferClient_SourcePrepared(const TransferClientSource *source)
{
    return !sourceFailed && (source->saveResult == 1 || source->saveResult == 2);
}

int TransferClient_SourceSaved(const TransferClientSource *source)
{
    return !sourceFailed && source->saveResult == 2 && source->checksumIndex == 4;
}

void TransferClient_ConfirmSource(TransferClientSource *source)
{
    source->firstConfirmed = 1;
}

void TransferClient_ConfirmSourceSaved(TransferClientSource *source)
{
    if (sourceFailed || !source->firstConfirmed || !TransferClient_SourceSaved(source) || source->secondConfirmed) return;
    if (hostSave != HOST_SAVE_COMMITTED || sentMonCount != (int)source->slotCount) {
        sourceFailed = 1;
        return;
    }
    // The host has committed its save before sending 0x03. Until here the
    // completed source save still contains every selected Pokemon.
    for (unsigned i = 0; i < source->slotCount; i++) {
        void *slot = TransferSave_GetBoxMon(&source->save, source->slots[i].box, source->slots[i].slot);
        if (memcmp(slot, source->slots[i].record, sizeof(source->slots[i].record))) {
            sourceFailed = 1;
            return;
        }
    }
    void *bag = NativeSave_GetBag(source->save.saveData);
    memcpy(source->bagBackup, bag, NativeBag_Size());
    for (unsigned i = 0; i < source->itemCount; i++) {
        if (!NativeBag_AddItem(bag, source->items[i], 1, 91)) {
            memcpy(bag, source->bagBackup, NativeBag_Size());
            sourceFailed = 1;
            return;
        }
    }
    for (unsigned i = 0; i < source->slotCount; i++) {
        NativePCBoxes_DeleteBoxMon(source->save.pcBoxes, source->slots[i].box, source->slots[i].slot);
    }
    source->changesApplied = 1;
    source->secondConfirmed = 1;
    sentMonCount = -1;
    source->saving = 0;
    source->saveResult = 0;
    source->checksumIndex = 0;
}

int TransferClient_SourceFinalized(TransferClientSource *source)
{
    if (!source->secondConfirmed || !TransferClient_SourceSaved(source)) return 0;
    source->slotCount = 0;
    source->itemCount = 0;
    source->changesApplied = 0;
    return 1;
}

void TransferClient_RemoveSourceMon(TransferClientSource *source, unsigned box, unsigned slot)
{
    if (source->slotCount >= 6 || box >= 18 || slot >= 30) {
        sourceFailed = 1;
        return;
    }
    for (unsigned i = 0; i < source->slotCount; i++) {
        if (source->slots[i].box == box && source->slots[i].slot == slot) {
            sourceFailed = 1;
            return;
        }
    }
    unsigned i = source->slotCount++;
    source->slots[i].box = box;
    source->slots[i].slot = slot;
    memcpy(source->slots[i].record, TransferSave_GetBoxMon(&source->save, box, slot), sizeof(source->slots[i].record));
}

void TransferClient_ReturnSourceItem(TransferClientSource *source, unsigned item)
{
    if (source->itemCount >= 6) {
        sourceFailed = 1;
        return;
    }
    if (!source->itemCount) {
        memcpy(source->bagBackup, NativeSave_GetBag(source->save.saveData), NativeBag_Size());
    }
    if (!NativeBag_AddItem(source->bagBackup, item, 1, 91)) {
        sourceFailed = 1;
        return;
    }
    source->items[source->itemCount++] = item;
}

int TransferClient_SourceReady(const TransferClientSource *source)
{
    return source->ready;
}

int TransferClient_SourceResult(const TransferClientSource *source)
{
    return source->result;
}

unsigned TransferClient_SourceType(const TransferClientSource *source)
{
    (void)source;
#if defined(GAME_D) || defined(GAME_P)
    return 0;
#elif defined(GAME_Pt)
    return 1;
#else
    return 2;
#endif
}

void *TransferClient_SourceMon(const TransferClientSource *source, unsigned box, unsigned slot)
{
    return TransferSave_GetBoxMon(&source->save, box, slot);
}

const u16 *TransferClient_SourceName(TransferClientSource *source, unsigned box)
{
    TransferSave_GetBoxName(&source->save, box, source->boxName);
    return source->boxName;
}

unsigned TransferClient_SourceItemCount(const TransferClientSource *source, unsigned item)
{
    if (source->itemCount && !source->changesApplied)
        return NativeBag_GetItemQuantity((void *)source->bagBackup, item, 91);
    return NativeBag_GetItemQuantity(NativeSave_GetBag(source->save.saveData), item, 91);
}
