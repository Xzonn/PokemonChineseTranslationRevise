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
    int saving;
    int saveResult;
    int firstConfirmed;
    int secondConfirmed;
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
extern void OfficialMessage_Set(void *message, unsigned index);
extern void OfficialMessage_SetMode(void *message, unsigned mode);
extern void *OfficialProc_NewData(void *manager, unsigned size, unsigned heap);
extern void OfficialProc_FreeData(void *manager);
extern void OfficialRoot_Set(int overlay, const TransferClientApplication *application, void *args);
extern const TransferClientMessage OfficialNetwork_Template[4];
extern void OfficialNetwork_Show(unsigned x, unsigned y, int child, unsigned heap);
extern void OfficialNetwork_Configure(int display, unsigned heap);
extern void *NativeSave_GetPCBoxes(void *saveData);
extern void *NativeSave_GetBag(void *saveData);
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
extern void NativeOS_Terminate(void) __attribute__((noreturn));

static TransferSave sourceSave;
static void *communication;
static int finished;
static int receiveEnabled;
static int sendEnabled;
static u32 displayModes[2];
static u16 screenPower;
static u8 videoBanks[8];
static const u16 videoControls[] = {0x240, 0x241, 0x242, 0x244, 0x245, 0x246, 0x248, 0x249};

static void Receive(unsigned command, const void *body, unsigned length)
{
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
    *(u32 *)((u8 *)communication + 4) = 6;
    receiveEnabled = 1;
    sendEnabled = 1;
    Receive(0x401, TransferProtocol_GetParameters(), 8);
    OfficialFade_Start(0, 1, 1, 0, 6, 1, 93);
    OfficialMessage_Set(*(void **)(context + 2272), 0);
    OfficialMessage_SetMode(*(void **)(context + 2272), 1);
    *(u32 *)(context + 16) = 5;
    return 1;
}

static int ClientExit(void *manager, int *state, void *args, void *data)
{
    (void)state;
    (void)args;
    OfficialParent_Exit(data);
    OfficialProc_FreeData(manager);
    communication = NULL;
    finished = 1;
    return 1;
}

static int ClientMain(void *manager, int *state, void *args, void *data)
{
    int result = OfficialParent_Main(manager, state, args, data);
    return result || *(u32 *)((u8 *)data + 16) == 46;
}

static const TransferClientApplication application = {ClientInit, ClientMain, ClientExit};

static void VBlank(void *argument)
{
    (void)argument;
    OfficialCommon_VBlank();
}

void TransferClient_Start(const TransferSave *save)
{
    sourceSave = *save;
    finished = 0;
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
    OfficialText_CharacterCount = (TransferClient_CharactersEnd - TransferClient_Characters) / 4;
    OfficialText_CharacterTable = TransferClient_Characters;
    OfficialPersonal_Init(93);
    OfficialSound_Init();
    OfficialSND_SharedWork = NativeSND_SharedWork;
    OfficialRoot_Set(-1, &application, NULL);
    NativeSetVBlankCallback(VBlank, NULL);
}

int TransferClient_Update(void)
{
    if (!finished) {
        OfficialCommon_Update();
        OfficialCommon_Draw();
        OfficialGraphics_EndFrame();
    }
    return finished;
}

void TransferClient_Stop(void)
{
    NativeSetVBlankCallback(NULL, NULL);
    OfficialArchive_Close(OfficialPersonal_Archives[0]);
    OfficialArchive_Close(OfficialPersonal_Archives[1]);
    TransferClient_CloseFiles();
    TransferClient_CloseSound();
    TransferClient_CloseHeap();
    *(volatile u32 *)0x04000000 = displayModes[0];
    *(volatile u32 *)0x04001000 = displayModes[1];
    for (unsigned index = 0; index < 8; index++) *(volatile u8 *)(0x04000000 + videoControls[index]) = videoBanks[index];
    *(volatile u16 *)0x04000304 = screenPower;
}

void TransferClient_PollNetwork(void)
{
    if (communication && receiveEnabled) TransferProtocol_Poll(Receive);
}

int TransferClient_NetworkError(void)
{
    return TransferWireless_GetState() == TRANSFER_WIRELESS_FAILED;
}

int TransferClient_IsParent(void)
{
    return TransferProtocol_GetAid() == 0;
}

int TransferClient_Send(void *context, unsigned aid, unsigned command, unsigned length, const void *body, int reliable, int pending, unsigned timeout)
{
    (void)context;
    (void)reliable;
    (void)pending;
    (void)timeout;
    return sendEnabled && TransferProtocol_Send(aid, command, length, body);
}

void TransferClient_SetReceiveEnabled(int enabled)
{
    receiveEnabled = enabled;
}

void TransferClient_SetSendEnabled(int enabled)
{
    sendEnabled = enabled;
}

void TransferClient_BeginSync(void *context, unsigned first, unsigned second)
{
    (void)context;
    if (first != 64 || second != 4) NativeOS_Terminate();
    TransferProtocol_BeginSync();
    TransferWireless_Stop();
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

static void ReadSourceChecksums(const TransferClientSource *source, u16 *checksums)
{
    unsigned type = TransferClient_SourceType(source);
    for (unsigned index = 0; index < 4; index++) {
        unsigned footer = type == 2 ? (index % 2 ? 44 : 41) : (index % 2 ? 39 : 37);
        unsigned size = type == 2 ? 16 : 20;
        unsigned address = OfficialSource_Offset(footer, type) + (index / 2) * 0x40000 + size - 2;
        if (!NativeSave_Read(address, &checksums[index], sizeof(checksums[index]))) {
            NativeOS_Terminate();
        }
    }
}

void *TransferClient_NewSource(unsigned heap)
{
    TransferClientSource *source = TransferClient_Alloc(heap, sizeof(*source), 1, NULL, 0);
    source->save = sourceSave;
    ReadSourceChecksums(source, source->checksums);
    return source;
}

void TransferClient_ReadSource(TransferClientSource *source)
{
    source->save.pcBoxes = NativeSave_GetPCBoxes(source->save.saveData);
    source->result = source->save.pcBoxes == NULL;
    source->ready = 1;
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
    source->ready = 0;
}

int TransferClient_CheckSource(TransferClientSource *source)
{
    return NativeSave_HasBackup(source->save.saveData);
}

int TransferClient_ReadSourceChecksums(TransferClientSource *source)
{
    ReadSourceChecksums(source, source->currentChecksums);
    return 1;
}

int TransferClient_CheckSourceChecksums(const TransferClientSource *source)
{
    for (unsigned index = 0; index < 4; index++) {
        if (source->checksums[index] != source->currentChecksums[index]) return 0;
    }
    return 1;
}

void TransferClient_SaveSource(TransferClientSource *source)
{
    if (!source->saving) {
        NativeSave_StateInit(source->save.saveData, 2);
        source->saving = 1;
    }
    if (source->saveResult >= 2 || (source->saveResult == 1 && !source->firstConfirmed)) return;
    source->saveResult = NativeSave_StateMain(source->save.saveData);
    if (source->saveResult == 3) NativeOS_Terminate();
    if (source->saveResult == 2) ReadSourceChecksums(source, source->checksums);
}

int TransferClient_SourcePrepared(const TransferClientSource *source)
{
    return source->saveResult >= 1;
}

int TransferClient_SourceSaved(const TransferClientSource *source)
{
    return source->saveResult == 2;
}

void TransferClient_ConfirmSource(TransferClientSource *source)
{
    source->firstConfirmed = 1;
}

void TransferClient_ConfirmSourceSaved(TransferClientSource *source)
{
    source->secondConfirmed = 1;
}

void TransferClient_RemoveSourceMon(TransferClientSource *source, unsigned box, unsigned slot)
{
    NativePCBoxes_DeleteBoxMon(source->save.pcBoxes, box, slot);
}

void TransferClient_ReturnSourceItem(TransferClientSource *source, unsigned item)
{
    NativeBag_AddItem(NativeSave_GetBag(source->save.saveData), item, 1, 91);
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
    return NativeBag_GetItemQuantity(NativeSave_GetBag(source->save.saveData), item, 91);
}
