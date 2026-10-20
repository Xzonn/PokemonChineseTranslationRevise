#ifndef TRANSFER_PROTOCOL_H
#define TRANSFER_PROTOCOL_H

#include <nds/ndstypes.h>

void TransferProtocol_Init(unsigned aid);
void TransferProtocol_BuildFrame(u8 *frame);
void TransferProtocol_ReceiveFrame(const u8 *frame, unsigned length);
int TransferProtocol_IsReady(void);
void TransferProtocol_Cancel(void);
int TransferProtocol_IsCancelled(void);

#endif
