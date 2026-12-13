#include <nds/ndstypes.h>

typedef struct {
    void *save;
    u8 reserved04[0x54];
    void *font, *messages, *words;
    struct {
        u16 capacity, length;
        u32 signature;
        u16 text[];
    } *string;
    void *queue;
    u8 reserved6C[0x8C];
    void *frames[8], *frameManager, *blink;
    u8 list[8], position, result, subSeq, wait, continueResult, buttonSeq, buttonCount;
    s8 cursor;
    int scroll, scrollCount, scrollSpeed;
} Menu;

extern int Native_MenuInitWait(Menu *menu);
extern int Native_MenuMain(Menu *menu);
extern int Native_MenuRelease(Menu *menu);
extern int Native_MenuEnd(void *proc, int *state, void *args, Menu *menu);
extern void Native_ListPalette(Menu *menu, unsigned item, int y, unsigned palette);
extern int Native_Button(Menu *menu, unsigned next);
extern void Native_PlaySound(unsigned sound);
extern unsigned Native_Keys(void);
extern unsigned Native_Repeat(void);
extern void Native_Blink(void *blink);
extern void *Native_CreateWindow(unsigned bg, unsigned x, unsigned y, unsigned width, unsigned height, unsigned palette, unsigned type);
extern void Native_DeleteWindow(void *window);
extern void Native_UpdateWindow(void *window);
extern void *Native_Bitmap(void *window);
extern void Native_AddFrame(void *frames, int index, int bg, int width, int height);
extern void Native_BindWindow(void *frames, int index, void *window);
extern void *Native_FrameBuffer(void *frames, int index);
extern void Native_LoadScreen(unsigned bg);
extern void Native_WriteScreen(unsigned bg, unsigned x, unsigned y, unsigned width, unsigned height, void *source, unsigned sx, unsigned sy, unsigned sw, unsigned sh);
extern void Native_Print(void *queue, void *bitmap, unsigned x, unsigned y, void *text, void *font, unsigned color);
extern void NativeProc_Free(void *proc);
extern void NativeHeap_Delete(unsigned heap);
extern void NativeProc_Next(unsigned overlay, const void *application, void *args);
extern const u8 LinkApplication[];

enum { INIT_WAIT = 4, MAIN, SCROLL, END_SET = 11 };
enum { LINK = 8, LINK_RESULT = 9 };
static void *label;
static unsigned count, selected;

int LinkMenu_InitWait(Menu *menu)
{
    if (!label && menu->list[0] == 0) {
        count = 1;
        while (count < 8 && menu->list[count] != 8) count++;
        unsigned y = 16 + (count - 1) * 3;
        label = Native_CreateWindow(1, 2, 0, 19, 3, 5, 1);
        Native_AddFrame(menu->frameManager, LINK, 1, 26, 3);
        Native_BindWindow(menu->frameManager, LINK, label);
        static const u16 title[] = u"记忆连接";
        for (unsigned i = 0; i < 4; i++) menu->string->text[i] = title[i];
        menu->string->text[4] = 0xFFFF;
        menu->string->length = 4;
        Native_Print(menu->queue, Native_Bitmap(label), 0, 4, menu->string, menu->font, 0x440);
        Native_WriteScreen(2, 3, y, 26, 3, menu->frames[7], 0, 0, 26, 3);
        Native_WriteScreen(1, 3, y, 26, 3, Native_FrameBuffer(menu->frameManager, LINK), 0, 0, 26, 3);
        Native_LoadScreen(1);
        Native_LoadScreen(2);
    }
    int state = Native_MenuInitWait(menu);
    if (state != INIT_WAIT && label) Native_UpdateWindow(label);
    return state;
}

int LinkMenu_Main(Menu *menu)
{
    unsigned keys = Native_Keys();
    if (selected && (keys & 1)) {
        Native_PlaySound(0x54C);
        menu->result = LINK_RESULT;
        return Native_Button(menu, END_SET);
    }
    unsigned repeat = Native_Repeat();
    if (label && menu->position + 1 == count && !(keys & 3) && (repeat & (selected ? 64 : 128))) {
        Native_ListPalette(menu, 7, menu->cursor + menu->scroll / 8, 1);
        int step = selected ? -3 : 3;
        int y = menu->cursor + step;
        menu->scrollCount = 0;
        if (y < 2 || y + 3 > 24) menu->scrollSpeed = step * 8 / 3;
        else menu->cursor = y;
        selected = !selected;
        Native_PlaySound(0x548);
        return SCROLL;
    }
    if (selected && !(keys & 2)) {
        Native_Blink(menu->blink);
        return MAIN;
    }
    return Native_MenuMain(menu);
}

int LinkMenu_Release(Menu *menu)
{
    if (label) {
        Native_DeleteWindow(label);
        label = NULL;
    }
    return Native_MenuRelease(menu);
}

int LinkMenu_End(void *proc, int *state, void *args, Menu *menu)
{
    if (menu->result != LINK_RESULT) return Native_MenuEnd(proc, state, args, menu);
    NativeProc_Free(proc);
    NativeHeap_Delete(11);
    NativeProc_Next(237, LinkApplication, NULL);
    return 1;
}
