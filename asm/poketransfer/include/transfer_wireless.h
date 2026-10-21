#ifndef TRANSFER_WIRELESS_H
#define TRANSFER_WIRELESS_H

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
} TransferWirelessState;

void TransferWireless_Init(void);
void TransferWireless_Update(void);
void TransferWireless_Stop(void);
TransferWirelessState TransferWireless_GetState(void);
unsigned TransferWireless_GetParentCount(void);
const void *TransferWireless_GetParent(unsigned index);
unsigned TransferWireless_GetParentLinkLevel(unsigned index);
void TransferWireless_SelectParent(unsigned index);

#endif
