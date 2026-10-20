#ifndef TRANSFER_WIRELESS_H
#define TRANSFER_WIRELESS_H

typedef enum TransferWirelessState {
    TRANSFER_WIRELESS_STOPPED,
    TRANSFER_WIRELESS_DRIVER_STARTING,
    TRANSFER_WIRELESS_INITIALIZING,
    TRANSFER_WIRELESS_READY,
    TRANSFER_WIRELESS_ENDING,
    TRANSFER_WIRELESS_DRIVER_ENDING,
} TransferWirelessState;

void TransferWireless_Init(void);
void TransferWireless_Update(void);
void TransferWireless_Stop(void);
TransferWirelessState TransferWireless_GetState(void);

#endif
