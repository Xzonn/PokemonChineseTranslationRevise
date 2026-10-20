#include "transfer_save.h"

typedef struct TransferApplicationArgs {
    u32 reserved[2];
    void *saveData;
} TransferApplicationArgs;

extern void *NativeSave_GetPCBoxes(void *saveData);
extern void *NativePCBoxes_GetBoxMon(void *pcBoxes, u32 box, u32 slot);
extern u32 NativeBoxMon_GetValue(void *boxMon, int field, void *output);

void TransferSave_Init(TransferSave *context, const void *applicationArgs)
{
    const TransferApplicationArgs *args = applicationArgs;
    context->saveData = args->saveData;
    context->pcBoxes = NativeSave_GetPCBoxes(context->saveData);
}

void *TransferSave_GetBoxMon(const TransferSave *context, u32 box, u32 slot)
{
    return NativePCBoxes_GetBoxMon(context->pcBoxes, box, slot);
}

u32 TransferSave_GetSpecies(const TransferSave *context, u32 box, u32 slot)
{
    return NativeBoxMon_GetValue(TransferSave_GetBoxMon(context, box, slot), 5, NULL);
}

u32 TransferSave_CountBoxMons(const TransferSave *context, u32 box)
{
    u32 count = 0;
    for (u32 slot = 0; slot < 30; slot++)
    {
        if (NativeBoxMon_GetValue(TransferSave_GetBoxMon(context, box, slot), MON_DATA_SPECIES_EXISTS, NULL))
        {
            count++;
        }
    }
    return count;
}
