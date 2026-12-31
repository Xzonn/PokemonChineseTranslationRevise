#include <nds/ndstypes.h>

extern void *FontAllocate(u32 heap, u32 size, int clear, const char *source, int line);
extern void FontFree(void *data);
extern u32 FontArchiveSize(void *archive, u32 member);
extern void FontReadArchive(void *archive, u32 member, u32 offset, u32 size, void *data);
extern void *FontCreate(int archive, int member, int mode, int widthMode, u32 heap);
extern void FontSetupData(void *font, u32 mode, u32 heap);
extern int NativeOS_IsRunOnTwl(void);
extern void WirelessSetup(void *scene);
extern void GsyncSetup(void *scene);

enum
{
    FONT_INDEX_MEMBER = 8,
    FONT_LOAD_FILE = 0,
    FONT_LOAD_MEMORY = 1,
    APP_HEAP_END = 0x8001
};

typedef struct
{
    u32 loadType;
    void *getBitmap;
    void *expand;
    void *glyphs;
} FontBitmap;

static u16 *sMapping;
static u32 sMappingReferences;
static FontBitmap sCachedBitmaps[3];

static u32 *Word(void *object, int offset)
{
    return (u32 *)((u8 *)object + offset);
}

static void **Pointer(void *object, int offset)
{
    return (void **)((u8 *)object + offset);
}

void Font_Setup(void *font, u32 mode, u32 heap)
{
    u32 member = *Word(font, 0x54);
    if (member >= 3 || !NativeOS_IsRunOnTwl()) {
        FontSetupData(font, mode, heap);
        return;
    }

    FontBitmap *bitmap = font;
    if (!sCachedBitmaps[member].glyphs) {
        FontSetupData(font, FONT_LOAD_MEMORY, APP_HEAP_END);
        // File-mode cleanup leaves the shared glyphs in the application heap.
        bitmap->loadType = FONT_LOAD_FILE;
        sCachedBitmaps[member] = *bitmap;
    } else {
        *bitmap = sCachedBitmaps[member];
    }
}

void Font_LoadMapping(void *font, u32 heap)
{
    void *archive = *Pointer(font, 0x50);
    u32 member = *Word(font, 0x54);
    void *mapping;

    if (member < 3) {
        if (!sMapping) {
            u32 size = FontArchiveSize(archive, FONT_INDEX_MEMBER);
            sMapping = FontAllocate(1, size, 0, "font.c", __LINE__);
            FontReadArchive(archive, FONT_INDEX_MEMBER, 0, size, sMapping);
        }
        sMappingReferences++;
        mapping = sMapping;
    } else {
        u32 offset = *Word(font, 0x68);
        u32 size = FontArchiveSize(archive, member) - offset;
        mapping = FontAllocate(heap, size, 0, "font.c", __LINE__);
        FontReadArchive(archive, member, offset, size, mapping);
    }
    *Pointer(font, 0x88) = mapping;
}

u32 Font_GetGlyphIndex(void *font, u32 code)
{
    if (code > 0xFFFF) {
        return 0;
    }
    u32 page = sMapping[code >> 8];
    if (page) {
        const u16 *group = sMapping + page + ((code >> 4) & 15) * 2;
        u32 mask = group[0];
        u32 bit = 1u << (code & 15);
        if (mask & bit) {
            u32 rank = __builtin_popcount(mask & (bit - 1));
            u32 base = group[1];
            return base & 0x8000 ? sMapping[(base & 0x7FFF) + rank] : base + rank;
        }
    }
    return *(u16 *)((u8 *)font + 0x70);
}

void Font_FreeMapping(void *mapping)
{
    if (mapping == sMapping) {
        if (--sMappingReferences) {
            return;
        }
        sMapping = 0;
    }
    FontFree(mapping);
}

void Font_SetupWireless(void *scene)
{
    *Pointer(scene, 0x4C) = FontCreate(23, 0, 0, 0, *(u16 *)((u8 *)scene + 0x0C));
    WirelessSetup(scene);
}

void Font_SetupGsync(void *scene)
{
    *Pointer(scene, 0x30) = FontCreate(23, 0, 0, 0, *(u16 *)((u8 *)scene + 0x0C));
    GsyncSetup(scene);
}
