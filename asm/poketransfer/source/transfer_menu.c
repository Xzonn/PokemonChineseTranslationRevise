#include "transfer_menu.h"

extern const TransferApplication TransferOverlay_Entry;

extern int NativeRender_Continue(TransferMenuData *, int, TransferMenuWindow *, int);
extern int NativeRender_MysteryGift(TransferMenuData *, int, TransferMenuWindow *, int);
extern int NativeRender_Ranger(TransferMenuData *, int, TransferMenuWindow *, int);
extern int NativeRender_Migration(TransferMenuData *, int, TransferMenuWindow *, int);
extern int NativeRender_Wii(TransferMenuData *, int, TransferMenuWindow *, int);
extern int NativeRender_WFC(TransferMenuData *, int, TransferMenuWindow *, int);
#if !defined(GAME_D) && !defined(GAME_P)
extern int NativeRender_WiiMessages(TransferMenuData *, int, TransferMenuWindow *, int);
#endif
#if defined(GAME_HG) || defined(GAME_SS)
extern int NativeRender_Pokewalker(TransferMenuData *, int, TransferMenuWindow *, int);

void TransferMenu_InitBackground(void *bgConfig, int layer, int size, int screenBase, int charBase)
{
    NativeMenu_InitBackground(bgConfig, layer, size, screenBase, 0x10000);
    NativeWindow_LoadFrame(bgConfig, layer, 0x3F7, 2, 0, MENU_HEAP_ID);
    NativeWindow_LoadFrame(bgConfig, layer, 0x3EE, 3, 1, MENU_HEAP_ID);
    (void)charBase;
}

void TransferMenu_Commit(void *bgConfig, int layer)
{
    NativeBg_Commit(bgConfig, layer);
    NativeBg_Commit(bgConfig, 2);
}

int TransferMenu_Render(TransferMenuData *data)
{
    NativeBg_Clear(data->bgConfig, 2);
    return NativeMenu_Render(data);
}
#endif

void TransferMenu_Print(TransferWindow *window, const u16 *text, unsigned length, int y)
{
    struct {
        u16 capacity;
        u16 length;
        u32 magic;
        u16 text[64];
    } string;
    string.capacity = 64;
    string.length = length;
    string.magic = 0xB6F8D2EC;
    for (unsigned index = 0; index < length; index++) {
        string.text[index] = text[index];
    }
    string.text[length] = 0xFFFF;
    NativeText_Print(window, 0, &string, 0, y, 0, 0x01020F, 0);
}

static int RenderTransfer(TransferMenuData *data, int option, TransferMenuWindow *window, int y)
{
    static const u16 title[] = {0x0510, 0x0395, 0x0276, 0x0C84};
    if (*(int *)((u8 *)data + MENU_IS_NEW_OFFSET)) {
        return 0;
    }
#if defined(GAME_HG) || defined(GAME_SS)
    window->bgLayer = 2;
    window->baseTile = 1;
#endif
    NativeMenu_ShowWindow(data->bgConfig, window, 3, y, -1);
    NativeWindow_Fill(window->window, 15);
    TransferMenu_Print(window->window, title, sizeof(title) / sizeof(title[0]), 0);
    NativeWindow_DrawFrame(window->window, 0, window->frameTile, window->framePalette);
    data->applications[option] = MENU_NEXT_APP;
    return 1;
}

#if defined(GAME_Pt)
static int RenderRanger(TransferMenuData *data, int option, TransferMenuWindow *window, int y)
{
    data->icons[option] = 1;
    return NativeRender_Ranger(data, option, window, y);
}

static int RenderWii(TransferMenuData *data, int option, TransferMenuWindow *window, int y)
{
    data->icons[option] = 1;
    return NativeRender_Wii(data, option, window, y);
}

static int RenderWFC(TransferMenuData *data, int option, TransferMenuWindow *window, int y)
{
    data->icons[option] = 2;
    return NativeRender_WFC(data, option, window, y);
}

static int RenderWiiMessages(TransferMenuData *data, int option, TransferMenuWindow *window, int y)
{
    data->icons[option] = 0;
    return NativeRender_WiiMessages(data, option, window, y);
}
#else
#define RenderRanger NativeRender_Ranger
#define RenderWii NativeRender_Wii
#define RenderWFC NativeRender_WFC
#define RenderWiiMessages NativeRender_WiiMessages
#endif

const TransferMenuOption TransferMenu_Options[MENU_OPTION_COUNT] = {
    {1, 10, 0, NativeRender_Continue},
    {2, MENU_OPTION_HEIGHT, 1, 0},
#if defined(GAME_HG) || defined(GAME_SS)
    {3, 4, 9, NativeRender_Pokewalker},
    {4, 4, 2, NativeRender_MysteryGift},
    {5, 4, 3, RenderRanger},
    {6, 4, 0, NativeRender_Migration},
    {7, 4, 11, RenderWii},
    {8, 4, 12, RenderWFC},
    {9, 4, 10, RenderWiiMessages},
#else
    {3, 2, 2, NativeRender_MysteryGift},
    {4, 2, 3, RenderRanger},
    {5, 2, 0, NativeRender_Migration},
    {6, 2, 10, RenderWii},
    {7, 2, 11, RenderWFC},
#if defined(GAME_Pt)
    {8, 2, 20, RenderWiiMessages},
#endif
#endif
    {MENU_NEXT_APP, 2, -1, RenderTransfer},
};

void TransferMenu_Queue(TransferMenuData *data)
{
    if (*(int *)((u8 *)data + 0x58) == MENU_NEXT_APP) {
        NativeApplication_Enqueue(APP_OVERLAY_ID, &TransferOverlay_Entry);
    } else {
        NativeMenu_Queue(data);
    }
}
