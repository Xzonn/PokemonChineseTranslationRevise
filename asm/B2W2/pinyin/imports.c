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
IMPORT_WINDOW void *FontAllocate(u32 heap, u32 size, int clear, const char *source, int line) {}
IMPORT_WINDOW void FontFree(void *data) {}
IMPORT_WINDOW void FontReadArchive(void *archive, u32 member, u32 offset, u32 size, void *data) {}
IMPORT void *FontCreate(int archive, int member, int mode, int widthMode, u32 heap) {}
IMPORT void WirelessSetup(void *scene) {}
IMPORT void GsyncSetup(void *scene) {}
