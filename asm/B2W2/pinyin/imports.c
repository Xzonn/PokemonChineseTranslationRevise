#include <nds/ndstypes.h>

#define IMPORT __attribute__((naked))

#if defined(B) || defined(W)
#define IMPORT_WINDOW __attribute__((naked, target("arm")))
#else
#define IMPORT_WINDOW IMPORT
#endif

IMPORT_WINDOW void FillWindow(void *pixels, int value) {}
IMPORT void DrawText(void *font, void *pixels, int x, int y, const void *string, u32 color) {}
IMPORT_WINDOW void UpdateWindow(void *window) {}
IMPORT_WINDOW void *CreateWindow(int layer, int x, int y, int width, int height, int palette, int visible) {}
IMPORT_WINDOW void InitializeWindow(void *window) {}
IMPORT_WINDOW void ShowWindowLayer(int layer) {}
IMPORT void PlaySound(int sound) {}
IMPORT void DrawKeyboard(void *work, void *layout, int x, int y, int heap) {}
IMPORT int DeleteName(void *work) {}
