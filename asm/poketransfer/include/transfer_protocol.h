#ifndef TRANSFER_PROTOCOL_H
#define TRANSFER_PROTOCOL_H

#include <nds/ndstypes.h>

void TransferProtocol_Open(void);
void TransferProtocol_Close(void);
void TransferProtocol_ReleaseResources(void);
void TransferProtocol_Init(unsigned aid);
void TransferProtocol_BuildFrame(u8 *frame);
unsigned TransferProtocol_ReceiveFrame(const u8 *frame, unsigned length);
unsigned TransferProtocol_ProcessFrames(void (*receive)(unsigned, const void *, unsigned), int closing);
int TransferProtocol_IsReady(void);
unsigned TransferProtocol_GetAid(void);
int TransferProtocol_Send(unsigned aid, unsigned command, unsigned length, const void *body, int pending);
void TransferProtocol_BeginSync(unsigned first, unsigned second);
void TransferProtocol_UpdateSync(void);
int TransferProtocol_HasResources(void);
const void *TransferProtocol_GetResources(unsigned *length);
int TransferProtocol_IsSyncPending(void);
int TransferProtocol_IsCancelled(void);
int TransferProtocol_IsSyncComplete(void *context, unsigned first, unsigned second);

#endif
