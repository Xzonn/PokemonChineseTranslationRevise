#include <nds/ndstypes.h>
#include <string.h>

#include "transfer_protocol.h"
#include "transfer_client.h"

extern void NativeMATH_CRC16InitTable(void *table, unsigned polynomial);
extern void NativeMATH_CRC16Update(const void *table, u16 *context, const void *data, unsigned length);
extern void NativeOS_Terminate(void) __attribute__((noreturn));
extern unsigned NativeOS_DisableInterrupts(void);
extern void NativeOS_RestoreInterrupts(unsigned state);

static u16 crcTable[256];
static u8 outgoing[2048];
static unsigned outgoingLength;
static unsigned outgoingRemaining;
static u8 incoming[2048];
static unsigned incomingLength;
static u8 messages[4096];
static unsigned messageLength;
static u8 sequence;
static unsigned localAid;
static int applicationReady;
static unsigned applicationStatus;
static u8 applicationParameters[8];
static int cancelRequested;
static volatile int cancelComplete;
static u8 *resources;
static unsigned resourceSize;
static unsigned resourceLength;
static volatile int resourcesReady;

static unsigned ReadWord(const u8 *data)
{
    return data[0] * 256 + data[1];
}

static u16 Checksum(const void *data, unsigned length)
{
    u16 crc = 0xFFFF;
    NativeMATH_CRC16Update(crcTable, &crc, data, length);
    return crc;
}

static void Queue(unsigned command, const void *body, unsigned length)
{
    if (outgoingLength + 5 + length > sizeof(outgoing)) {
        NativeOS_Terminate();
    }
    u8 *message = outgoing + outgoingLength;
    message[0] = command >> 8;
    message[1] = command;
    message[2] = length >> 8;
    message[3] = length;
    message[4] = 0xFF;
    memcpy(message + 5, body, length);
    outgoingLength += 5 + length;
}

static void Message(unsigned command, const u8 *body, unsigned length)
{
    if (command >= 0x400 && command <= 0x403 && applicationReady) {
        if (messageLength + 4 + length > sizeof(messages)) NativeOS_Terminate();
        messages[messageLength] = command >> 8;
        messages[messageLength + 1] = command;
        messages[messageLength + 2] = length >> 8;
        messages[messageLength + 3] = length;
        memcpy(messages + messageLength + 4, body, length);
        messageLength += 4 + length;
    }
    if (command == 15 && length == 4) {
        u32 control;
        memcpy(&control, body, sizeof(control));
        if ((control & 3) == 0) {
            resourceSize = control >> 2;
            if (resourceSize > 454656) {
                NativeOS_Terminate();
            }
            resources = TransferClient_AllocResources(resourceSize);
            resourceLength = 0;
            resourcesReady = 0;
        }
        if ((control & 3) == 1 && resourceLength == resourceSize) {
            resourcesReady = 1;
        }
    }
    if (command == 14) {
        if (resourceLength + length > resourceSize) {
            NativeOS_Terminate();
        }
        memcpy(resources + resourceLength, body, length);
        resourceLength += length;
    }
    if (command == 3 && length == 9) {
        u8 peer[16] = {0};
        memcpy(peer, (const void *)0x027FFCF4, 6);
        memcpy(peer + 6, body, 6);
        peer[12] = body[6];
        peer[13] = 1;
        peer[14] = 4;
        peer[15] = 4;
        Queue(4, peer, sizeof(peer));
    }
    if (command == 0x401 && length == sizeof(applicationParameters)) {
        memcpy(applicationParameters, body, length);
        applicationReady = 1;
    }
    if (command == 8 && length == 2 && cancelRequested && body[0] == 0x40 && body[1] == 4) {
        cancelComplete = 1;
    }
}

void TransferProtocol_Open(void)
{
    resources = NULL;
}

void TransferProtocol_Close(void)
{
    TransferProtocol_ReleaseResources();
}

void TransferProtocol_ReleaseResources(void)
{
    if (resources) TransferClient_ReleaseResources();
    resources = NULL;
    resourceSize = 0;
    resourceLength = 0;
    resourcesReady = 0;
}

void TransferProtocol_Init(unsigned aid)
{
    NativeMATH_CRC16InitTable(crcTable, 0x1021);
    outgoingLength = 0;
    outgoingRemaining = 0;
    incomingLength = 0;
    messageLength = 0;
    sequence = 0;
    localAid = aid;
    applicationReady = 0;
    applicationStatus = 0;
    cancelRequested = 0;
    cancelComplete = 0;
    resourceSize = 0;
    resourceLength = 0;
    resourcesReady = 0;
    u8 identity[9];
    memcpy(identity, (const void *)0x027FFCF4, 6);
    identity[6] = aid;
    identity[7] = 4;
    identity[8] = 0;
    Queue(3, identity, sizeof(identity));
}

void TransferProtocol_BuildFrame(u8 *frame)
{
    unsigned interrupts = NativeOS_DisableInterrupts();
    memset(frame, 0, 48);
    frame[3] = 3;
    frame[4] = 0xFF;
    unsigned length = 0;
    int continuation = outgoingRemaining != 0;
    while (length < outgoingLength) {
        if (!outgoingRemaining) outgoingRemaining = 5 + ReadWord(outgoing + length + 2);
        unsigned count = outgoingRemaining;
        if (count > 41 - length) count = 41 - length;
        length += count;
        outgoingRemaining -= count;
        if (length == 41) break;
    }
    if (length) {
        frame[2] = length;
        frame[4] = continuation ? 3 : 1;
        frame[5] = sequence++;
        memcpy(frame + 7, outgoing, length);
        outgoingLength -= length;
        memmove(outgoing, outgoing + length, outgoingLength);
        u16 crc = Checksum(frame + 2, 46);
        frame[0] = crc;
        frame[1] = crc >> 8;
    }
    NativeOS_RestoreInterrupts(interrupts);
}

void TransferProtocol_ReceiveFrame(const u8 *frame, unsigned size)
{
    if (frame[4] == 0xFF || Checksum(frame + 2, size - 2) != (frame[0] | frame[1] << 8)) {
        return;
    }
    if (!(frame[4] & 2)) {
        incomingLength = 0;
    }
    unsigned length = frame[2] + ((frame[4] & 8) ? 255 : 0);
    if (length > size - 7 || incomingLength + length > sizeof(incoming)) {
        NativeOS_Terminate();
    }
    memcpy(incoming + incomingLength, frame + 7, length);
    incomingLength += length;
    while (incomingLength >= 5) {
        unsigned bodyLength = ReadWord(incoming + 2);
        unsigned messageLength = 5 + bodyLength;
        if (incomingLength < messageLength) {
            break;
        }
        if (incoming[4] & (1 << localAid)) {
            Message(ReadWord(incoming), incoming + 5, bodyLength);
        }
        incomingLength -= messageLength;
        memmove(incoming, incoming + messageLength, incomingLength);
    }
}

int TransferProtocol_IsReady(void)
{
    return applicationReady;
}

const void *TransferProtocol_GetParameters(void)
{
    return applicationParameters;
}

unsigned TransferProtocol_GetAid(void)
{
    return localAid;
}

int TransferProtocol_Send(unsigned aid, unsigned command, unsigned length, const void *body)
{
    unsigned interrupts = NativeOS_DisableInterrupts();
    int available = outgoingLength + 5 + length <= sizeof(outgoing);
    if (available) {
        unsigned offset = outgoingLength;
        Queue(command, body, length);
        outgoing[offset + 4] = aid == 255 ? 255 : 1 << aid;
        if (command == 0x400 && length == 8 && ((const u8 *)body)[4] == 10) {
            memcpy(&applicationStatus, body, sizeof(applicationStatus));
        }
    }
    NativeOS_RestoreInterrupts(interrupts);
    return available;
}

void TransferProtocol_Poll(void (*handler)(unsigned, const void *, unsigned))
{
    u8 body[1280];
    while (messageLength) {
        unsigned interrupts = NativeOS_DisableInterrupts();
        unsigned command = ReadWord(messages);
        unsigned length = ReadWord(messages + 2);
        if (length > sizeof(body)) NativeOS_Terminate();
        memcpy(body, messages + 4, length);
        messageLength -= 4 + length;
        memmove(messages, messages + 4 + length, messageLength);
        NativeOS_RestoreInterrupts(interrupts);
        handler(command, body, length);
    }
}

void TransferProtocol_BeginSync(void)
{
    unsigned interrupts = NativeOS_DisableInterrupts();
    if (!cancelRequested) {
        const u8 synchronization[] = {0x40, 4, 0xFF, 1};
        cancelRequested = 1;
        Queue(7, synchronization, sizeof(synchronization));
    }
    NativeOS_RestoreInterrupts(interrupts);
}

int TransferProtocol_HasResources(void)
{
    return resourcesReady;
}

const void *TransferProtocol_GetResources(unsigned *length)
{
    *length = resourceLength;
    return resources;
}

void TransferProtocol_Cancel(void)
{
    unsigned interrupts = NativeOS_DisableInterrupts();
    if (!cancelRequested) {
        u8 status[] = {9, 0, 0, 0, 0x0A, 0, 0, 0};
        const u8 synchronization[] = {0x40, 4, 0xFF, 1};
        if (applicationStatus == 2 || applicationStatus == 3) {
            status[0] = 13;
        }
        cancelRequested = 1;
        Queue(0x400, status, sizeof(status));
        Queue(7, synchronization, sizeof(synchronization));
    }
    NativeOS_RestoreInterrupts(interrupts);
}

int TransferProtocol_IsCancelled(void)
{
    return cancelComplete;
}
