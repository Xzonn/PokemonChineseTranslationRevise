#include <nds/ndstypes.h>

#include "transfer_receiver.h"
#include "transfer_protocol.h"
#include "transfer_wireless.h"

extern int NativeOverlay_Load(unsigned overlay);
extern void NativeOverlay_Unload(unsigned overlay);
extern void NativeProc_Next(unsigned overlay, const void *application, void *args);
extern const u8 MenuTemplate[];
extern void *NativeVBlank_Create(void (*callback)(void *, void *), void *argument, unsigned priority);
extern void NativeVBlank_Delete(void *task);
extern int NativeRTC_GetDate(void *date);
extern int NativeRTC_GetTime(void *time);
extern void NativeOS_Terminate(void) __attribute__((noreturn));
extern void TransferClient_Start(void);
extern int TransferClient_Update(void);
extern void TransferClient_Stop(void);

static void *task;
static void (*vblank)(void *);
static int clientActive;

static void VBlank(void *tcb, void *argument)
{
    vblank(argument);
}

void NativeSetVBlankCallback(void (*callback)(void *), void *argument)
{
    if (task) NativeVBlank_Delete(task);
    vblank = callback;
    task = callback ? NativeVBlank_Create(VBlank, argument, 0) : NULL;
}

void NativeGetCurrentDateTime(void *date, void *time)
{
    NativeRTC_GetDate(date);
    NativeRTC_GetTime(time);
}

static int Init(void)
{
    TransferProtocol_Open();
    if (!NativeOverlay_Load(239)) NativeOS_Terminate();
    TransferReceiver_Start();
    return 1;
}

static int Main(void)
{
    TransferWireless_Update(clientActive);
    if (clientActive) {
        return TransferClient_Update() && TransferWireless_GetState() == TRANSFER_WIRELESS_STOPPED;
    }
    int result = TransferReceiver_Update();
    if (result == 2) {
        TransferReceiver_Stop();
        NativeOverlay_Unload(239);
        if (!NativeOverlay_Load(238)) NativeOS_Terminate();
        TransferClient_Start();
        clientActive = 1;
        return 0;
    }
    return result;
}

static int Exit(void)
{
    if (clientActive) {
        TransferClient_Stop();
        NativeOverlay_Unload(238);
    } else {
        TransferReceiver_Stop();
        NativeOverlay_Unload(239);
    }
    NativeProc_Next(88, MenuTemplate, NULL);
    return 1;
}

int (*const MemoryLink_Template[])(void) __attribute__((section(".application"))) = {Init, Main, Exit};
