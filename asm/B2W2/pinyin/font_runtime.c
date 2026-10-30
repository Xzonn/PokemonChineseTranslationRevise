#include <nds/ndstypes.h>

extern void *FontAllocate(u32 heap, u32 size, int clear, const char *source, int line);
extern void FontFree(void *data);
extern void FontReadArchive(void *archive, u32 member, u32 offset, u32 size, void *data);
extern void *FontCreate(int archive, int member, int mode, int widthMode, u32 heap);
extern void WirelessSetup(void *scene);
extern void GsyncSetup(void *scene);

static void *sMapping;
static u32 sMappingOffset;
static u32 sMappingReferences;

static u32 *Word(void *object, int offset)
{
    return (u32 *)((u8 *)object + offset);
}

static void **Pointer(void *object, int offset)
{
    return (void **)((u8 *)object + offset);
}

void Font_LoadMapping(void *font, u32 fileSize, u32 heap)
{
    u32 offset = *Word(font, 0x68);
    u32 size = fileSize - offset;
    u32 member = *Word(font, 0x54);
    void *mapping;

    if (member < 3) {
        if (!sMapping) {
            sMapping = FontAllocate(1, size, 0, "font.c", __LINE__);
            sMappingOffset = offset;
            FontReadArchive(*Pointer(font, 0x50), member, offset, size, sMapping);
        }
        sMappingReferences++;
        mapping = sMapping;
        *Word(font, 0x68) = sMappingOffset;
    } else {
        mapping = FontAllocate(heap, size, 0, "font.c", __LINE__);
        FontReadArchive(*Pointer(font, 0x50), member, offset, size, mapping);
    }
    *Pointer(font, 0x88) = mapping;
}

void Font_FreeMapping(void *mapping)
{
    if (mapping == sMapping) {
        if (--sMappingReferences) {
            return;
        }
        sMapping = 0;
        sMappingOffset = 0;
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
