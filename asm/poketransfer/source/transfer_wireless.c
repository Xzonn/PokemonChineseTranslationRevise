#include <nds/ndstypes.h>

#include "transfer_wireless.h"

typedef struct TransferWirelessCallback {
    u16 api;
    u16 error;
} TransferWirelessCallback;

extern int NativeWM_Initialize(void *work, void (*callback)(const TransferWirelessCallback *), unsigned dma);
extern int NativeWM_End(void (*callback)(const TransferWirelessCallback *));
extern void NativeOS_Terminate(void) __attribute__((noreturn));
extern void NativeWirelessDriver_Init(void);
extern int NativeWirelessDriver_IsReady(void);
extern int NativeWirelessDriver_Initialized(void);
extern void NativeWirelessDriver_Shutdown(void);

static u8 wirelessWork[3840] __attribute__((aligned(32)));
static volatile TransferWirelessState wirelessState;
static int stopRequested;

static void Initialized(const TransferWirelessCallback *callback)
{
    if (callback->error) {
        NativeOS_Terminate();
    }
    wirelessState = TRANSFER_WIRELESS_READY;
}

static void Ended(const TransferWirelessCallback *callback)
{
    if (callback->error) {
        NativeOS_Terminate();
    }
    wirelessState = TRANSFER_WIRELESS_DRIVER_ENDING;
    NativeWirelessDriver_Shutdown();
}

static void InitializeWM(void)
{
    wirelessState = TRANSFER_WIRELESS_INITIALIZING;
    if (NativeWM_Initialize(wirelessWork, Initialized, 2) != 2) {
        NativeOS_Terminate();
    }
}

void TransferWireless_Init(void)
{
    stopRequested = 0;
    wirelessState = TRANSFER_WIRELESS_DRIVER_STARTING;
    NativeWirelessDriver_Init();
}

void TransferWireless_Update(void)
{
    if (wirelessState == TRANSFER_WIRELESS_DRIVER_STARTING && NativeWirelessDriver_IsReady()) {
        InitializeWM();
    }
    if (wirelessState == TRANSFER_WIRELESS_DRIVER_ENDING && !NativeWirelessDriver_Initialized()) {
        wirelessState = TRANSFER_WIRELESS_STOPPED;
    }
    if (wirelessState == TRANSFER_WIRELESS_READY && stopRequested) {
        wirelessState = TRANSFER_WIRELESS_ENDING;
        if (NativeWM_End(Ended) != 2) {
            NativeOS_Terminate();
        }
    }
}

void TransferWireless_Stop(void)
{
    stopRequested = 1;
}

TransferWirelessState TransferWireless_GetState(void)
{
    return wirelessState;
}
