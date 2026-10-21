#include "transfer_menu.h"
#include "transfer_save.h"
#include "transfer_protocol.h"
#include "transfer_wireless.h"
#include "transfer_client.h"

static TransferSave save;
static int ready;
static int clientActive;
static int menuClosing;
static TransferWirelessState displayedState;

static void DrawStatus(TransferMenuData *data, TransferWirelessState state)
{
    static const u16 searching[] = {0x06CF, 0x0A32, 0x021E, 0x075B};
    static const u16 connecting[] = {0x0C7A, 0x06BB, 0x021E, 0x075B};
    static const u16 connected[] = {0x0C7A, 0x06BB, 0x0508, 0x0644};
    static const u16 failed[] = {0x0C7A, 0x06BB, 0x04B8, 0x0C07};
    static const u16 returning[] = {0x07DF, 0x046A, 0x0C74, 0x045B};
    const u16 *text = searching;
    if (state >= TRANSFER_WIRELESS_SCAN_ENDING && state <= TRANSFER_WIRELESS_CONNECTED) {
        text = connecting;
    }
    if (state == TRANSFER_WIRELESS_APPLICATION_READY) {
        text = connected;
    }
    if (state == TRANSFER_WIRELESS_FAILED) {
        text = failed;
    }
    if (state == TRANSFER_WIRELESS_CANCELLING || state == TRANSFER_WIRELESS_DISCONNECTED || state == TRANSFER_WIRELESS_RESETTING || state == TRANSFER_WIRELESS_ENDING || state == TRANSFER_WIRELESS_DRIVER_ENDING) {
        text = returning;
    }
    TransferMenu_Print(&data->windows[0], text, 4, 48);
    displayedState = state;
}

static void DrawApplication(TransferMenuData *data)
{
    static const u16 title[] = {0x0510, 0x0395, 0x0276, 0x0C84};
    static const u16 back[] = {0x012C, 0x00F6, 0x0C74, 0x045B};
    u16 countText[] = {0x0510, 0x0395, 0x07A8, 0x06FE, 0x00F6, 0x0121, 0x0121, 0x0121};
    unsigned count = 0;
    for (unsigned box = 0; box < 18; box++) {
        count += TransferSave_CountBoxMons(&save, box);
    }
    countText[5] += count / 100;
    countText[6] += count / 10 % 10;
    countText[7] += count % 10;
    for (unsigned index = 0; index < MENU_OPTION_COUNT; index++) {
        if (data->windows[index].bgConfig) {
            NativeWindow_Clear(&data->windows[index]);
            NativeWindow_Remove(&data->windows[index]);
        }
    }
    NativeBg_Clear(data->bgConfig, 0);
    NativeBg_Clear(data->bgConfig, 1);
    NativeBg_Clear(data->bgConfig, 2);
    *(int *)((u8 *)data + MENU_SCROLL_OFFSET) = 0;
    *(int *)((u8 *)data + MENU_SCROLL_OFFSET + 4) = 0;
    void **arrows = (void **)((u8 *)data + MENU_ARROW_OFFSET);
    NativeSprite_SetVisible(arrows[0], 0);
    NativeSprite_SetVisible(arrows[1], 0);
    TransferMenuWindow window;
    NativeMenu_InitWindow(&window, &data->windows[0], 1, 0, MENU_FRAME_TILE, 2);
    NativeMenu_SetDimensions(&window, 23, 10, 19);
    NativeMenu_ShowWindow(data->bgConfig, &window, 3, 1, -1);
    NativeWindow_Fill(window.window, 15);
    TransferMenu_Print(window.window, title, sizeof(title) / sizeof(title[0]), 0);
    TransferMenu_Print(window.window, countText, sizeof(countText) / sizeof(countText[0]), 32);
    TransferMenu_Print(window.window, back, sizeof(back) / sizeof(back[0]), 64);
    NativeWindow_DrawFrame(window.window, 0, window.frameTile, window.framePalette);
}

static int Init(void *manager, int *state)
{
    NativeOverlay_Load(MENU_OVERLAY_ID, 0);
    ready = 0;
    clientActive = 0;
    menuClosing = 0;
    displayedState = TRANSFER_WIRELESS_STOPPED;
    TransferSave_Init(&save, NativeApplication_GetArgs(manager));
    return NativeMenu_Init(manager, state);
}

static int Main(void *manager, int *state)
{
    if (clientActive) {
        TransferWireless_Update();
        return TransferClient_Update() && TransferWireless_GetState() == TRANSFER_WIRELESS_STOPPED;
    }
    if (menuClosing) {
        TransferWireless_Update();
        if (NativeMenu_Main(manager, state)) {
            NativeApplication_FreeData(manager);
            NativeHeap_Destroy(MENU_HEAP_ID);
            NativeMenu_ToggleGBA(0);
            NativeOverlay_Unload(MENU_OVERLAY_ID);
            NativeOverlay_Load(APP_OVERLAY_ID + 1, 0);
            TransferClient_Start(&save);
            clientActive = 1;
        }
        return 0;
    }
    TransferMenuData *data = NativeApplication_GetData(manager);
    *(int *)((u8 *)data + MENU_SCROLL_OFFSET + 8) = 12;
    if (*state == 5) {
        if (!ready) {
            DrawApplication(data);
            TransferProtocol_Open();
            TransferWireless_Init();
            ready = 1;
        }
        if ((*(volatile u16 *)0x04000130 & 2) == 0) {
            TransferWireless_Stop();
        }
        TransferWireless_Update();
        if (TransferWireless_GetState() == TRANSFER_WIRELESS_APPLICATION_READY) {
            NativeMenu_StartFade(0, 7, state, 8);
            menuClosing = 1;
            return 0;
        }
        TransferWirelessState wireless = TransferWireless_GetState();
        if (wireless != TRANSFER_WIRELESS_STOPPED && wireless != displayedState) {
            DrawStatus(data, wireless);
        }
        if (TransferWireless_GetState() == TRANSFER_WIRELESS_STOPPED) {
            NativeMenu_StartFade(0, 7, state, 8);
        }
        return 0;
    }
    int result = NativeMenu_Main(manager, state);
    *(int *)((u8 *)data + MENU_SCROLL_OFFSET + 8) = 12;
    return result;
}

static int Exit(void *manager, int *state)
{
    (void)state;
    TransferProtocol_Close();
    if (clientActive) {
        TransferClient_Stop();
        NativeOverlay_Unload(APP_OVERLAY_ID + 1);
    } else {
        NativeApplication_FreeData(manager);
        NativeHeap_Destroy(MENU_HEAP_ID);
        NativeMenu_ToggleGBA(0);
        NativeOverlay_Unload(MENU_OVERLAY_ID);
    }
    NativeApplication_Enqueue(MENU_OVERLAY_ID, &NativeMenu_Template);
    return 1;
}

const TransferApplication TransferApplication_Template __attribute__((section(".application"))) = {
    Init, Main, Exit, -1,
};
