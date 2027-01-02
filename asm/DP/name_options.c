#include "pokemon_name.h"

#include <nds/arm9/background.h>
#include <nds/arm9/sprite.h>

enum
{
    NAME_ROW = 6,
    BUTTONS = 7,
    RIGHT = 16,
    LEFT = 32,
    UP = 64,
    DOWN = 128,
    VISIBLE_ROWS = 7,
    MENU_Y = 24,
    SPACING = 48,
#if defined(HG) || defined(SS)
    NAME_LABEL = 60,
    PAIR_ROW = 1,
    TITLE_MAP = 28,
    CURSOR_MAP = 31,
    ROW_HEIGHT = 24,
    TEXT_Y = 5,
    OPTION_X = 108,
    NORMAL = 0x0F0200,
    SELECTED = 0x010200,
    MYSTERY_GRA = 113,
    ARROW_PALETTE = 44,
    ARROW_SLOT = 13,
    ARROW_OFFSET = 0x2000,
    ARROW_X = 236,
    ARROW_UP_Y = ROW_HEIGHT / 2,
    ARROW_DOWN_Y = 192 - ROW_HEIGHT / 2,
#else
#if defined(Pt)
    NAME_LABEL = 53,
    ARROW_PALETTE = 40,
#else
    NAME_LABEL = 42,
    ARROW_PALETTE = 36,
#endif
    MYSTERY_GRA = 116,
    ROW_HEIGHT = 16,
    TEXT_Y = 0,
    OPTION_X = 100,
    MENU_BACKGROUND = 15,
    NORMAL = 0x01020F,
    SELECTED = 0x03040F,
#endif
};

typedef struct
{
    void *background;
    u8 layer, x, y, width, height, palette;
    u16 base;
    u32 *pixels;
} Window;

typedef struct
{
    u16 count, selected;
    StringBuffer *choices[20];
} Row;

typedef struct
{
    u32 heap, sequence, state, fade;
    u32 result : 2;
    u32 line : 3;
    u32 flags : 27;
    void *background;
    u16 settings;
    u16 padding;
#if defined(HG) || defined(SS)
    void *input[2];
#endif
    u16 *save;
    void *messages;
    void *buffers[2];
    Window title, menu, summary;
#if defined(HG) || defined(SS)
    Window buttons[2];
#endif
    Row rows[7];
#if defined(HG) || defined(SS)
    void *graphics[2];
    void *sprites[9];
    u8 spriteData[0x24];
    u32 touched;
#endif
} Options;

extern const volatile u32 Config_Keys;
extern void Config_DrawFirst(Options *work);
extern void Config_DrawRow(Options *work, u32 row);
#if defined(Pt)
extern int Config_Confirm(Options *work);
extern int Config_DiffParam(Options *work);
extern void Config_Description(Options *work, u32 row, int instant);
extern void Config_PrintSummary(Options *work, u32 message, int instant);
#else
extern void Config_SetWindow(u16 *config, u32 style);
#endif
extern void Config_Print(Window *window, u32 font, StringBuffer *text, u32 x, u32 y, u32 speed, u32 color, void *callback);
extern void Config_ClearRect(Window *window, u32 color, u32 x, u32 y, u32 width, u32 height);
extern void Config_Sound(u32 sound);
extern void Config_Transfer(void *background);
extern void Config_LoadPalette(u32 archive, u32 index, u32 type, u32 offset, u32 size, u32 heap);
#if defined(HG) || defined(SS)
typedef struct
{
    u16 height, width;
    u32 format, mapping, type, size;
    const u32 *pixels;
} CharacterData;

extern void BmpWinOn(Window *window);
extern void FillTextWindow(Window *window, u32 color);
extern void SetLayer(u32 layer, int visible);
extern void SetScroll(void *background, u32 layer, u32 axis, int offset);
extern void Config_MoveCursor(Options *work, u32 line);
extern void Config_InitSprites(Options *work);
extern void *Config_CreateSprite(void *renderer, void *manager, const void *template);
extern void Config_SpritePriority(void *sprite, u32 priority);
extern void Config_MoveSprite(void *sprite, int x, int y);
extern const u8 Config_PairButton[];
extern u16 *Config_Tilemap(void *background, u32 layer);
extern void Config_ShowTilemap(void *background, u32 layer);
extern void *Config_LoadCharacter(u32 archive, u32 index, u32 compressed, CharacterData **data, u32 heap);
extern void Config_Free(void *data);
extern void Config_Input(Options *work);
extern void Config_Adjust(Options *work, u32 index, Row *row, int step);
extern int Config_HitTest(const void *boxes, u32 x, u32 y);
extern const u8 Config_HitBoxes[];
extern const u32 Config_TouchItems[][2];
extern const u32 Config_MarkerX[][3];
extern const volatile u16 Config_Touch[];

static void *sNameButton;
static volatile int sOffset;
static volatile u8 sCursorVisible;
#else
extern void Config_MoveCursor(void *background, u32 layer, u32 axis, int offset);
extern void Config_AddWindow(void *background, Window *window, u32 layer, u32 x, u32 y, u32 width, u32 height, u32 palette, u32 base);
extern u32 Config_LoadObject(u32 archive, u32 index, u32 screen, u32 offset, u32 size, u32 compressed, u32 heap);

static volatile u8 sRefresh;
static u8 sArrowFrame;
#endif

static int sScroll;
static volatile u8 sTop;
static u8 sMode;

static void Print(Options *work, Window *window, u32 message, u32 x, u32 y, u32 color)
{
    StringBuffer *text = Message_String(work->messages, message);
    Config_Print(window, window == &work->summary, text, x, y, 0xFF, color, NULL);
    String_Free(text);
}

static int ScrollPosition(int top)
{
    int target = top * ROW_HEIGHT * 4096;
    sScroll += (target - sScroll) / 4;
    if (sScroll - target < 512 && target - sScroll < 512)
        sScroll = target;
    return sScroll >> 12;
}

#if defined(HG) || defined(SS)
void Name_OptionsCursor(u32 layer, int visible)
{
    sCursorVisible = visible;
}

// Keep the original title tiles on BG3 while BG1 and BG2 scroll together.
static void DrawTitle(Options *work)
{
    enum { TILE_BASE = 0x4000 / 32 };
    u16 *cursor = Config_Tilemap(work->background, 0);
    u16 *text = Config_Tilemap(work->background, 1);
    u16 *panel = Config_Tilemap(work->background, 2);
    volatile u16 *title = BG_MAP_RAM(TITLE_MAP);
    for (int i = 0; i < 32 * MENU_Y / 8; i++)
    {
        title[i] = text[i] ? text[i] + TILE_BASE : panel[i];
        // The last row needs a shorter cursor. Keep its two halves below the title screen.
        title[24 * 32 + i] = cursor[i];
        title[27 * 32 + i] = cursor[4 * 32 + i];
    }
    for (int i = 32 * MENU_Y / 8; i < 32 * 24; i++)
        title[i] = 0;
    int palette = work->title.palette * 16;
    BG_PALETTE[palette + 13] = BG_PALETTE[13];
    BG_PALETTE[palette + 14] = BG_PALETTE[15];
    REG_BG3CNT = BG_MAP_BASE(TITLE_MAP) | BG_PRIORITY(0);
    REG_BG3HOFS = REG_BG3VOFS = 0;
    SetLayer(3, 1);
}
#else
// Keep all eight rows in the window buffer, with seven rows of screen tiles.
void Name_OptionsMenu(void *background, Window *window, u32 layer, u32 x, u32 y, u32 width, u32 height, u32 palette, u32 base)
{
    Config_AddWindow(background, window, layer, x, y, width, height + ROW_HEIGHT / 8, palette, base);
    window->height = height;
}

void Name_OptionsRefresh(void)
{
    sRefresh = 1;
}

// Each word is one scanline of an 8x8, 4 bpp tile.
static void DrawList(Window *menu, int offset)
{
    int width = menu->width;
    volatile u32 *dest = (volatile u32 *)BG_GFX + menu->base * 8;
    for (int y = 0; y < VISIBLE_ROWS * ROW_HEIGHT; y++)
    {
        int src = ((y + offset) / 8) * width * 8 + ((y + offset) & 7);
        int dst = (y / 8) * width * 8 + (y & 7);
        for (int x = 0; x < width * 8; x += 8)
            dest[dst + x] = menu->pixels[src + x];
    }
}
#endif

void Name_OptionsVBlank(Options *work)
{
    int top = sTop;
#if defined(HG) || defined(SS)
    enum { MATRIX = 30 };
    volatile u16 *arrow = OAM + MATRIX * 16;
#else
    // The wireless icon uses OAM slot 0.
    volatile u16 *arrow = OAM + 4;
    int offset = sScroll >> 12;
    int y = ScrollPosition(top);
    if (work->menu.pixels && (sRefresh || offset != y))
    {
        DrawList(&work->menu, y);
        sRefresh = 0;
    }
#endif
    Config_Transfer(work->background);

    // The last VBlank runs after the settings window has been removed.
    if (!work->menu.pixels)
    {
        arrow[0] = ATTR0_DISABLED;
        return;
    }

#if defined(HG) || defined(SS)
    int cursorMap = !top && work->line == NAME_ROW ? TITLE_MAP : CURSOR_MAP;
    REG_BG0CNT = (REG_BG0CNT & ~BG_MAP_BASE(31)) | BG_MAP_BASE(cursorMap);
    SetLayer(0, sCursorVisible);

    // Sample all four edges of the 30 x 28 button inside the 16-pixel cursor opening.
    enum { SCALE = 28 * 256 / 15 };
    int edge = top ? ARROW_UP_Y : ARROW_DOWN_Y - sOffset;
    arrow[0] = ATTR0_ROTSCALE | ((edge - 16) & 255);
    arrow[1] = ATTR1_SIZE_32 | ATTR1_ROTDATA(MATRIX) | (ARROW_X - 16);
    arrow[2] = ATTR2_PALETTE(ARROW_SLOT) | ATTR2_PRIORITY(!top) | (ARROW_OFFSET >> (5 + ((REG_DISPCNT >> 20) & 3)));
    arrow[3] = SCALE;
    arrow[7] = arrow[11] = 0;
    arrow[15] = top ? SCALE : -SCALE;
#else
    // Main menu cursor animation, eight frames held for four ticks each.
    int step = (sArrowFrame++ >> 2) & 7;
    int bounce = step > 4 ? 8 - step : step;
    int edge = top ? MENU_Y - 4 - bounce : MENU_Y + VISIBLE_ROWS * ROW_HEIGHT + 4 + bounce;
    arrow[0] = ATTR0_WIDE | (edge - 8);
    arrow[1] = ATTR1_SIZE_32 | (128 - 16);
    arrow[2] = top ? 0 : 8 >> ((REG_DISPCNT >> 20) & 3);
#endif
}

static void DrawNames(Options *work)
{
    int y = NAME_ROW * ROW_HEIGHT + TEXT_Y;
    Print(work, &work->menu, NAME_LABEL, 4, y, NORMAL);
    for (int i = 0; i < 2; i++)
        Print(work, &work->menu, NAME_LABEL + 1 + i, OPTION_X + i * SPACING, y, sMode == i ? SELECTED : NORMAL);
#if defined(HG) || defined(SS)
    BmpWinOn(&work->menu);
#else
    Name_OptionsRefresh();
#endif
}

#if defined(HG) || defined(SS)
static void MoveMarkers(Options *work, int offset)
{
    for (int i = 0; i < 5; i++)
    {
        int x = Config_MarkerX[i][work->rows[i].selected];
        Config_MoveSprite(work->sprites[i], x, MENU_Y + i * ROW_HEIGHT - offset);
    }
    Config_MoveSprite(work->sprites[5], 115, MENU_Y + 5 * ROW_HEIGHT - offset);
    Config_MoveSprite(work->sprites[6], 213, MENU_Y + 5 * ROW_HEIGHT - offset);
    Config_MoveSprite(sNameButton, Config_MarkerX[PAIR_ROW][sMode], MENU_Y + NAME_ROW * ROW_HEIGHT - offset);
    Config_MoveSprite(work->sprites[7], 189, MENU_Y + BUTTONS * ROW_HEIGHT + 2 - offset);
    Config_MoveSprite(work->sprites[8], 116, MENU_Y + BUTTONS * ROW_HEIGHT + 2 - offset);
}

void Name_OptionsSprites(Options *work)
{
    Config_InitSprites(work);
    sNameButton = Config_CreateSprite(work->graphics[0], work->graphics[1], Config_PairButton);
    Config_SpritePriority(sNameButton, 2);
    MoveMarkers(work, 0);

    Config_LoadPalette(MYSTERY_GRA, ARROW_PALETTE, 1, ARROW_SLOT * 32, 32, work->heap);
    CharacterData *tiles;
    void *data = Config_LoadCharacter(MYSTERY_GRA, ARROW_PALETTE + 3, 1, &tiles, work->heap);
    volatile u32 *dest = (volatile u32 *)SPRITE_GFX + ARROW_OFFSET / 4;
    // The second cell is the enabled arrow. The down button uses its vertical flip.
    for (int i = 0; i < 32 * 32 / 8; i++)
        dest[i] = tiles->pixels[32 * 32 / 8 + i];
    Config_Free(data);
}
#endif

static void Focus(Options *work, u32 row)
{
    if (row < sTop)
        sTop = row;
    else if (row >= sTop + VISIBLE_ROWS)
        sTop = row + 1 - VISIBLE_ROWS;
#if defined(HG) || defined(SS)
    work->line = row - sTop;
    Config_MoveCursor(work, row == BUTTONS ? 6 : 0);
#else
    work->line = row;
    Config_MoveCursor(work->background, 0, 3, -((int)(row - sTop) * ROW_HEIGHT + MENU_Y));
#endif
#if defined(Pt)
    if (row == NAME_ROW)
        Config_PrintSummary(work, NAME_LABEL + 3, 1);
    else
        Config_Description(work, row == BUTTONS ? 6 : row, 1);
#endif
}

static void Change(Options *work, u32 row, int step)
{
    if (row == NAME_ROW)
    {
        sMode ^= 1;
        DrawNames(work);
        return;
    }
    Row *item = &work->rows[row];
#if defined(HG) || defined(SS)
    Config_Adjust(work, row, item, step);
#else
    int next = item->selected + step;
    item->selected = next < 0 ? item->count - 1 : next == item->count ? 0 : next;
#endif
    Config_DrawRow(work, row);
}

#if defined(HG) || defined(SS)
static void Touch(Options *work)
{
    int x = Config_Touch[0], y = Config_Touch[1];
    int offset = sOffset;
    int arrow = sTop ? ARROW_UP_Y : ARROW_DOWN_Y - offset;
    int row;
    if (x >= ARROW_X - 14 && x < ARROW_X + 14 && y >= arrow - ROW_HEIGHT / 2 && y < arrow + ROW_HEIGHT / 2)
        row = sTop ? 0 : BUTTONS;
    else if (y >= MENU_Y)
    {
        y += offset;
        if (y >= MENU_Y + BUTTONS * ROW_HEIGHT)
        {
            Config_Input(work);
            return;
        }
        // The name row uses the same two buttons as the battle animation row.
        int names = y >= MENU_Y + NAME_ROW * ROW_HEIGHT;
        int hit = Config_HitTest(Config_HitBoxes, x, names ? y - (NAME_ROW - PAIR_ROW) * ROW_HEIGHT : y);
        if (hit < 0 || hit >= 13)
            return;
        row = names ? NAME_ROW : Config_TouchItems[hit][0];
        int value = Config_TouchItems[hit][1];
        if (names)
        {
            sMode = value;
            DrawNames(work);
        }
        else if (row == 5)
            Change(work, row, value == 3 ? -1 : 1);
        else
        {
            work->rows[row].selected = value;
            Config_DrawRow(work, row);
        }
        MoveMarkers(work, offset);
    }
    else
        return;
    work->touched = 1;
    Focus(work, row);
    Config_Sound(1500);
}
#endif

void Name_OptionsInit(Options *work)
{
    sScroll = 0;
    sTop = 0;
    sMode = *work->save >> 15;
#if defined(HG) || defined(SS)
    sOffset = 0;
    sCursorVisible = 1;
    enum { TILES = ROW_HEIGHT / 8, STRIDE = TILES * 32 };
    for (int i = 0; i < 2; i++)
    {
        work->buttons[i].y += TILES;
        work->buttons[i].base += TILES * work->menu.width;
    }
    u16 *tiles = Config_Tilemap(work->background, 2) + STRIDE;
    // Reuse the first two speed buttons and continue the alternating row colours.
    u16 *names = tiles + NAME_ROW * STRIDE;
    for (int i = 0; i < STRIDE; i++)
    {
        tiles[BUTTONS * STRIDE + i] = names[i];
        names[i] = tiles[i];
    }
    for (int y = 0; y < TILES; y++)
        for (int x = 26; x < 31; x++)
            names[y * 32 + x] = names[y * 32 + 25];
    Config_ShowTilemap(work->background, 2);
    FillTextWindow(&work->title, 14);
    Config_ClearRect(&work->title, 13, 0, 0, work->title.width * 8, 2);
    Config_DrawFirst(work);
    DrawTitle(work);
    DrawNames(work);
#else
    sArrowFrame = 0;
    Config_DrawFirst(work);
    Window *menu = &work->menu;
    int stride = menu->width * ROW_HEIGHT;
    for (int i = 0; i < stride; i++)
        menu->pixels[BUTTONS * stride + i] = menu->pixels[NAME_ROW * stride + i];
    Config_ClearRect(menu, MENU_BACKGROUND, 0, NAME_ROW * ROW_HEIGHT, menu->width * 8, ROW_HEIGHT);
    DrawNames(work);
    Config_LoadPalette(MYSTERY_GRA, ARROW_PALETTE, 1, 0, 32, work->heap);
    Config_LoadObject(MYSTERY_GRA, ARROW_PALETTE + 3, 0, 0, 0, 1, work->heap);
    REG_DISPCNT |= DISPLAY_SPR_1D;
#endif
}

static void Input(Options *work)
{
    u32 keys = Config_Keys;
#if defined(HG) || defined(SS)
    int row = work->line + sTop;
    if (Config_Touch[2])
    {
        Touch(work);
        return;
    }
    if ((keys & 2) || (row == BUTTONS && !(keys & (UP | DOWN))))
    {
        Config_Input(work);
        return;
    }
#else
    int row = work->line;
#endif
    if (keys & (UP | DOWN))
    {
        int next = row + ((keys & UP) ? -1 : 1);
        if (next < 0 || next > BUTTONS)
            return;
        Focus(work, next);
    }
    else if (row != BUTTONS && (keys & (RIGHT | LEFT)))
    {
        Change(work, row, keys & RIGHT ? 1 : -1);
#if defined(HG) || defined(SS)
        MoveMarkers(work, sOffset);
#endif
    }
    else
        return;
    Config_Sound(1500);
}

void Name_OptionsInput(Options *work)
{
    Input(work);
#if defined(HG) || defined(SS)
    int offset = ScrollPosition(sTop);
    if (offset != sOffset)
    {
        sOffset = offset;
        SetScroll(work->background, 1, 3, offset);
        SetScroll(work->background, 2, 3, offset);
        MoveMarkers(work, offset);
    }
#endif
}

#if defined(Pt)
int Name_OptionsChanged(Options *work)
{
    return sMode != (*work->save >> 15) || Config_DiffParam(work);
}

int Name_OptionsSave(Options *work)
{
    int choice = Config_Confirm(work);
    if (choice == 0)
        Name_SetMode(work->save, sMode);
    return choice;
}
#else
void Name_OptionsSave(u16 *config, u32 style)
{
    Config_SetWindow(config, style);
    Name_SetMode(config, sMode);
}
#endif
