#ifndef TRANSFER_MENU_H
#define TRANSFER_MENU_H

#include <nds/ndstypes.h>

#if defined(GAME_D) || defined(GAME_P)
#define MENU_OVERLAY_ID 83
#define MENU_OPTION_COUNT 8
#define MENU_NEXT_APP 8
#define MENU_HEAP_ID 81
#define MENU_SCROLL_OFFSET 0x11C
#define MENU_IS_NEW_OFFSET 0x14C
#define MENU_ARROW_OFFSET 0x168
#define MENU_FRAME_TILE 1
#define MENU_OPTION_HEIGHT 2
#elif defined(GAME_Pt)
#define MENU_OVERLAY_ID 97
#define MENU_OPTION_COUNT 9
#define MENU_NEXT_APP 9
#define MENU_HEAP_ID 81
#define MENU_SCROLL_OFFSET 0x134
#define MENU_IS_NEW_OFFSET 0x164
#define MENU_ARROW_OFFSET 0x180
#define MENU_FRAME_TILE 1
#define MENU_OPTION_HEIGHT 2
#else
#define MENU_OVERLAY_ID 74
#define MENU_OPTION_COUNT 10
#define MENU_NEXT_APP 10
#define MENU_HEAP_ID 79
#define MENU_SCROLL_OFFSET 0x14C
#define MENU_IS_NEW_OFFSET 0x19C
#define MENU_ARROW_OFFSET 0x1B8
#define MENU_FRAME_TILE 0x3F7
#define MENU_OPTION_HEIGHT 4
#endif

typedef struct TransferWindow {
    void *bgConfig;
    u8 bgLayer;
    u8 x;
    u8 y;
    u8 width;
    u8 height;
    u8 palette;
    u16 baseTile;
    void *pixels;
} TransferWindow;

typedef struct TransferMenuWindow {
    int scrollable;
    int drawFrame;
    int clearBeforePrinting;
    int textRightAligned;
    TransferWindow *window;
    void *stringTemplate;
    int width;
    int height;
    int textX;
    int textY;
    int baseTile;
    int bgLayer;
    int textPalette;
    int textBank;
    int frameTile;
    int framePalette;
    int font;
    u32 textColor;
    u32 backgroundColor;
    int textEntry;
    int renderDelay;
} TransferMenuWindow;

typedef struct TransferMenuData {
    void *bgConfig;
    u8 originalFields[0x58];
    TransferWindow windows[MENU_OPTION_COUNT];
    int applications[MENU_OPTION_COUNT];
    int icons[MENU_OPTION_COUNT];
} TransferMenuData;

typedef int (*TransferRenderFunc)(TransferMenuData *, int, TransferMenuWindow *, int);

typedef struct TransferMenuOption {
    int application;
    int height;
    int message;
    TransferRenderFunc render;
} TransferMenuOption;

typedef struct TransferApplication {
    int (*init)(void *, int *);
    int (*main)(void *, int *);
    int (*exit)(void *, int *);
    int overlay;
} TransferApplication;

extern const TransferApplication NativeMenu_Template;
extern const TransferApplication TransferApplication_Template;
extern const TransferMenuOption TransferMenu_Options[MENU_OPTION_COUNT];

int NativeMenu_Init(void *manager, int *state);
int NativeMenu_Main(void *manager, int *state);
void NativeMenu_Queue(TransferMenuData *data);
int NativeMenu_Render(TransferMenuData *data);
void NativeMenu_ToggleGBA(int enabled);
void NativeMenu_InitWindow(TransferMenuWindow *window, TransferWindow *nativeWindow, int palette, int bank, int tile, int framePalette);
void NativeMenu_SetDimensions(TransferMenuWindow *window, int width, int height, int baseTile);
int NativeMenu_ShowWindow(void *bgConfig, TransferMenuWindow *window, int x, int y, int message);
void NativeMenu_StartFade(int fadeIn, int target, int *state, int waitState);

void *NativeApplication_GetData(void *manager);
void *NativeApplication_GetArgs(void *manager);
void NativeApplication_FreeData(void *manager);
void NativeHeap_Destroy(int heap);
int NativeOverlay_Load(int overlay, int mode);
void NativeOverlay_Unload(int overlay);
void NativeApplication_Enqueue(int overlay, const TransferApplication *application);
void NativeWindow_Fill(TransferWindow *window, int color);
void NativeWindow_Clear(TransferWindow *window);
void NativeWindow_Remove(TransferWindow *window);
void NativeWindow_DrawFrame(TransferWindow *window, int defer, int tile, int palette);
int NativeText_Print(TransferWindow *window, int font, const void *string, int x, int y, int speed, u32 color, void *callback);
void NativeSprite_SetVisible(void *sprite, int visible);
void NativeBg_Clear(void *bgConfig, int layer);
void NativeBg_Commit(void *bgConfig, int layer);
void NativeMenu_InitBackground(void *bgConfig, int layer, int size, int screenBase, int charBase);
void NativeWindow_LoadFrame(void *bgConfig, int layer, int tile, int palette, int frame, int heap);

void TransferMenu_Print(TransferWindow *window, const u16 *text, unsigned length, int y);

#endif
