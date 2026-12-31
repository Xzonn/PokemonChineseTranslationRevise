#include <string.h>

#include "transfer_download.h"
#include "transfer_wireless.h"

typedef struct TransferDownloadCallback {
    u16 api;
    u16 error;
    u16 state;
} TransferDownloadCallback;

extern int NativeWM_SetPortCallback(unsigned port, void (*callback)(const TransferDownloadCallback *), void *argument);
extern int NativeWM_SetMPDataToPortEx(void (*callback)(const TransferDownloadCallback *), void *argument, const void *data, unsigned length, unsigned bitmap, unsigned port, unsigned priority);
extern void NativeOS_Terminate(void) __attribute__((noreturn));

typedef struct TransferDownloadParent {
    u32 ggid;
    u16 tgid;
    u8 mac[6];
    u8 kind;
    u8 sequence;
    u8 file;
    unsigned lastSeen;
    u8 gameInfo[856];
    unsigned gameInfoParts;
} TransferDownloadParent;

static TransferDownloadParent parents[16];
static volatile TransferDownloadState downloadState;
static u32 selectedGGID;
static u8 selectedMAC[6];
static u8 request[30];
static u8 transmit[8] __attribute__((aligned(32)));
static u8 blocks[3048];
static volatile unsigned fileSize;
static volatile unsigned receivedSize;
static volatile unsigned blockCount;
static volatile unsigned epoch;
static volatile unsigned fragment;
static volatile int pending;
static volatile unsigned resetTarget;
static volatile unsigned updates;
static unsigned scanChannel;
static unsigned scanDeadline;
static u8 scanMAC[6];
static unsigned missedScans;
static int fileRequested;

static unsigned ReadHalf(const u8 *data)
{
    return data[0] | data[1] << 8;
}

static unsigned ReadWord(const u8 *data)
{
    return ReadHalf(data) | ReadHalf(data + 2) << 16;
}

static TransferDownloadParent *FindParent(const u8 *mac, unsigned ggid, unsigned tgid)
{
    for (unsigned index = 0; index < 16; index++) {
        TransferDownloadParent *parent = parents + index;
        if (TransferWireless_GetScanTime() - parent->lastSeen <= MB_PARENT_LIFETIME && parent->ggid == ggid && parent->tgid == tgid && !memcmp(parent->mac, mac, 6)) return parent;
    }
    return NULL;
}

static TransferDownloadParent *Observe(const u8 *data)
{
    unsigned ggid = ReadWord(data + 0x3C);
    unsigned tgid = ReadHalf(data + 0x40);
    TransferDownloadParent *parent = FindParent(data + 10, ggid, tgid);
    unsigned kind = data[0x4C] & 3;
    if (ReadHalf(data + 0x36) < 128 || data[0x42] < 112 || ReadWord(data + 0x48) != ggid || kind > 2) return NULL;
    unsigned count = kind ? 4 : 9;
    unsigned part = data[0x52];
    unsigned size = data[0x54];
    unsigned totalSize = kind ? 312 : 856;
    if (kind < 2 && (data[0x53] != count || part >= count || size != (part + 1 == count ? totalSize - part * 98 : 98))) return NULL;
    unsigned checksum = 0;
    for (unsigned offset = 0x50; offset < 0xB8; offset += 2) checksum += ReadHalf(data + offset);
    checksum = (checksum & 0xFFFF) + (checksum >> 16);
    checksum = (checksum & 0xFFFF) + (checksum >> 16);
    if (checksum != 0xFFFF) return NULL;
    unsigned now = TransferWireless_GetScanTime();
    if (kind == 2) {
        if (!parent || parent->sequence != data[0x4D] || parent->file != data[0x4C] >> 2) return NULL;
        parent->lastSeen = now;
        return parent;
    }
    if (!parent) {
        for (unsigned index = 0; index < 16; index++) {
            if (!parents[index].ggid || now - parents[index].lastSeen > MB_PARENT_LIFETIME || (parents[index].ggid == ggid && !memcmp(parents[index].mac, data + 10, 6))) {
                parent = parents + index;
                break;
            }
        }
        if (!parent) return NULL;
    }
    if (now - parent->lastSeen > MB_PARENT_LIFETIME || parent->ggid != ggid || parent->tgid != tgid || memcmp(parent->mac, data + 10, 6) || parent->kind != kind || parent->sequence != data[0x4D] || parent->file != data[0x4C] >> 2) {
        memset(parent, 0, sizeof(*parent));
        parent->ggid = ggid;
        parent->tgid = tgid;
        memcpy(parent->mac, data + 10, 6);
        parent->kind = kind;
        parent->sequence = data[0x4D];
        parent->file = data[0x4C] >> 2;
    }
    parent->lastSeen = now;
    memcpy(parent->gameInfo + (kind ? 544 : 0) + part * 98, data + 0x56, size);
    parent->gameInfoParts |= 1 << part;
    return parent;
}

void TransferDownload_Init(void)
{
    memset(parents, 0, sizeof(parents));
    downloadState = TRANSFER_DOWNLOAD_IDLE;
    epoch++;
    pending = 0;
    resetTarget = 0;
    updates = 0;
    scanChannel = 0;
}

int TransferDownload_IsScanning(void)
{
    return downloadState == TRANSFER_DOWNLOAD_SCAN_STATION || downloadState == TRANSFER_DOWNLOAD_SCAN_GFL;
}

int TransferDownload_Scanned(const void *callback)
{
    const u8 *data = callback;
    if (ReadHalf(data + 8) != 5) {
        if (scanChannel && ++missedScans > 4) scanChannel = 0;
        return 0;
    }
    missedScans = 0;
    unsigned ggid = ReadWord(data + 0x3C);
    unsigned attributes = data[0x43] & 3;
    if (TransferDownload_IsScanning()) {
        if (memcmp(selectedMAC, data + 10, 6)) return 0;
        if (downloadState == TRANSFER_DOWNLOAD_SCAN_GFL) {
            return ggid == 0x1380 && attributes == 1 && ReadHalf(data + 0x36) >= 116 && data[0x42] >= 100 && data[0x4C] == 4 && data[0xAA] <= 1;
        }
        return ggid == 0x00400120 && attributes == 3 && ReadHalf(data + 0x36) >= 16;
    }
    if (downloadState != TRANSFER_DOWNLOAD_IDLE || attributes != 3 || (ggid != 0x1380 && ggid != 0x00400120)) return 0;
    TransferDownloadParent *parent = Observe(data);
    if (parent && parent->gameInfoParts == (parent->kind ? 0xFU : 0x1FFU)) {
        scanChannel = 0;
        const u8 *title = parent->gameInfo + 568;
        return !memcmp(title, u"记忆连接", 8) || !memcmp(title, u"おもいでリンク", 14);
    }
    if (parent && !scanChannel) {
        scanChannel = ReadHalf(data + 0x10);
        memcpy(scanMAC, data + 10, 6);
        scanDeadline = TransferWireless_GetScanTime() + 8000 + MB_SCAN_TIME_NORMAL;
    }
    return 0;
}

unsigned TransferDownload_GetScanChannel(u8 *bssid)
{
    if (scanChannel && (int)(TransferWireless_GetScanTime() - scanDeadline) <= 0) {
        memcpy(bssid, scanMAC, 6);
        return scanChannel;
    }
    memset(bssid, 0xFF, 6);
    scanChannel = 0;
    return 0;
}

const void *TransferDownload_GetGameInfo(const void *descriptor)
{
    const u8 *data = descriptor;
    TransferDownloadParent *parent = FindParent(data + 4, ReadWord(data + 0x44), ReadHalf(data + 0x48));
    return parent && parent->gameInfoParts == (parent->kind ? 0xFU : 0x1FFU) ? parent->gameInfo : NULL;
}

void TransferDownload_Connect(const void *descriptor)
{
    const u8 *data = descriptor;
    if (downloadState == TRANSFER_DOWNLOAD_SCAN_GFL) {
        downloadState = TRANSFER_DOWNLOAD_GFL;
        return;
    }
    if (downloadState == TRANSFER_DOWNLOAD_SCAN_STATION) {
        downloadState = TRANSFER_DOWNLOAD_STATION_CONNECTING;
    } else {
        selectedGGID = ReadWord(data + 0x44);
        memcpy(selectedMAC, data + 4, 6);
        scanChannel = ReadHalf(data + 0x36);
        downloadState = TRANSFER_DOWNLOAD_CONNECTING;
    }
    memset(request, 0, sizeof(request));
    memcpy(request, &selectedGGID, sizeof(selectedGGID));
    unsigned length = *(const u16 *)0x02FFFC9A;
    request[4] = *(const u8 *)0x02FFFC82 & 15;
    request[5] = length > 10 ? 10 : length;
    memcpy(request + 6, (const void *)0x02FFFC86, request[5] * 2);
    if (downloadState == TRANSFER_DOWNLOAD_STATION_CONNECTING) {
        request[4] = 1;
        request[5] = 10;
        for (unsigned i = 0; i < 10; i++) {
            request[6 + i * 2] = 0x20;
            request[7 + i * 2] = 0;
        }
    }
    request[26] = 2;
    if (downloadState == TRANSFER_DOWNLOAD_CONNECTING) request[28] = data[0x54] >> 2;
    epoch++;
    fragment = 0;
    pending = 0;
    resetTarget = 0;
}

static void ResetTo(unsigned target)
{
    if (!resetTarget) resetTarget = target;
}

static void ReceivedMB(const TransferDownloadCallback *callback)
{
    if (callback->error || callback->state != 21 || ((const u16 *)callback)[9] != 0 || !TransferDownload_IsActive()) return;
    unsigned length = ((const u16 *)callback)[8];
    const u8 *data = ((const u8 *const *)callback)[3];
    if (!length || !data) return;
    unsigned type = data[0];
    if (type == 1 && downloadState == TRANSFER_DOWNLOAD_CONNECTING) downloadState = TRANSFER_DOWNLOAD_REQUEST;
    if ((type == 2 || type == 6) && (downloadState == TRANSFER_DOWNLOAD_REQUEST || downloadState == TRANSFER_DOWNLOAD_STATION_REQUEST)) ResetTo(3);
    if (type == 3) {
        if (downloadState == TRANSFER_DOWNLOAD_REQUEST) {
            downloadState = TRANSFER_DOWNLOAD_FILE_INFO;
        }
        if (downloadState == TRANSFER_DOWNLOAD_STATION_REQUEST) {
            downloadState = TRANSFER_DOWNLOAD_STATION_FILE_INFO;
        }
    }
    if (type == 4 && length >= 5 && downloadState == TRANSFER_DOWNLOAD_FILE_INFO) {
        downloadState = TRANSFER_DOWNLOAD_COMPLETE;
    }
    if (type == 5) {
        if (downloadState == TRANSFER_DOWNLOAD_BOOT_ACCEPTED) {
            ResetTo(2);
        } else if (downloadState == TRANSFER_DOWNLOAD_COMPLETE) {
            if (selectedGGID == 0x00400120) ResetTo(1);
            else downloadState = TRANSFER_DOWNLOAD_BOOT_ACCEPTED;
        }
    }
    if (!type && downloadState == TRANSFER_DOWNLOAD_STATION_FILE_INFO) {
        downloadState = TRANSFER_DOWNLOAD_STATION_LENGTH;
        fileRequested = 0;
    }
}

static void ReceivedLength(const TransferDownloadCallback *callback)
{
    if (downloadState != TRANSFER_DOWNLOAD_STATION_LENGTH || callback->error || callback->state != 21 || ((const u16 *)callback)[9] || ((const u16 *)callback)[8] != 4) return;
    const u8 *data = ((const u8 *const *)callback)[3];
    unsigned size = ReadWord(data);
    if (!size || size > sizeof(blocks) * 8 * 126) {
        ResetTo(3);
        return;
    }
    fileSize = size;
    blockCount = (size + 125) / 126;
    receivedSize = 0;
    memset(blocks, 0, sizeof(blocks));
    fileRequested = 0;
    downloadState = TRANSFER_DOWNLOAD_STATION_DATA;
}

static void ReceivedBlock(const TransferDownloadCallback *callback)
{
    if (downloadState != TRANSFER_DOWNLOAD_STATION_DATA || callback->error || callback->state != 21 || ((const u16 *)callback)[9]) return;
    unsigned length = ((const u16 *)callback)[8];
    const u8 *data = ((const u8 *const *)callback)[3];
    if (!data || length < 2) return;
    unsigned block = ReadHalf(data);
    if (block == 0xFFFE) return;
    if (block == 0xFFFF) {
        if (length == 2 && receivedSize == fileSize) ResetTo(2);
        return;
    }
    if (!fileRequested || block >= blockCount) return;
    unsigned size = fileSize - block * 126;
    if (size > 126) size = 126;
    if (length != size + 2 || (blocks[block / 8] & (1 << (block % 8)))) return;
    blocks[block / 8] |= 1 << (block % 8);
    receivedSize += size;
}

int TransferDownload_IsActive(void)
{
    return downloadState != TRANSFER_DOWNLOAD_IDLE && downloadState < TRANSFER_DOWNLOAD_GFL;
}

static void SendData(void);

void TransferDownload_Connected(void)
{
    if (downloadState == TRANSFER_DOWNLOAD_STATION_CONNECTING) downloadState = TRANSFER_DOWNLOAD_STATION_REQUEST;
    else if (selectedGGID == 0x00400120) downloadState = TRANSFER_DOWNLOAD_REQUEST;
    if (NativeWM_SetPortCallback(1, ReceivedMB, NULL)) NativeOS_Terminate();
    if (selectedGGID == 0x00400120) {
        if (NativeWM_SetPortCallback(13, ReceivedLength, NULL)) NativeOS_Terminate();
        if (NativeWM_SetPortCallback(15, ReceivedBlock, NULL)) NativeOS_Terminate();
    } else SendData();
}

static void Sent(const TransferDownloadCallback *callback)
{
    if (((const unsigned *)callback)[8] != epoch) return;
    pending = 0;
    if (selectedGGID != 0x00400120) SendData();
}

static void SendData(void)
{
    if (!TransferDownload_IsActive() || downloadState == TRANSFER_DOWNLOAD_RESETTING) return;
    if (TransferDownload_IsScanning()) return;
    if (resetTarget || pending) return;
    unsigned port = 1;
    unsigned type = 0;
    if (downloadState == TRANSFER_DOWNLOAD_REQUEST || downloadState == TRANSFER_DOWNLOAD_STATION_REQUEST) type = 7;
    else if (downloadState == TRANSFER_DOWNLOAD_FILE_INFO || downloadState == TRANSFER_DOWNLOAD_STATION_FILE_INFO) type = 8;
    else if (downloadState == TRANSFER_DOWNLOAD_COMPLETE) type = 10;
    else if (downloadState == TRANSFER_DOWNLOAD_BOOT_ACCEPTED) type = 11;
    else if (downloadState == TRANSFER_DOWNLOAD_STATION_LENGTH || downloadState == TRANSFER_DOWNLOAD_STATION_DATA) {
        if (fileRequested && (updates & 15)) return;
        port = downloadState == TRANSFER_DOWNLOAD_STATION_LENGTH ? 13 : 15;
    } else if (downloadState != TRANSFER_DOWNLOAD_CONNECTING) return;
    memset(transmit, 0, sizeof(transmit));
    if (type == 7) {
        fragment = (fragment + 1) % 5;
        transmit[0] = 7;
        transmit[1] = fragment;
        memcpy(transmit + 2, request + fragment * 6, 6);
    } else if (type) transmit[0] = type;
    else if (port != 1) memcpy(transmit, "rom0000d", 8);
    pending = 1;
    int previous = fileRequested;
    if (port != 1) fileRequested = 1;
    int result = NativeWM_SetMPDataToPortEx(Sent, (void *)epoch, transmit, sizeof(transmit), port == 1 ? 0xFFFF : 1, port, 3);
    if (result != 2) {
        pending = 0;
        fileRequested = previous;
        if (selectedGGID != 0x00400120) ResetTo(3);
    }
}

void TransferDownload_Update(void)
{
    updates++;
    if (TransferDownload_IsScanning() && updates >= 1800) ResetTo(3);
    if (selectedGGID == 0x00400120 && downloadState != TRANSFER_DOWNLOAD_CONNECTING) SendData();
}

int TransferDownload_ShouldReset(void)
{
    return resetTarget && downloadState != TRANSFER_DOWNLOAD_RESETTING;
}

int TransferDownload_ShouldDisconnect(void)
{
    return resetTarget == 2 && downloadState == TRANSFER_DOWNLOAD_BOOT_ACCEPTED;
}

void TransferDownload_Reset(void)
{
    epoch++;
    pending = 0;
    downloadState = TRANSFER_DOWNLOAD_RESETTING;
    if (NativeWM_SetPortCallback(1, NULL, NULL)) NativeOS_Terminate();
    if (NativeWM_SetPortCallback(13, NULL, NULL)) NativeOS_Terminate();
    if (NativeWM_SetPortCallback(15, NULL, NULL)) NativeOS_Terminate();
}

void TransferDownload_ResetComplete(int success)
{
    if (success && resetTarget == 1) {
        downloadState = TRANSFER_DOWNLOAD_SCAN_STATION;
        memcpy(scanMAC, selectedMAC, 6);
        missedScans = 0;
        scanDeadline = TransferWireless_GetScanTime() + 8000 + MB_SCAN_TIME_NORMAL;
    } else {
        scanChannel = 0;
        downloadState = success && resetTarget == 2 ? TRANSFER_DOWNLOAD_SCAN_GFL : TRANSFER_DOWNLOAD_FAILED;
    }
    updates = 0;
    resetTarget = 0;
}
