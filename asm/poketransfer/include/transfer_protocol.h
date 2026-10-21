#ifndef TRANSFER_PROTOCOL_H
#define TRANSFER_PROTOCOL_H

#include <nds/ndstypes.h>

void TransferProtocol_Open(void);
void TransferProtocol_Close(void);
void TransferProtocol_ReleaseResources(void);
void TransferProtocol_Init(unsigned aid);
void TransferProtocol_BuildFrame(u8 *frame);
void TransferProtocol_ReceiveFrame(const u8 *frame, unsigned length);
int TransferProtocol_IsReady(void);
const void *TransferProtocol_GetParameters(void);
unsigned TransferProtocol_GetAid(void);
int TransferProtocol_Send(unsigned aid, unsigned command, unsigned length, const void *body);
void TransferProtocol_Poll(void (*handler)(unsigned, const void *, unsigned));
void TransferProtocol_BeginSync(void);
int TransferProtocol_HasResources(void);
const void *TransferProtocol_GetResources(unsigned *length);
void TransferProtocol_Cancel(void);
int TransferProtocol_IsCancelled(void);

#endif
