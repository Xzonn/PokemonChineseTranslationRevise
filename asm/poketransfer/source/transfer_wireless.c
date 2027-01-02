#include <nds/ndstypes.h>
#include <string.h>

#include "transfer_wireless.h"
#include "transfer_protocol.h"
#include "transfer_download.h"
#include "transfer_reset.h"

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
extern unsigned NativeWM_GetMPSendBufferSize(void);
extern unsigned NativeWM_GetMPReceiveBufferSize(void);
extern int NativeWM_SetPortCallback(unsigned port, void (*callback)(const TransferWirelessCallback *), void *argument);
extern void NativeDC_InvalidateRange(void *address, unsigned size);
extern void NativeDC_FlushRange(void *address, unsigned size);
extern int NativeWM_SetMPDataToPortEx(void (*callback)(const TransferWirelessCallback *), void *argument, const void *data, unsigned length, unsigned bitmap, unsigned port, unsigned priority);
extern void NativeOS_Terminate(void) __attribute__((noreturn));
extern unsigned NativeOS_DisableInterrupts(void);
extern void NativeOS_RestoreInterrupts(unsigned state);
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
static unsigned sendBufferSize;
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
static volatile unsigned scanTicks;
#define PARENT_EXPIRATION (MB_PARENT_LIFETIME + 1)
static unsigned parentSeen[16];
static unsigned parentGeneration[16], displayedGeneration[16];
static int selectionExpired;
static volatile int selectedParent;
static u8 transmitFrame[48] __attribute__((aligned(32)));
static unsigned localAid;
static volatile int transmitPending;
static volatile int transmitComplete;
static volatile int outstandingFrames;
static volatile int disconnectPending;
static unsigned connectionEpoch;
static volatile int resetComplete;
static int mpKeyEventsInstalled;
typedef struct {
    u32 *site;
    u32 original;
    u32 handler;
} TransferMPPatch;
extern const TransferMPPatch TransferMP_Patches[], TransferMP_PatchesEnd[];
extern u8 TransferMP_ARM7Start[], TransferMP_ARM7End[];
extern u32 TransferMP_KeyEvents;
extern void TransferReset_Clean(const void *address, unsigned size);
extern unsigned TransferWireless_ExchangeWord(unsigned expected, unsigned replacement, u32 *address);
extern int NativeWM_Disconnect(void (*callback)(const TransferWirelessCallback *), unsigned aid);
typedef struct {
    u32 mask;
    u16 minFrequency, frequency, maxFrequency;
#if defined(GAME_D) || defined(GAME_P)
    u16 reservedParameters[6];
#endif
    u16 defaultRetryCount;
    u8 minPollBmpMode, singlePacketMode, ignoreFatalErrorMode, reserved;
} TransferMPParameter;
extern int NativeWMi_StartMP(void (*callback)(const TransferWirelessCallback *), void *receive, unsigned receiveSize, void *send, unsigned sendSize, const TransferMPParameter *parameter);
extern int NativeWM_SetLifeTime(void (*callback)(const TransferWirelessCallback *), unsigned table, unsigned cam, unsigned frame, unsigned mp);

static void StartScan(void);

enum {
    WM_NO_DATASET = 5,
    WM_SEND_FAILED = 15,
};

static void Sent(const TransferWirelessCallback *callback)
{
    if (((const unsigned *)callback)[8] != connectionEpoch || wirelessState == TRANSFER_WIRELESS_RESETTING) return;
    if (callback->error && callback->error != WM_NO_DATASET && callback->error != WM_SEND_FAILED) {
        wirelessState = TRANSFER_WIRELESS_FAILED;
    }
    if (!callback->error) {
        transmitComplete = 1;
        transmitPending = 0;
    }
}

static void SendPending(void)
{
    if (disconnectPending || transmitPending || outstandingFrames > 0 ||
        (wirelessState == TRANSFER_WIRELESS_CANCELLING && TransferProtocol_IsCancelled())) return;
    if (transmitComplete) {
        TransferProtocol_BuildFrame(transmitFrame);
        transmitComplete = 0;
    }
    NativeDC_FlushRange(sendBuffer, sendBufferSize);
    unsigned interrupts = NativeOS_DisableInterrupts();
    if (!disconnectPending && (wirelessState == TRANSFER_WIRELESS_CONNECTED || wirelessState == TRANSFER_WIRELESS_APPLICATION_READY || wirelessState == TRANSFER_WIRELESS_CANCELLING)) {
        transmitPending = 1;
        int result = NativeWM_SetMPDataToPortEx(Sent, (void *)connectionEpoch, transmitFrame, sizeof(transmitFrame), 0xFFFF, 14, 2);
        if (result == 2) outstandingFrames++;
        else {
            transmitPending = 0;
        }
    }
    NativeOS_RestoreInterrupts(interrupts);
}

static void Received(const TransferWirelessCallback *callback)
{
    if (wirelessState == TRANSFER_WIRELESS_RESETTING) return;
    if (TransferDownload_IsActive()) return;
    if (callback->error == WM_NO_DATASET) return;
    if (callback->error) {
        wirelessState = TRANSFER_WIRELESS_FAILED;
        return;
    }
    unsigned state = ((const u16 *)callback)[2];
    if ((state == 21 || state == 9) && (wirelessState == TRANSFER_WIRELESS_CONNECTED || wirelessState == TRANSFER_WIRELESS_APPLICATION_READY || wirelessState == TRANSFER_WIRELESS_CANCELLING)) {
        outstandingFrames--;
        if (state == 9 || ((const u16 *)callback)[9] != 0) return;
        unsigned length = ((const u16 *)callback)[8];
        unsigned error = TransferProtocol_ReceiveFrame(((const void *const *)callback)[3], length);
        if (error) {
            wirelessState = TRANSFER_WIRELESS_FAILED;
        }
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
    if (wirelessState == TRANSFER_WIRELESS_RESETTING) return;
    if (callback->error == 15 || callback->error == 9 || callback->error == 13) {
        return;
    }
    if (callback->error) {
        wirelessState = TRANSFER_WIRELESS_FAILED;
        return;
    }
    if (((const u16 *)callback)[2] == 10) {
        if (TransferDownload_IsActive()) {
            TransferDownload_Connected();
            return;
        }
        TransferProtocol_Init(localAid);
        outstandingFrames = 0;
        transmitComplete = 1;
        wirelessState = TRANSFER_WIRELESS_CONNECTED;
    }
}

static void RequestSubmitted(int result)
{
    if (result == 2) return;
    int closing = wirelessState == TRANSFER_WIRELESS_RESETTING || wirelessState == TRANSFER_WIRELESS_ENDING;
    if (closing) {
        if (wirelessState == TRANSFER_WIRELESS_RESETTING) TransferReset_Finish();
        NativeOS_Terminate();
    }
    wirelessState = TRANSFER_WIRELESS_FAILED;
}

static void StartMP(void)
{
    if (TransferDownload_IsActive()) {
        const TransferMPParameter parameter = {
            .mask = 0x1E07, .minFrequency = 1, .frequency = 1,
            .maxFrequency = 1, .ignoreFatalErrorMode = 1,
        };
        RequestSubmitted(NativeWMi_StartMP(MPStarted, receiveBuffer, sizeof(receiveBuffer), sendBuffer, sizeof(sendBuffer), &parameter));
        return;
    }
    unsigned receiveSize = NativeWM_GetMPReceiveBufferSize();
    sendBufferSize = NativeWM_GetMPSendBufferSize();
    if (receiveSize > sizeof(receiveBuffer) || sendBufferSize > sizeof(sendBuffer)) {
        NativeOS_Terminate();
    }
    int result = NativeWM_StartMP(MPStarted, receiveBuffer, receiveSize, sendBuffer, sendBufferSize, 2);
    RequestSubmitted(result);
}

static void Connected(const TransferWirelessCallback *callback)
{
    if (wirelessState == TRANSFER_WIRELESS_RESETTING) return;
    if (callback->error) {
        wirelessState = TRANSFER_WIRELESS_FAILED;
        return;
    }
    if (((const u16 *)callback)[4] == 9) {
        if (TransferDownload_IsActive()) {
            wirelessState = TRANSFER_WIRELESS_DISCONNECTED;
            return;
        }
        if (wirelessState == TRANSFER_WIRELESS_CONNECTED || wirelessState == TRANSFER_WIRELESS_APPLICATION_READY || wirelessState == TRANSFER_WIRELESS_CANCELLING)
            disconnectPending = 1;
        else if (wirelessState != TRANSFER_WIRELESS_RESETTING)
            wirelessState = TRANSFER_WIRELESS_FAILED;
        return;
    }
    if (((const u16 *)callback)[4] == 7) {
        localAid = ((const u16 *)callback)[5];
        wirelessState = TRANSFER_WIRELESS_MP_STARTING;
        StartMP();
    }
}

static void StartConnection(void)
{
    wirelessState = TRANSFER_WIRELESS_CONNECTING;
    int result = NativeWM_StartConnectEx(Connected, parentDescriptor[selectedParent], 0, 1, 0);
    RequestSubmitted(result);
}

static void SetMPKeyEvents(int enabled)
{
    if (enabled == mpKeyEventsInstalled) return;
    if (enabled) {
        TransferMP_KeyEvents = 0;
        TransferReset_Clean(&TransferMP_KeyEvents, sizeof(TransferMP_KeyEvents));
        TransferReset_Clean(TransferMP_ARM7Start, TransferMP_ARM7End - TransferMP_ARM7Start);
    }
    for (const TransferMPPatch *patch = TransferMP_Patches; patch < TransferMP_PatchesEnd; patch++) {
        u32 branch = 0xEA000000 | (((patch->handler - (u32)patch->site - 8) >> 2) & 0x00FFFFFF);
        u32 expected = enabled ? patch->original : branch;
        u32 replacement = enabled ? branch : patch->original;
        if (TransferWireless_ExchangeWord(expected, replacement, patch->site) != expected) NativeOS_Terminate();
    }
    mpKeyEventsInstalled = enabled;
}

static void LifeTimeSet(const TransferWirelessCallback *callback)
{
    if (callback->error) {
        wirelessState = TRANSFER_WIRELESS_FAILED;
    } else if (stopRequested) {
        wirelessState = TRANSFER_WIRELESS_READY;
    } else {
        StartConnection();
    }
}

void TransferWireless_ConnectApplication(void)
{
    SetMPKeyEvents(1);
    wirelessState = TRANSFER_WIRELESS_CONNECTING;
    int result = NativeWM_SetLifeTime(LifeTimeSet, 0xFFFF, 40, 5, 40);
    RequestSubmitted(result);
}

static void ScanEnded(const TransferWirelessCallback *callback)
{
    if (wirelessState != TRANSFER_WIRELESS_SCAN_ENDING) return;
    if (callback->error || selectionExpired) {
        wirelessState = TRANSFER_WIRELESS_FAILED;
        return;
    }
    wirelessState = TRANSFER_WIRELESS_READY;
    if (!stopRequested && selectedParent >= 0) {
        TransferDownload_Connect(parentDescriptor[selectedParent]);
        if (!TransferDownload_IsActive()) {
            wirelessState = TRANSFER_WIRELESS_CLIENT_STARTING;
            return;
        }
        StartConnection();
    }
}

static void SubmitEndScan(void)
{
    RequestSubmitted(NativeWM_EndScan(ScanEnded));
}

static void Scanned(const TransferWirelessCallback *callback)
{
    if (wirelessState != TRANSFER_WIRELESS_SCANNING) return;
    if (callback->error) {
        wirelessState = TRANSFER_WIRELESS_FAILED;
        return;
    }
    const u8 *data = (const u8 *)callback;
    unsigned state = ((const u16 *)callback)[4];
    if (state == 3) {
        return;
    }
    int accepted = 0;
    scanTicks += scanParameter.duration;
    accepted = TransferDownload_Scanned(callback);
    if (accepted && selectedParent < 0 && !selectionExpired) {
        NativeDC_InvalidateRange(scanDescriptor, sizeof(scanDescriptor));
        unsigned index = 0;
        while (index < parentCount && memcmp(parentDescriptor[index] + 2, scanDescriptor + 2, 6)) index++;
        if (index == parentCount) {
            index = 0;
            while (index < parentCount && scanTicks - parentSeen[index] < PARENT_EXPIRATION) index++;
        }
        if (index < 16) {
            if (index == parentCount || scanTicks - parentSeen[index] >= PARENT_EXPIRATION ||
                memcmp(parentDescriptor[index] + 2, scanDescriptor + 2, 6) ||
                memcmp(parentDescriptor[index] + 0x22, scanDescriptor + 0x22, 6)) parentGeneration[index]++;
            memcpy(parentDescriptor[index], scanDescriptor, sizeof(scanDescriptor));
            parentSeen[index] = scanTicks;
            parentLinkLevel[index] = *(const u16 *)(data + 18);
            if (index == parentCount) parentCount++;
            if (TransferDownload_IsScanning()) selectedParent = index;
        }
    }
    if (selectedParent >= 0 || stopRequested || selectionExpired) {
        wirelessState = TRANSFER_WIRELESS_SCAN_ENDING;
        SubmitEndScan();
        return;
    }
    StartScan();
}

static void SubmitScan(void)
{
    RequestSubmitted(NativeWM_StartScan(Scanned, &scanParameter));
}

static void StartScan(void)
{
    unsigned channel = TransferDownload_GetScanChannel(scanParameter.bssid);
    scanParameter.duration = channel ? MB_SCAN_TIME_LOCKING : MB_SCAN_TIME_NORMAL;
    if (channel) scanParameter.channel = channel;
    else
    {
        do {
            scanParameter.channel = scanParameter.channel % 13 + 1;
        } while (!(allowedChannels & (1 << (scanParameter.channel - 1))));
    }
    wirelessState = TRANSFER_WIRELESS_SCANNING;
    SubmitScan();
}

static void Reset(const TransferWirelessCallback *callback)
{
    CheckCallback(callback);
    resetComplete = 1;
}

static void ResetCompleted(void)
{
    connectionEpoch++;
    transmitPending = 0;
    transmitComplete = 0;
    TransferDownload_ResetComplete(1);
    if (!stopRequested && TransferDownload_IsScanning()) {
        selectedParent = -1;
        StartScan();
        return;
    }
    wirelessState = stopRequested ? TRANSFER_WIRELESS_READY : TRANSFER_WIRELESS_FAILED;
}

static void SubmitReset(void)
{
    RequestSubmitted(NativeWM_Reset(Reset));
}

static void DownloadDisconnected(const TransferWirelessCallback *callback)
{
    if (callback->error) {
        TransferDownload_ResetComplete(0);
        wirelessState = TRANSFER_WIRELESS_FAILED;
    } else resetComplete = 1;
}

static void StartReset(void)
{
    int disconnect = !stopRequested && wirelessState == TRANSFER_WIRELESS_MP_STARTING && TransferDownload_ShouldDisconnect();
    wirelessState = TRANSFER_WIRELESS_RESETTING;
    TransferDownload_Reset();
    if (disconnect) {
        resetComplete = 0;
        if (NativeWM_Disconnect(DownloadDisconnected, 0) != 2) {
            TransferDownload_ResetComplete(0);
            wirelessState = TRANSFER_WIRELESS_FAILED;
        }
        return;
    }
    TransferReset_Install();
    resetComplete = 0;
    SubmitReset();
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
    SetMPKeyEvents(0);
    wirelessState = TRANSFER_WIRELESS_DRIVER_ENDING;
    NativeWirelessDriver_Shutdown();
}

static void SubmitEnd(void)
{
    RequestSubmitted(NativeWM_End(Ended));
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
    TransferDownload_Init();
    resetComplete = 0;
    connectionEpoch++;
    stopRequested = 0;
    disconnectPending = 0;
    parentCount = 0;
    scanTicks = 0;
    selectionExpired = 0;
    memset(displayedGeneration, 0, sizeof(displayedGeneration));
    memset(parentGeneration, 0, sizeof(parentGeneration));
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

void TransferWireless_PollNetwork(void (*receive)(unsigned, const void *, unsigned))
{
    if (wirelessState != TRANSFER_WIRELESS_CONNECTED && wirelessState != TRANSFER_WIRELESS_APPLICATION_READY &&
        wirelessState != TRANSFER_WIRELESS_CANCELLING) return;
    int disconnected = disconnectPending;
    TransferProtocol_UpdateSync();
    SendPending();
    unsigned error = TransferProtocol_ProcessFrames(receive, stopRequested);
    if (error) {
        wirelessState = TRANSFER_WIRELESS_FAILED;
    } else if (disconnected) {
        wirelessState = TransferProtocol_IsCancelled() ? TRANSFER_WIRELESS_DISCONNECTED : TRANSFER_WIRELESS_FAILED;
    } else if (wirelessState == TRANSFER_WIRELESS_CONNECTED && TransferProtocol_IsReady())
        wirelessState = TRANSFER_WIRELESS_APPLICATION_READY;
}

void TransferWireless_Update(int clientActive)
{
    if (resetComplete) {
        if (!TransferReset_Finish()) return;
        resetComplete = 0;
        ResetCompleted();
    }
    TransferDownload_Update();
    if (TransferDownload_IsActive() && wirelessState != TRANSFER_WIRELESS_RESETTING && (TransferDownload_ShouldReset() || wirelessState == TRANSFER_WIRELESS_FAILED || wirelessState == TRANSFER_WIRELESS_DISCONNECTED || (stopRequested && wirelessState == TRANSFER_WIRELESS_MP_STARTING))) {
        StartReset();
    }
    if (wirelessState == TRANSFER_WIRELESS_DRIVER_STARTING && NativeWirelessDriver_IsReady()) {
        InitializeWM();
    }
    if (wirelessState == TRANSFER_WIRELESS_DRIVER_ENDING && !NativeWirelessDriver_Initialized()) {
        wirelessState = TRANSFER_WIRELESS_STOPPED;
    }
    if (!clientActive || stopRequested) TransferWireless_PollNetwork(NULL);
    if (wirelessState == TRANSFER_WIRELESS_APPLICATION_READY && stopRequested) {
        wirelessState = TransferProtocol_IsSyncPending() ? TRANSFER_WIRELESS_CANCELLING : TRANSFER_WIRELESS_DISCONNECTED;
    }
    if (stopRequested && (wirelessState == TRANSFER_WIRELESS_CONNECTED || wirelessState == TRANSFER_WIRELESS_FAILED ||
                          wirelessState == TRANSFER_WIRELESS_DISCONNECTED ||
                          (wirelessState == TRANSFER_WIRELESS_CANCELLING && TransferProtocol_IsCancelled()))) {
        StartReset();
    }
    if (wirelessState == TRANSFER_WIRELESS_READY && stopRequested) {
        wirelessState = TRANSFER_WIRELESS_ENDING;
        SubmitEnd();
    }
}

void TransferWireless_Stop(void)
{
    stopRequested = 1;
    if (wirelessState == TRANSFER_WIRELESS_CLIENT_STARTING) wirelessState = TRANSFER_WIRELESS_READY;
}

TransferWirelessState TransferWireless_GetState(void)
{
    return wirelessState;
}

unsigned TransferWireless_GetParentCount(void)
{
    return parentCount;
}

unsigned TransferWireless_GetScanTime(void)
{
    return scanTicks;
}

const void *TransferWireless_GetParent(unsigned index)
{
    if (index >= parentCount || scanTicks - parentSeen[index] >= PARENT_EXPIRATION) return NULL;
    displayedGeneration[index] = parentGeneration[index];
    return parentDescriptor[index];
}

unsigned TransferWireless_GetParentLinkLevel(unsigned index)
{
    return parentLinkLevel[index];
}

void TransferWireless_SelectParent(unsigned index)
{
    unsigned interrupts = NativeOS_DisableInterrupts();
    if (index < parentCount && scanTicks - parentSeen[index] < PARENT_EXPIRATION && displayedGeneration[index] == parentGeneration[index]) selectedParent = index;
    else selectionExpired = 1;
    NativeOS_RestoreInterrupts(interrupts);
}
