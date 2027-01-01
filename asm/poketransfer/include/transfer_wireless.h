#ifndef TRANSFER_WIRELESS_H
#define TRANSFER_WIRELESS_H

enum {
    MB_SCAN_TIME_NORMAL = 10,
    MB_SCAN_TIME_LOCKING = 220,
    MB_PARENT_LIFETIME = 60000 + MB_SCAN_TIME_NORMAL,
};

typedef enum TransferWirelessState {
    TRANSFER_WIRELESS_STOPPED,
    TRANSFER_WIRELESS_DRIVER_STARTING,
    TRANSFER_WIRELESS_INITIALIZING,
    TRANSFER_WIRELESS_READY,
    TRANSFER_WIRELESS_ENDING,
    TRANSFER_WIRELESS_DRIVER_ENDING,
    TRANSFER_WIRELESS_SCANNING,
    TRANSFER_WIRELESS_SCAN_ENDING,
    TRANSFER_WIRELESS_CONNECTING,
    TRANSFER_WIRELESS_MP_STARTING,
    TRANSFER_WIRELESS_CONNECTED,
    TRANSFER_WIRELESS_RESETTING,
    TRANSFER_WIRELESS_FAILED,
    TRANSFER_WIRELESS_APPLICATION_READY,
    TRANSFER_WIRELESS_CANCELLING,
    TRANSFER_WIRELESS_DISCONNECTED,
    TRANSFER_WIRELESS_CLIENT_STARTING,
} TransferWirelessState;

void TransferWireless_Init(void);
void TransferWireless_Update(int clientActive);
void TransferWireless_PollNetwork(void (*receive)(unsigned, const void *, unsigned));
void TransferWireless_Stop(void);
TransferWirelessState TransferWireless_GetState(void);
void TransferWireless_ConnectApplication(void);
unsigned TransferWireless_GetParentCount(void);
unsigned TransferWireless_GetScanTime(void);
const void *TransferWireless_GetParent(unsigned index);
unsigned TransferWireless_GetParentLinkLevel(unsigned index);
void TransferWireless_SelectParent(unsigned index);

#endif
