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
static unsigned outgoingCommand;
static u8 incoming[2048];
static int incomingStarted;
static u8 receivedBytes[8192];
static volatile unsigned receiveRead, receiveWrite;
static u8 sequence;
static unsigned localAid;
static volatile int identityConfirmed;
static int cancelRequested;
static u16 syncToken;
static int syncPending;
static unsigned receivedSyncToken;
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
    unsigned interrupts = NativeOS_DisableInterrupts();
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
    NativeOS_RestoreInterrupts(interrupts);
}

static unsigned Message(unsigned command, const u8 *body, unsigned length, void (*receive)(unsigned, const void *, unsigned))
{
    if (command == 1 && !length) {
        if (outgoingLength + 5 > sizeof(outgoing)) return 0x3F4;
        Queue(2, body, 0);
        return 0;
    }
    if (command >= 0x400 && command <= 0x403 && receive) {
        if ((command == 0x400 || command == 0x401) && length != 8) return 1;
        if (command == 0x402 && (length < 4 || body[0] > 6 || length != 4U + body[0] * 136U)) return 1;
        if (command == 0x403 && length > 0x500) return 1;
        receive(command, body, length);
    }
    if (command == 15 && length == 4) {
        u32 control;
        memcpy(&control, body, sizeof(control));
        if ((control & 3) == 0) {
            resourceSize = control >> 2;
            if (resourceSize > 0x6F000) return 1;
            resources = TransferClient_AllocResources(resourceSize ? resourceSize : 1);
            if (!resources) return 1;
            resourceLength = 0;
            resourcesReady = 0;
        }
        if ((control & 3) == 1) {
            if (resources && resourceLength == resourceSize) resourcesReady = 1;
        }
    }
    if (command == 14) {
        if (!resources) return 0;
        if (length > resourceSize - resourceLength) return 1;
        memcpy(resources + resourceLength, body, length);
        resourceLength += length;
    }
    if (command == 4 && length == 16 && body[12] == localAid && body[14] == 4 && body[15] == 4) {
        identityConfirmed = 1;
    }
    if (command == 8 && length == 2) receivedSyncToken = body[0] | body[1] << 8;
    return 0;
}

void TransferProtocol_Open(void)
{
    resources = NULL;
    localAid = 0xFF;
    identityConfirmed = 0;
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
    incomingStarted = 0;
    receiveRead = receiveWrite = 0;
    sequence = 0;
    localAid = aid;
    identityConfirmed = 0;
    cancelRequested = 0;
    receivedSyncToken = 0xFF;
    syncPending = 0;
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
    memset(frame, 0, 48);
    frame[3] = 1;
    frame[4] = 0xFF;
    unsigned length = 0;
    int continuation = outgoingRemaining != 0;
    while (length < outgoingLength) {
        if (!outgoingRemaining) {
            unsigned next = 5 + ReadWord(outgoing + length + 2);
            if (length && next > 41 - length) break;
            outgoingCommand = ReadWord(outgoing + length);
            outgoingRemaining = next;
        }
        unsigned count = outgoingRemaining;
        if (count > 41 - length) count = 41 - length;
        length += count;
        outgoingRemaining -= count;
        if (length == 41) break;
    }
    if (length) {
        frame[2] = length;
        frame[4] = continuation ? 2 : 1;
        frame[5] = sequence++;
        memcpy(frame + 7, outgoing, length);
        outgoingLength -= length;
        memmove(outgoing, outgoing + length, outgoingLength);
        u16 crc = Checksum(frame + 2, 46);
        frame[0] = crc;
        frame[1] = crc >> 8;
    }
}

unsigned TransferProtocol_ReceiveFrame(const u8 *frame, unsigned size)
{
    if (!size) return 0;
    if (!frame || size < 7) return 1;
    if (frame[4] == 0xFF) return 0;
    if (!incomingStarted && (frame[4] & 2)) {
        return 0;
    }
    if (Checksum(frame + 2, size - 2) != (frame[0] | frame[1] << 8)) {
        return 0x3F2;
    }
    incomingStarted = 1;
    unsigned length = frame[2] + ((frame[4] & 8) ? 255 : 0);
    if (length > size - 7 || length > sizeof(receivedBytes) - (receiveWrite - receiveRead)) return 1;
    unsigned offset = receiveWrite % sizeof(receivedBytes);
    unsigned first = sizeof(receivedBytes) - offset;
    if (first > length) first = length;
    memcpy(receivedBytes + offset, frame + 7, first);
    memcpy(receivedBytes, frame + 7 + first, length - first);
    __asm__ volatile ("" ::: "memory");
    receiveWrite += length;
    return 0;
}

unsigned TransferProtocol_ProcessFrames(void (*receive)(unsigned, const void *, unsigned), int closing)
{
    unsigned end = receiveWrite;
    __asm__ volatile ("" ::: "memory");
    while (end - receiveRead >= 5) {
        u8 header[5];
        for (unsigned i = 0; i < sizeof(header); i++)
            header[i] = receivedBytes[(receiveRead + i) % sizeof(receivedBytes)];
        unsigned length = ReadWord(header + 2);
        if (end - receiveRead < sizeof(header) + length) break;
        unsigned command = ReadWord(header);
        if (header[4] & (1 << localAid)) {
            if (length > sizeof(incoming)) return 1;
            if (command >= 0x400 && command <= 0x403 && !receive && !closing) break;
            unsigned offset = (receiveRead + sizeof(header)) % sizeof(receivedBytes);
            unsigned first = sizeof(receivedBytes) - offset;
            if (first > length) first = length;
            memcpy(incoming, receivedBytes + offset, first);
            memcpy(incoming + first, receivedBytes, length - first);
        }
        __asm__ volatile ("" ::: "memory");
        receiveRead += sizeof(header) + length;
        if (header[4] & (1 << localAid)) {
            unsigned error = Message(command, incoming, length, receive);
            if (error) return error;
        }
    }
    return 0;
}

int TransferProtocol_IsReady(void)
{
    return identityConfirmed;
}

unsigned TransferProtocol_GetAid(void)
{
    return localAid;
}

int TransferProtocol_Send(unsigned aid, unsigned command, unsigned length, const void *body, int pending)
{
    unsigned interrupts = NativeOS_DisableInterrupts();
    int available = (identityConfirmed || command < 0x11) && outgoingLength + 5 + length <= sizeof(outgoing);
    if (pending && outgoingRemaining && outgoingCommand == command) available = 0;
    if (pending && available) {
        for (unsigned offset = outgoingRemaining; offset < outgoingLength; offset += 5 + ReadWord(outgoing + offset + 2)) {
            if (ReadWord(outgoing + offset) == command) {
                available = 0;
                break;
            }
        }
    }
    if (available) {
        unsigned offset = outgoingLength;
        Queue(command, body, length);
        outgoing[offset + 4] = aid == 255 ? 255 : 1 << aid;
    }
    NativeOS_RestoreInterrupts(interrupts);
    return available;
}

void TransferProtocol_BeginSync(unsigned first, unsigned second)
{
    unsigned interrupts = NativeOS_DisableInterrupts();
    syncToken = first + (second << 8);
    cancelRequested = 1;
    syncPending = 1;
    NativeOS_RestoreInterrupts(interrupts);
}

void TransferProtocol_UpdateSync(void)
{
    if (syncPending && identityConfirmed && outgoingLength + 9 <= sizeof(outgoing)) {
        const u8 synchronization[] = {syncToken, syncToken >> 8, 0xFF, 1};
        Queue(7, synchronization, sizeof(synchronization));
        syncPending = 0;
    }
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

int TransferProtocol_IsSyncPending(void)
{
    return cancelRequested && (syncPending || receivedSyncToken != syncToken);
}

int TransferProtocol_IsCancelled(void)
{
    return cancelRequested && !syncPending && receivedSyncToken == syncToken;
}

int TransferProtocol_IsSyncComplete(void *context, unsigned first, unsigned second)
{
    (void)context;
    return receivedSyncToken == first + (second << 8);
}
