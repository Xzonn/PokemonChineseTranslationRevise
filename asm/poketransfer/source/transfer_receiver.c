#include <string.h>

#include "transfer_menu.h"
#include "transfer_receiver.h"
#include "transfer_wireless.h"

extern u8 OfficialClientBase[];
extern u8 NativeSystem[];
extern void *NativeHeap_Alloc(unsigned heap, unsigned size);
extern void NativeHeap_Free(void *memory);
extern void NativeSetVBlankCallback(void (*callback)(void *), void *argument);
extern void NativeOS_Terminate(void) __attribute__((noreturn));
extern void NativeGetCurrentDateTime(void *date, void *time);
extern void NativeSound_Stop(void);
extern void NativeSND_Init(void);
extern void *NativeSND_SharedWork;
extern void NativeSND_PushCommand(void *command);
extern unsigned NativeSND_GetCurrentTag(void);
extern int NativeSND_FlushCommand(unsigned flags);
extern void NativeSND_WaitForProc(unsigned tag);

static void *allocation;
static u8 *work;
static void (*receiverVBlank)(void);
static int initialized;
static int quitting;
static u32 displayModes[2];
static u16 screenPower;
static u8 videoBanks[9];
static const u16 videoControls[] = {0x240, 0x241, 0x242, 0x243, 0x244, 0x245, 0x246, 0x248, 0x249};
static u8 parentList[16 + 16 * 1416] __attribute__((aligned(4)));

static void *Address(unsigned address)
{
    if (address >= 0x023307E0 && address < 0x02358B20) return work + address - 0x023307E0;
    if (address >= 0x03000000 && address < 0x03000020) return work + 0x59000 + address - 0x03000000;
    if (address >= 0x01FF8000 && address < 0x01FF8320) return OfficialClientBase + 0x662A0 + address - 0x01FF8000;
    if (address >= 0x02320000 && address < 0x02330B44) return OfficialClientBase + 0x20 + address - 0x02320000;
    if (address >= 0x02358B20 && address < 0x02373AA0) return OfficialClientBase + 0x10B80 + address - 0x02358B20;
    if (address >= 0x023A4760 && address < 0x023DEF00) return OfficialClientBase + 0x2BB00 + address - 0x023A4760;
    return work + 0x28340 + address - 0x02373AA0;
}

static void Call(unsigned address)
{
    ((void (*)(void))Address(address | 1))();
}

static void VBlank(void *argument)
{
    (void)argument;
    if (receiverVBlank) receiverVBlank();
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
    NativeSound_Stop();
    NativeSND_Init();
    *(void **)Address(0x023589E0) = NativeSND_SharedWork;
}

void TransferReceiver_PushSoundCommand(unsigned *command)
{
    unsigned id = command[1];
    command[1] = id < 2 ? id : id == 2 ? 4 : id < 21 ? id + 3 : id + 4;
    NativeSND_PushCommand(command);
}

void TransferReceiver_WaitVBlank(void)
{
    if (receiverVBlank) receiverVBlank();
}

void *TransferReceiver_GetParents(void)
{
    const unsigned *metadata = (const unsigned *)OfficialClientBase;
    unsigned bitmap = 0;
    for (unsigned index = 0; index < TransferWireless_GetParentCount(); index++) {
        const u8 *descriptor = TransferWireless_GetParent(index);
        if (!*(const u16 *)(descriptor + 92)) continue;
        u8 *record = parentList + 16 + index * 1416;
        memcpy(record, OfficialClientBase + metadata[2] + 1416 * descriptor[178], 856);
        memcpy(record + 568, descriptor + 92, 64);
        memcpy(record + 544, descriptor + 156, 22);
        record[856] = 1;
        *(u16 *)(record + 1412) = TransferWireless_GetParentLinkLevel(index);
        bitmap |= 1 << index;
    }
    *(u16 *)(parentList + 2) = bitmap;
    return parentList;
}

void TransferReceiver_Scan(void *context)
{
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
    TransferReceiver_Return(Address(0x023897BC));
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
    NativeGetCurrentDateTime(Address(0x023555F4), Address(0x023555E8));
    (*(unsigned *)Address(0x023549F4))++;
}

void TransferReceiver_PollInput(void)
{
    u16 *keys = Address(0x02333D84);
    u16 held = (*(volatile u16 *)0x04000130 ^ 0x3FF) & 0x3FF;
    u16 changed = held ^ keys[3];
    keys[2] = held & changed;
    keys[4] = ~held & changed;
    keys[3] = held;
#if defined(GAME_HG) || defined(GAME_SS)
    const u16 *touchInput = (const u16 *)(NativeSystem + 0x60);
#else
    const u16 *touchInput = (const u16 *)(NativeSystem + 0x5C);
#endif
    unsigned touch = touchInput[3];
    unsigned previous = *(u32 *)Address(0x02333DA4);
    *(u32 *)Address(0x02333DA0) = touch ? (previous ? 2 : 1) : (previous ? 3 : 0);
    *(u32 *)Address(0x02333DA4) = touch;
    *(u16 *)Address(0x02333D98) = touchInput[0];
    *(u16 *)Address(0x02333D9A) = touchInput[1];
}

void TransferReceiver_Start(void)
{
    const unsigned *metadata = (const unsigned *)OfficialClientBase;
    allocation = NativeHeap_Alloc(91, 0x59020 + 32);
    if (!allocation) NativeOS_Terminate();
    work = (void *)(((unsigned)allocation + 31) & ~31U);
    memset(work, 0, 0x59020);
    memset(parentList, 0, sizeof(parentList));
    memcpy(work + 0x59000, OfficialClientBase + 0x665C0, 0x20);
    const unsigned *relocations = (const unsigned *)(OfficialClientBase + metadata[0]);
    for (unsigned index = 0; index < metadata[1]; index++) {
        *(void **)(OfficialClientBase + relocations[index * 2]) = work + relocations[index * 2 + 1];
    }
    displayModes[0] = *(volatile u32 *)0x04000000;
    displayModes[1] = *(volatile u32 *)0x04001000;
    screenPower = *(volatile u16 *)0x04000304;
    for (unsigned index = 0; index < 9; index++) videoBanks[index] = *(volatile u8 *)(0x04000000 + videoControls[index]);
    initialized = 0;
    quitting = 0;
    receiverVBlank = NULL;
    *(volatile u32 *)0x04000000 = 0;
    *(volatile u32 *)0x04001000 = 0;
    TransferWireless_Init();
}

static void InitializeDisplay(void)
{
    Call(0x0232D4A8);
    ((void (*)(unsigned))Address(0x0232D6D5))(511);
    ((void (*)(unsigned, void *, unsigned))Address(0x0232DE0C))(0, (void *)0x06800000, 0xA4000);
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
    *(volatile u16 *)0x0400006C = 0;
    *(volatile u16 *)0x0400106C = 0;
    *(volatile u32 *)0x04000000 = 0x210010;
    *(volatile u32 *)0x04001000 = 0x210010;
    Call(0x02324C70);
    Call(0x02324DB8);
    Call(0x0232573C);
    Call(0x023236FC);
    Call(0x02321DFC);
    Call(0x02367768);
    *(volatile u32 *)0x04000000 |= 0x10000;
    *(volatile u32 *)0x04001000 |= 0x10000;
    NativeSetVBlankCallback(VBlank, NULL);
    initialized = 1;
}

int TransferReceiver_Update(void)
{
    if (!initialized) {
        if (TransferWireless_GetState() != TRANSFER_WIRELESS_SCANNING) return 0;
        InitializeDisplay();
    }
    Call(0x02367604);
    if (TransferWireless_GetState() == TRANSFER_WIRELESS_APPLICATION_READY) return 2;
    return quitting && TransferWireless_GetState() == TRANSFER_WIRELESS_STOPPED;
}

void TransferReceiver_Stop(void)
{
    NativeSetVBlankCallback(NULL, NULL);
    ((void (*)(void *, unsigned))Address(0x0232A1FD))(Address(0x0233208C), 0);
    ((void (*)(void *, unsigned))Address(0x0232A1FD))(Address(0x0238A63C), 0);
    Call(0x023293B8);
    unsigned tag = NativeSND_GetCurrentTag();
    NativeSND_FlushCommand(1);
    NativeSND_WaitForProc(tag);
    NativeHeap_Free(allocation);
    work = NULL;
    *(volatile u32 *)0x04000000 = displayModes[0];
    *(volatile u32 *)0x04001000 = displayModes[1];
    for (unsigned index = 0; index < 9; index++) *(volatile u8 *)(0x04000000 + videoControls[index]) = videoBanks[index];
    *(volatile u16 *)0x04000304 = screenPower;
}
