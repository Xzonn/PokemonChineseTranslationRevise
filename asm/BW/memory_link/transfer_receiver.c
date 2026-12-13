#include <string.h>

#include <nds/ndstypes.h>
#include "transfer_receiver.h"
#include "transfer_wireless.h"
#include "transfer_download.h"

extern void NativeFS_InitFile(void *file);
extern int NativeFS_OpenFile(void *file, const char *path);
extern int NativeFS_ReadFile(void *file, void *destination, unsigned size);
extern int NativeFS_CloseFile(void *file);
extern u8 OfficialClientBase[];
extern int NativeTouch_GetPosition(int *x, int *y);
extern int NativeOS_IsRunOnTwl(void);
extern int NativeTP_GetUserInfo(s16 *calibration);
extern void NativeTP_SetCalibrateParam(const s16 *calibration);
extern int NativeTP_CalcCalibrateParam(s16 *calibration, unsigned rawX1, unsigned rawY1, unsigned x1, unsigned y1,
                                      unsigned rawX2, unsigned rawY2, unsigned x2, unsigned y2);
extern void *NativeHeap_Alloc(unsigned heap, unsigned size, int clear, const char *file, int line);
extern void NativeHeap_Free(void *memory);
extern void NativeSetVBlankCallback(void (*callback)(void *), void *argument);
extern void NativeOS_Terminate(void) __attribute__((noreturn));
extern unsigned NativeOS_DisableInterrupts(void);
extern void NativeOS_RestoreInterrupts(unsigned state);
extern void NativeGetCurrentDateTime(void *date, void *time);
extern void NativeSND_Init(void);
extern void *NativeSND_SharedWork;
extern void NativeSND_PushCommand(void *command);
extern unsigned NativeSND_GetCurrentTag(void);
extern int NativeSND_FlushCommand(unsigned flags);
extern void NativeSND_WaitForProc(unsigned tag);

static void *allocation;
static u8 *resources;
static u8 *work;
static void (*receiverVBlank)(void);
static int initialized;
static int quitting;
static int revealPending;
static int connectionFailed;
static u32 displayModes[2];
static u16 screenPower;
static u16 backgroundColors[2];
static u8 videoBanks[9];
static const u16 videoControls[] = {0x240, 0x241, 0x242, 0x243, 0x244, 0x245, 0x246, 0x248, 0x249};
static u8 *parentList;
static s16 calibration[4];

static void *Address(unsigned address)
{
    if (address >= 0x02334220 && address < 0x02364900) return work + address - 0x02334220;
    if (address >= 0x03000000 && address < 0x03000020) return work + 0x50DE0 + address - 0x03000000;
    if (address >= 0x01FF8000 && address < 0x01FF8320) return OfficialClientBase + 0x2BF00 + address - 0x01FF8000;
    if (address >= 0x02320000 && address < 0x02334584) return OfficialClientBase + 0x20 + address - 0x02320000;
    if (address >= 0x02364900 && address < 0x0237C240) return OfficialClientBase + 0x145C0 + address - 0x02364900;
    if (address >= 0x0237C240 && address < 0x023DACE0) return resources + address - 0x0237C240;
    return work + 0x306E0 + address - 0x02280220;
}

static void Call(unsigned address)
{
    ((void (*)(void))Address(address | 1))();
}

static void VBlank(void *argument)
{
    (void)argument;
    if (receiverVBlank) receiverVBlank();
    if (revealPending) {
        *(volatile u16 *)0x0400006C = 0;
        *(volatile u16 *)0x0400106C = 0;
        revealPending = 0;
    }
}

void TransferReceiver_SetIrq(unsigned mask, void (*callback)(void))
{
    if (mask & 1) receiverVBlank = callback;
}

int TransferReceiver_Idle(void)
{
    return 0;
}

void TransferReceiver_SoundInit(void)
{
    NativeSND_Init();
    *(void **)Address(0x023647C0) = NativeSND_SharedWork;
}

void TransferReceiver_PushSoundCommand(unsigned *command)
{
    unsigned id = command[1];
    command[1] = id < 2 ? id : id == 2 ? 4 : id < 21 ? id + 3 : id + 4;
    NativeSND_PushCommand(command);
}

void TransferReceiver_WaitVBlank(void)
{
}

void *TransferReceiver_GetParents(void)
{
    unsigned bitmap = 0;
    for (unsigned index = 0; index < TransferWireless_GetParentCount(); index++) {
        unsigned interrupts = NativeOS_DisableInterrupts();
        const u8 *descriptor = TransferWireless_GetParent(index);
        u8 *record = parentList + 16 + index * 1416;
        const void *gameInfo = descriptor ? TransferDownload_GetGameInfo(descriptor) : NULL;
        if (!gameInfo) {
            NativeOS_RestoreInterrupts(interrupts);
            continue;
        }
        memcpy(record, gameInfo, 856);
        record[856] = 1;
        *(u16 *)(record + 1412) = TransferWireless_GetParentLinkLevel(index);
        NativeOS_RestoreInterrupts(interrupts);
        bitmap |= 1 << index;
    }
    *(u16 *)(parentList + 2) = bitmap;
    return parentList;
}

void TransferReceiver_Scan(void *context)
{
    if (TransferWireless_GetState() == TRANSFER_WIRELESS_STOPPED) {
        connectionFailed = 0;
        TransferWireless_Init();
    }
    *(int *)((u8 *)context + 3660) = 3;
    *(int *)((u8 *)context + 3656) = 21;
}

void TransferReceiver_Connect(unsigned parent)
{
    TransferWireless_SelectParent(parent);
}

void TransferReceiver_Quit(void)
{
    if (!quitting) TransferWireless_Stop();
    quitting = 1;
}

void TransferReceiver_Return(void *context)
{
    TransferWireless_Stop();
    *(int *)((u8 *)context + 3664) = 0;
    *(int *)((u8 *)context + 3656) = 18;
}

void TransferReceiver_CancelConnection(void)
{
    TransferReceiver_Return(Address(0x0228D96C));
}

void TransferReceiver_GetDate(unsigned *date)
{
    unsigned time[3];
    NativeGetCurrentDateTime(date, time);
}

void TransferReceiver_GetTime(unsigned *time)
{
    unsigned date[4];
    NativeGetCurrentDateTime(date, time);
}

void TransferReceiver_PollSystem(void)
{
    NativeGetCurrentDateTime(Address(0x0235913C), Address(0x02359130));
    (*(unsigned *)Address(0x0235853C))++;
}

void TransferReceiver_PollInput(void)
{
    u16 *keys = Address(0x023378C4);
    u16 held = (*(volatile u16 *)0x04000130 ^ 0x3FF) & 0x3FF;
    u16 changed = held ^ keys[3];
    keys[2] = held & changed;
    keys[4] = ~held & changed;
    keys[3] = held;
    int x, y;
    unsigned touch = NativeTouch_GetPosition(&x, &y);
    unsigned previous = *(u32 *)Address(0x023378E4);
    *(u32 *)Address(0x023378E0) = touch ? (previous ? 2 : 1) : (previous ? 3 : 0);
    *(u32 *)Address(0x023378E4) = touch;
    if (touch != previous) *(u32 *)Address(0x023378DC) = 0;
    else if (touch) (*(u32 *)Address(0x023378DC))++;
    if (touch) {
        *(u16 *)Address(0x023378D8) = x;
        *(u16 *)Address(0x023378DA) = y;
    }
}

void TransferReceiver_Start(void)
{
    if (NativeOS_IsRunOnTwl()) {
        const struct { u16 rawX, rawY; u8 x, y; } *points = (const void *)0x02000430;
        s16 twl[4];
        NativeTP_GetUserInfo(calibration);
        if (!NativeTP_CalcCalibrateParam(twl, points[0].rawX, points[0].rawY, points[0].x, points[0].y,
                                        points[1].rawX, points[1].rawY, points[1].x, points[1].y))
            NativeTP_SetCalibrateParam(twl);
    }
    u32 file[20];
    const unsigned *metadata = (const unsigned *)OfficialClientBase;
    allocation = NativeHeap_Alloc(1, metadata[3] + 0x50E00 + 64 + 16 + 16 * 1416, 0, __FILE__, __LINE__);
    if (!allocation) NativeOS_Terminate();
    resources = (void *)(((unsigned)allocation + 31) & ~31U);
    NativeFS_InitFile(file);
    if (!NativeFS_OpenFile(file, "/dl_rom/receiver.dat")) NativeOS_Terminate();
    if (NativeFS_ReadFile(file, resources, metadata[3]) != (int)metadata[3]) NativeOS_Terminate();
    if (!NativeFS_CloseFile(file)) NativeOS_Terminate();
    work = (void *)(((unsigned)resources + metadata[3] + 31) & ~31U);
    parentList = work + 0x50E00;
    memset(work, 0, 0x50E00 + 16 + 16 * 1416);
    memcpy(work + 0x50DE0, OfficialClientBase + 0x2C220, 0x20);
    const unsigned *relocations = (const unsigned *)(OfficialClientBase + metadata[0]);
    for (unsigned index = 0; index < metadata[1]; index++) {
        unsigned offset = relocations[index * 2];
        unsigned value = relocations[index * 2 + 1];
        void **destination = (void **)(offset & 0x80000000 ? resources + (offset & 0x7FFFFFFF) : OfficialClientBase + offset);
        *destination = value & 0x80000000 ? resources + (value & 0x7FFFFFFF) : work + value;
    }
    displayModes[0] = *(volatile u32 *)0x04000000;
    displayModes[1] = *(volatile u32 *)0x04001000;
    screenPower = *(volatile u16 *)0x04000304;
    backgroundColors[0] = *(volatile u16 *)0x05000000;
    backgroundColors[1] = *(volatile u16 *)0x05000400;
    for (unsigned index = 0; index < 9; index++) videoBanks[index] = *(volatile u8 *)(0x04000000 + videoControls[index]);
    initialized = 0;
    quitting = 0;
    revealPending = 0;
    connectionFailed = 0;
    receiverVBlank = NULL;
    *(volatile u16 *)0x0400006C = 0x8010;
    *(volatile u16 *)0x0400106C = 0x8010;
    *(volatile u32 *)0x04000000 = 0x10000;
    *(volatile u32 *)0x04001000 = 0x10000;
    TransferWireless_Init();
}

static void InitializeDisplay(void)
{
    Call(0x02330D20);
    ((void (*)(unsigned))Address(0x02330F4D))(511);
    ((void (*)(unsigned, void *, unsigned))Address(0x02331684))(0, (void *)0x06800000, 0xA4000);
    *(volatile u8 *)0x04000240 = 0x81;
    *(volatile u8 *)0x04000241 = 0x82;
    *(volatile u8 *)0x04000242 = 0x84;
    *(volatile u8 *)0x04000243 = 0x84;
    *(volatile u8 *)0x04000244 = 0;
    *(volatile u8 *)0x04000245 = 0;
    *(volatile u8 *)0x04000246 = 0;
    *(volatile u8 *)0x04000248 = 0;
    *(volatile u8 *)0x04000249 = 0;
    *(volatile u16 *)0x04000304 = 0x820F;
    *(volatile u16 *)0x0400006C = 0x8010;
    *(volatile u16 *)0x0400106C = 0x8010;
    *(volatile u32 *)0x04000000 = 0x210010;
    *(volatile u32 *)0x04001000 = 0x210010;
    Call(0x02324CF0);
    Call(0x02324E38);
    *(unsigned *)Address(0x02357F9C) = 6;
    Call(0x023257BC);
    Call(0x02323780);
    Call(0x02322AA0);
    Call(0x02373660);
    *(volatile u32 *)0x04000000 |= 0x10000;
    *(volatile u32 *)0x04001000 |= 0x10000;
    NativeSetVBlankCallback(VBlank, NULL);
    revealPending = 1;
    initialized = 1;
}

int TransferReceiver_Update(void)
{
    if (!initialized) {
        TransferWirelessState state = TransferWireless_GetState();
        if (state != TRANSFER_WIRELESS_SCANNING && state != TRANSFER_WIRELESS_FAILED) return 0;
        InitializeDisplay();
    }
    if (!quitting && !connectionFailed && TransferWireless_GetState() == TRANSFER_WIRELESS_FAILED) {
        connectionFailed = 1;
        TransferWireless_Stop();
    }
    if (!quitting && connectionFailed == 1 && TransferWireless_GetState() == TRANSFER_WIRELESS_STOPPED) {
        u8 *context = Address(0x0228D96C);
        *(int *)(context + 3660) = 14;
        *(int *)(context + 3656) = 21;
        connectionFailed = 2;
    }
    Call(0x023734FC);
    Call(0x02323F04);
    if (!quitting && (TransferWireless_GetState() == TRANSFER_WIRELESS_CLIENT_STARTING ||
                      TransferWireless_GetState() == TRANSFER_WIRELESS_APPLICATION_READY)) return 2;
    return quitting && TransferWireless_GetState() == TRANSFER_WIRELESS_STOPPED;
}

void TransferReceiver_Stop(void)
{
    if (NativeOS_IsRunOnTwl()) NativeTP_SetCalibrateParam(calibration);
    revealPending = 0;
    *(volatile u16 *)0x0400006C = 0x8010;
    *(volatile u16 *)0x0400106C = 0x8010;
    NativeSetVBlankCallback(NULL, NULL);
    ((void (*)(void *, unsigned))Address(0x0232DA75))(Address(0x02335BCC), 0);
    ((void (*)(void *, unsigned))Address(0x0232DA75))(Address(0x0228E7EC), 0);
    Call(0x023295CC);
    unsigned tag = NativeSND_GetCurrentTag();
    NativeSND_FlushCommand(1);
    NativeSND_WaitForProc(tag);
    NativeHeap_Free(allocation);
    work = NULL;
    *(volatile u16 *)0x05000000 = backgroundColors[0];
    *(volatile u16 *)0x05000400 = backgroundColors[1];
    *(volatile u32 *)0x04000000 = (displayModes[0] & ~0x30080U) | 0x10000;
    *(volatile u32 *)0x04001000 = (displayModes[1] & ~0x30080U) | 0x10000;
    for (unsigned index = 0; index < 9; index++) *(volatile u8 *)(0x04000000 + videoControls[index]) = videoBanks[index];
    *(volatile u16 *)0x04000304 = screenPower;
}
