#ifndef TRANSFER_SAVE_H
#define TRANSFER_SAVE_H

#include <nds/ndstypes.h>

typedef struct TransferSave {
    void *saveData;
    void *pcBoxes;
} TransferSave;

void TransferSave_Init(TransferSave *context, const void *applicationArgs);
void *TransferSave_GetBoxMon(const TransferSave *context, u32 box, u32 slot);
u32 TransferSave_GetSpecies(const TransferSave *context, u32 box, u32 slot);
void TransferSave_GetBoxName(const TransferSave *context, u32 box, u16 *output);
u32 TransferSave_CountBoxMons(const TransferSave *context, u32 box);

#endif
