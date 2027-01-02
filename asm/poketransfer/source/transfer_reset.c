#include <nds/ndstypes.h>

#include "transfer_reset.h"

extern unsigned NativeWMSP_Reset;
extern u8 TransferReset_ARM7Start[];
extern u8 TransferReset_ARM7End[];
extern u8 TransferReset_Shared[];
extern void TransferReset_ARM7(void);
extern void TransferReset_Clean(const void *address, unsigned size);
extern void TransferReset_Invalidate(const void *address);
extern void *TransferReset_Exchange(void *expected, void *replacement);
extern void NativeOS_Terminate(void) __attribute__((noreturn));

static int installed;

void TransferReset_Install(void)
{
    if (installed) NativeOS_Terminate();
    TransferReset_Clean(TransferReset_ARM7Start, TransferReset_ARM7End - TransferReset_ARM7Start);
    TransferReset_Clean(TransferReset_Shared, 96);
    if (TransferReset_Exchange(&NativeWMSP_Reset, TransferReset_ARM7) != &NativeWMSP_Reset) NativeOS_Terminate();
    installed = 1;
}

int TransferReset_Finish(void)
{
    if (!installed) return 1;
    TransferReset_Invalidate(TransferReset_Shared + 64);
    if (*(volatile unsigned *)(TransferReset_Shared + 64)) return 0;
    if (TransferReset_Exchange(TransferReset_ARM7, &NativeWMSP_Reset) != TransferReset_ARM7) NativeOS_Terminate();
    installed = 0;
    return 1;
}
