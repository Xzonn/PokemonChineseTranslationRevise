#include "transfer_save.h"

typedef struct TransferApplicationArgs {
    u32 reserved[2];
    void *saveData;
} TransferApplicationArgs;

extern void *NativeSave_GetPCBoxes(void *saveData);
extern void *NativePCBoxes_GetBoxMon(void *pcBoxes, u32 box, u32 slot);
extern void NativePCBoxes_BufferBoxName(void *pcBoxes, u32 box, void *string);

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

void TransferSave_GetBoxName(const TransferSave *context, u32 box, u16 *output)
{
    struct {
        u16 capacity;
        u16 length;
        u32 magic;
        u16 characters[20];
    } string = {20, 0, 0xB6F8D2EC, {0}};
    NativePCBoxes_BufferBoxName(context->pcBoxes, box, &string);
    for (unsigned index = 0; index < 20; index++) output[index] = string.characters[index];
}
