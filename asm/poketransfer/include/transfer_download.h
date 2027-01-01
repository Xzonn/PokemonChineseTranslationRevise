#ifndef TRANSFER_DOWNLOAD_H
#define TRANSFER_DOWNLOAD_H

#include <nds/ndstypes.h>

typedef enum TransferDownloadState {
    TRANSFER_DOWNLOAD_IDLE,
    TRANSFER_DOWNLOAD_CONNECTING,
    TRANSFER_DOWNLOAD_REQUEST,
    TRANSFER_DOWNLOAD_FILE_INFO,
    TRANSFER_DOWNLOAD_COMPLETE,
    TRANSFER_DOWNLOAD_BOOT_ACCEPTED,
    TRANSFER_DOWNLOAD_RESETTING,
    TRANSFER_DOWNLOAD_SCAN_STATION,
    TRANSFER_DOWNLOAD_STATION_CONNECTING,
    TRANSFER_DOWNLOAD_STATION_REQUEST,
    TRANSFER_DOWNLOAD_STATION_FILE_INFO,
    TRANSFER_DOWNLOAD_STATION_LENGTH,
    TRANSFER_DOWNLOAD_STATION_DATA,
    TRANSFER_DOWNLOAD_SCAN_GFL,
    TRANSFER_DOWNLOAD_GFL,
    TRANSFER_DOWNLOAD_FAILED,
} TransferDownloadState;

void TransferDownload_Init(void);
int TransferDownload_Scanned(const void *callback);
unsigned TransferDownload_GetScanChannel(u8 *bssid);
const void *TransferDownload_GetGameInfo(const void *descriptor);
void TransferDownload_Connect(const void *descriptor);
void TransferDownload_Connected(void);
void TransferDownload_Update(void);
int TransferDownload_IsActive(void);
int TransferDownload_IsScanning(void);
int TransferDownload_ShouldReset(void);
int TransferDownload_ShouldDisconnect(void);
void TransferDownload_Reset(void);
void TransferDownload_ResetComplete(int success);

#endif
