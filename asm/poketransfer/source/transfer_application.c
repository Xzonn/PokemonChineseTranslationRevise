#include "transfer_menu.h"
#include "transfer_save.h"
#include "transfer_protocol.h"
#include "transfer_wireless.h"
#include "transfer_client.h"
#include "transfer_receiver.h"

extern u8 NativeSystem[];

static TransferSave save;
static int clientActive;

static int Init(void *manager, int *state)
{
    (void)state;
    clientActive = 0;
    TransferSave_Init(&save, NativeApplication_GetArgs(manager));
    TransferProtocol_Open();
    TransferClient_OpenHeap();
    NativeOverlay_Load(APP_OVERLAY_ID + 2, 0);
    TransferReceiver_Start();
    return 1;
}

static int Main(void *manager, int *state)
{
    (void)manager;
    (void)state;
    *(volatile u32 *)(NativeSystem + 0x30) = 1;
    TransferWireless_Update(clientActive);
    if (clientActive) {
        return TransferClient_Update() && TransferWireless_GetState() == TRANSFER_WIRELESS_STOPPED;
    }
    int result = TransferReceiver_Update();
    if (result == 2) {
        TransferReceiver_Stop();
        NativeOverlay_Unload(APP_OVERLAY_ID + 2);
        TransferClient_CloseHeap();
        NativeOverlay_Load(APP_OVERLAY_ID + 1, 0);
        TransferClient_Start(&save);
        clientActive = 1;
        return 0;
    }
    return result;
}

static int Exit(void *manager, int *state)
{
    (void)manager;
    (void)state;
    TransferProtocol_Close();
    if (clientActive) {
        TransferClient_Stop();
        NativeOverlay_Unload(APP_OVERLAY_ID + 1);
    } else {
        TransferReceiver_Stop();
        NativeOverlay_Unload(APP_OVERLAY_ID + 2);
        TransferClient_CloseHeap();
    }
    NativeApplication_Enqueue(MENU_OVERLAY_ID, &NativeMenu_Template);
    return 1;
}

const TransferApplication TransferApplication_Template __attribute__((section(".application"))) = {
    Init, Main, Exit, -1,
};
