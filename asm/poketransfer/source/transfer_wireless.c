#include <nds/ndstypes.h>
#include <string.h>

#include "transfer_wireless.h"
#include "transfer_protocol.h"

typedef struct TransferWirelessCallback {
    u16 api;
    u16 error;
} TransferWirelessCallback;

extern int NativeWM_Initialize(void *work, void (*callback)(const TransferWirelessCallback *), unsigned dma);
extern int NativeWM_End(void (*callback)(const TransferWirelessCallback *));
extern int NativeWM_Reset(void (*callback)(const TransferWirelessCallback *));
extern int NativeWM_StartScan(void (*callback)(const TransferWirelessCallback *), const void *parameter);
extern int NativeWM_EndScan(void (*callback)(const TransferWirelessCallback *));
extern int NativeWM_StartConnectEx(void (*callback)(const TransferWirelessCallback *), const void *descriptor, const void *ssid, int powerSave, unsigned authentication);
extern int NativeWM_StartMP(void (*callback)(const TransferWirelessCallback *), void *receive, unsigned receiveSize, void *send, unsigned sendSize, unsigned frequency);
extern unsigned NativeWM_GetAllowedChannel(void);
extern int NativeWM_SetPortCallback(unsigned port, void (*callback)(const TransferWirelessCallback *), void *argument);
extern void NativeDC_InvalidateRange(void *address, unsigned size);
extern int NativeWM_SetMPDataToPortEx(void (*callback)(const TransferWirelessCallback *), void *argument, const void *data, unsigned length, unsigned bitmap, unsigned port, unsigned priority);
extern void NativeOS_Terminate(void) __attribute__((noreturn));
extern void NativeWirelessDriver_Init(void);
extern int NativeWirelessDriver_IsReady(void);
extern int NativeWirelessDriver_Initialized(void);
extern void NativeWirelessDriver_Shutdown(void);

static u8 wirelessWork[3840] __attribute__((aligned(32)));
static volatile TransferWirelessState wirelessState;
static int stopRequested;
static u16 parentDescriptor[16][96] __attribute__((aligned(32)));
static u16 scanDescriptor[96] __attribute__((aligned(32)));
static u8 receiveBuffer[1152] __attribute__((aligned(32)));
static u8 sendBuffer[1024] __attribute__((aligned(32)));
static struct {
    void *descriptor;
    u16 channel;
    u16 duration;
    u8 bssid[6];
    u16 reserved[9];
} scanParameter __attribute__((aligned(32)));
static unsigned allowedChannels;
static volatile unsigned parentCount;
static u16 parentLinkLevel[16];
static volatile int selectedParent;
static u8 transmitFrame[48] __attribute__((aligned(32)));
static unsigned localAid;
static volatile int transmitPending;
static volatile int transmitComplete;

static void StartScan(void);

static void Sent(const TransferWirelessCallback *callback)
{
    if (callback->error && callback->error != 15) {
        NativeOS_Terminate();
    }
    transmitComplete = callback->error == 0;
    transmitPending = 0;
}

static void Received(const TransferWirelessCallback *callback)
{
    if (callback->error) {
        NativeOS_Terminate();
    }
    if (((const u16 *)callback)[2] == 21) {
        unsigned length = ((const u16 *)callback)[8];
        TransferProtocol_ReceiveFrame(((const void *const *)callback)[3], length);
    }
}

static void CheckCallback(const TransferWirelessCallback *callback)
{
    if (callback->error) {
        NativeOS_Terminate();
    }
}

static void MPStarted(const TransferWirelessCallback *callback)
{
    if (callback->error == 15 || callback->error == 9 || callback->error == 13) {
        return;
    }
    CheckCallback(callback);
    if (((const u16 *)callback)[2] == 10) {
        TransferProtocol_Init(localAid);
        TransferProtocol_BuildFrame(transmitFrame);
        wirelessState = TRANSFER_WIRELESS_CONNECTED;
    }
}

static void Connected(const TransferWirelessCallback *callback)
{
    if (callback->error) {
        wirelessState = TRANSFER_WIRELESS_FAILED;
        return;
    }
    if (((const u16 *)callback)[4] == 9) {
        wirelessState = stopRequested && TransferProtocol_IsCancelled() ? TRANSFER_WIRELESS_DISCONNECTED : TRANSFER_WIRELESS_FAILED;
        return;
    }
    if (((const u16 *)callback)[4] == 7) {
        localAid = ((const u16 *)callback)[5];
        wirelessState = TRANSFER_WIRELESS_MP_STARTING;
        if (NativeWM_StartMP(MPStarted, receiveBuffer, sizeof(receiveBuffer), sendBuffer, sizeof(sendBuffer), 2) != 2) {
            NativeOS_Terminate();
        }
    }
}

static void ScanEnded(const TransferWirelessCallback *callback)
{
    CheckCallback(callback);
    wirelessState = TRANSFER_WIRELESS_READY;
    if (!stopRequested && selectedParent >= 0) {
        wirelessState = TRANSFER_WIRELESS_CONNECTING;
        if (NativeWM_StartConnectEx(Connected, parentDescriptor[selectedParent], 0, 1, 0) != 2) {
            NativeOS_Terminate();
        }
    }
}

static void Scanned(const TransferWirelessCallback *callback)
{
    CheckCallback(callback);
    const u8 *data = (const u8 *)callback;
    unsigned state = ((const u16 *)callback)[4];
    if (state == 3) {
        return;
    }
    if (state == 5 && *(const u16 *)(data + 0x36) >= 116 && *(const u32 *)(data + 0x3C) == 0x1380 && (data[0x43] & 3) == 1 && data[0x42] >= 100 && data[0x4C] == 4 && data[0xAA] <= 1) {
        NativeDC_InvalidateRange(scanDescriptor, sizeof(scanDescriptor));
        unsigned index = 0;
        while (index < parentCount && memcmp(parentDescriptor[index] + 2, scanDescriptor + 2, 6)) index++;
        if (index < 16) {
            memcpy(parentDescriptor[index], scanDescriptor, sizeof(scanDescriptor));
            parentLinkLevel[index] = *(const u16 *)(data + 18);
            if (index == parentCount) parentCount++;
        }
    }
    if (selectedParent >= 0 || stopRequested) {
        wirelessState = TRANSFER_WIRELESS_SCAN_ENDING;
        if (NativeWM_EndScan(ScanEnded) != 2) {
            NativeOS_Terminate();
        }
        return;
    }
    StartScan();
}

static void StartScan(void)
{
    do {
        scanParameter.channel = scanParameter.channel % 13 + 1;
    } while (!(allowedChannels & (1 << (scanParameter.channel - 1))));
    wirelessState = TRANSFER_WIRELESS_SCANNING;
    if (NativeWM_StartScan(Scanned, &scanParameter) != 2) {
        NativeOS_Terminate();
    }
}

static void Reset(const TransferWirelessCallback *callback)
{
    CheckCallback(callback);
    wirelessState = stopRequested ? TRANSFER_WIRELESS_READY : TRANSFER_WIRELESS_FAILED;
}

static void Initialized(const TransferWirelessCallback *callback)
{
    if (callback->error) {
        NativeOS_Terminate();
    }
    allowedChannels = NativeWM_GetAllowedChannel();
    if (!allowedChannels || allowedChannels == 0x8000) {
        NativeOS_Terminate();
    }
    if (NativeWM_SetPortCallback(14, Received, 0) != 0) {
        NativeOS_Terminate();
    }
    StartScan();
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
    parentCount = 0;
    selectedParent = -1;
    transmitPending = 0;
    transmitComplete = 0;
    scanParameter.descriptor = scanDescriptor;
    scanParameter.channel = 0;
    scanParameter.duration = 20;
    for (unsigned index = 0; index < sizeof(scanParameter.bssid); index++) {
        scanParameter.bssid[index] = 0xFF;
    }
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
    if ((wirelessState == TRANSFER_WIRELESS_CONNECTED || wirelessState == TRANSFER_WIRELESS_APPLICATION_READY) && stopRequested) {
        TransferProtocol_Cancel();
        wirelessState = TRANSFER_WIRELESS_CANCELLING;
    }
    if ((wirelessState == TRANSFER_WIRELESS_FAILED || wirelessState == TRANSFER_WIRELESS_DISCONNECTED) && stopRequested) {
        wirelessState = TRANSFER_WIRELESS_RESETTING;
        if (NativeWM_Reset(Reset) != 2) {
            NativeOS_Terminate();
        }
    }
    if (wirelessState == TRANSFER_WIRELESS_CONNECTED || wirelessState == TRANSFER_WIRELESS_APPLICATION_READY || (wirelessState == TRANSFER_WIRELESS_CANCELLING && !TransferProtocol_IsCancelled())) {
        if (!transmitPending) {
            if (transmitComplete) {
                TransferProtocol_BuildFrame(transmitFrame);
                transmitComplete = 0;
            }
            transmitPending = 1;
            int result = NativeWM_SetMPDataToPortEx(Sent, 0, transmitFrame, sizeof(transmitFrame), 0xFFFF, 14, 2);
            if (result != 2) {
                transmitPending = 0;
                if (result != 10) {
                    NativeOS_Terminate();
                }
            }
        }
        if (wirelessState != TRANSFER_WIRELESS_CANCELLING && TransferProtocol_IsReady()) {
            wirelessState = TRANSFER_WIRELESS_APPLICATION_READY;
        }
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

unsigned TransferWireless_GetParentCount(void)
{
    return parentCount;
}

const void *TransferWireless_GetParent(unsigned index)
{
    return parentDescriptor[index];
}

unsigned TransferWireless_GetParentLinkLevel(unsigned index)
{
    return parentLinkLevel[index];
}

void TransferWireless_SelectParent(unsigned index)
{
    selectedParent = index;
}
