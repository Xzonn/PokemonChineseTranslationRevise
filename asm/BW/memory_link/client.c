#include <nds/ndstypes.h>
#include <string.h>

#include "transfer_protocol.h"
#include "transfer_wireless.h"

typedef struct {
    void (*receive)(unsigned, unsigned, const void *, void *);
    void *(*buffer)(unsigned, void *);
} TransferClientMessage;

typedef struct {
    void *graphics, *parentInfo, *message;
    unsigned *communication;
    void *source, *screen;
    unsigned frames;
    int (*update)(void *, int *);
} Client;

extern u8 OfficialClientBase[];
extern void OfficialCommon_Continue(void);
extern void OfficialCommon_Update(void);
extern void OfficialCommon_Draw(void);
extern void OfficialCommon_VBlank(void);
extern void OfficialCommon_VBlankCallback(void);
extern void OfficialGraphics_EndFrame(void);
extern void OfficialSound_Init(void);
extern void OfficialSound_StopBGM(void);
extern void OfficialChild_Start(void);
extern int OfficialChild_Main(void *proc, int *state, void *args, Client *client);
extern int OfficialChild_Exit(void *proc, int *state, void *args, Client *client);
extern int OfficialFadeOut(void *data, int *state);
extern int OfficialMessage_IsFinished(void *message);
extern void OfficialMessage_Set(void *message, unsigned index, unsigned speed);
extern void OfficialMessage_SetMode(void *message, unsigned mode);
extern const TransferClientMessage OfficialNetwork_Template[];
extern void OfficialNetwork_Show(unsigned x, unsigned y, int child, unsigned heap);
extern void OfficialNetwork_Configure(int display, unsigned heap);
extern void *OfficialSND_SharedWork;
extern void *NativeSND_SharedWork;
extern void NativeSetVBlankCallback(void (*callback)(void *), void *argument);
extern void NativeGetCurrentDateTime(void *date, void *time);
extern void NativeFS_InitFile(void *file);
extern int NativeFS_OpenFile(void *file, const char *path);
extern void NativeHeap_Create(unsigned parent, unsigned id, unsigned size);
extern void NativeHeap_Delete(unsigned id);
extern void *NativeHeap_Alloc(unsigned heap, unsigned size, int clear, const char *file, unsigned line);
extern unsigned NativeSND_GetCurrentTag(void);
extern int NativeSND_FlushCommand(int flags);
extern void NativeSND_WaitForProc(unsigned tag);
extern unsigned Native_Keys(void);

static unsigned *communication;
static unsigned finished, closing;
static u32 displayModes[2];
static u16 screenPower;
static u8 videoBanks[9];
static const u16 videoControls[] = {0x240, 0x241, 0x242, 0x243, 0x244, 0x245, 0x246, 0x248, 0x249};
static struct {
    void *date, *time, *argument;
    void (*callback)(int, void *);
} clockRequest;

__attribute__((naked, target("arm"))) static void CommonInit(void (*entry)(void))
{
    __asm__("mov ip, r0\n"
            "push {r3, r4, r5, r6, r7, r8, lr}\n"
            "sub sp, sp, #4\n"
            "mov r4, #0\n"
            "bx ip");
}

void *TransferClient_Alloc(unsigned heap, unsigned size, int clear, const char *file, unsigned line)
{
    return NativeHeap_Alloc((heap & 0x8000) | 11, size, clear, file, line);
}

int TransferClient_OpenArchive(void *file, unsigned index)
{
    char path[] = "/dl_rom/link00.narc";
    unsigned position = sizeof("/dl_rom/link") - 1;
    path[position] += index / 10;
    path[position + 1] += index % 10;
    NativeFS_InitFile(file);
    return NativeFS_OpenFile(file, path);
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

void TransferClient_PollNetwork(void)
{
    TransferWireless_PollNetwork(communication ? Receive : NULL);
}

void TransferClient_Connect(unsigned *context)
{
    communication = context;
    communication[1] = 3;
    TransferWireless_ConnectApplication();
}

void *TransferClient_Handle(void)
{
    return communication;
}

void TransferClient_ShowNetwork(int display, unsigned heap)
{
    OfficialNetwork_Configure(display, heap);
    OfficialNetwork_Show(240, 0, 1, 1);
}

int TransferClient_Send(void *context, unsigned aid, unsigned command, unsigned length, const void *body, int reliable, int pending, unsigned timeout)
{
    return TransferProtocol_Send(aid, command, length, body, pending);
}

void TransferClient_BeginSync(void *context, unsigned first, unsigned second)
{
    TransferProtocol_BeginSync(first, second);
}

int TransferClient_Main(void *proc, int *state, void *args, Client *client)
{
    if (!closing && *state != 12 && TransferWireless_GetState() == TRANSFER_WIRELESS_FAILED) {
        OfficialMessage_Set(client->message, 4, 1);
        OfficialMessage_SetMode(client->message, 1);
        *state = 12;
        TransferWireless_Stop();
    }
    if (!closing && *state == 12 && OfficialMessage_IsFinished(client->message) && (Native_Keys() & 3)) {
        client->update = OfficialFadeOut;
        *state = 0;
        closing = 1;
    }
    return OfficialChild_Main(proc, state, args, client);
}

int TransferClient_Exit(void *proc, int *state, void *args, Client *client)
{
    communication = NULL;
    OfficialSound_StopBGM();
    int result = OfficialChild_Exit(proc, state, args, client);
    TransferWireless_Stop();
    finished = 1;
    return result;
}

static void VBlank(void *argument)
{
    OfficialCommon_VBlankCallback();
    OfficialCommon_VBlank();
}

void TransferClient_Start(void)
{
    displayModes[0] = *(volatile u32 *)0x04000000;
    displayModes[1] = *(volatile u32 *)0x04001000;
    screenPower = *(volatile u16 *)0x04000304;
    for (unsigned i = 0; i < 9; i++) videoBanks[i] = *(volatile u8 *)(0x04000000 + videoControls[i]);
    NativeHeap_Create(1, 11, 0xC0000);
    void *sound = TransferClient_Alloc(11, 0x30000, 0, __FILE__, __LINE__);
    *(void **)(OfficialClientBase + 0x99C0) = sound;
    *(void **)(OfficialClientBase + 0xA078) = sound;
    CommonInit(OfficialCommon_Continue);
    OfficialSound_Init();
    OfficialSND_SharedWork = NativeSND_SharedWork;
    OfficialChild_Start();
    NativeSetVBlankCallback(VBlank, NULL);
}

int TransferClient_Update(void)
{
    if (!finished) {
        if (clockRequest.callback) {
            void (*callback)(int, void *) = clockRequest.callback;
            NativeGetCurrentDateTime(clockRequest.date, clockRequest.time);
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
    unsigned tag = NativeSND_GetCurrentTag();
    NativeSND_FlushCommand(1);
    NativeSND_WaitForProc(tag);
    NativeHeap_Delete(11);
    *(volatile u32 *)0x04000000 = (displayModes[0] & ~0x30080U) | 0x10000;
    *(volatile u32 *)0x04001000 = (displayModes[1] & ~0x30080U) | 0x10000;
    for (unsigned i = 0; i < 9; i++) *(volatile u8 *)(0x04000000 + videoControls[i]) = videoBanks[i];
    *(volatile u16 *)0x04000304 = screenPower;
}
