#include <string.h>

#include "transfer_client.h"

typedef struct TransferGlyph {
    u8 pixels[128];
    u8 width;
    u8 height;
} TransferGlyph;

typedef struct TransferCharacter {
    u16 unicode;
    u16 code;
} TransferCharacter;

extern const TransferCharacter TransferClient_Characters[];
extern const TransferCharacter TransferClient_CharactersEnd[];
extern void *NativeFont_New(unsigned archive, unsigned member, unsigned access, int fixed, unsigned heap);
extern void NativeFont_Delete(void *font);
extern void NativeFont_LoadGlyph(const void *font, unsigned code, TransferGlyph *glyph);
extern unsigned NativeFont_GetWidth(const void *font, unsigned index);
extern void NativeText_SetColors(unsigned foreground, unsigned background, unsigned shadow);
extern void OfficialText_GetColors(u8 *foreground, u8 *shadow, u8 *background);
extern void NativeOS_Terminate(void) __attribute__((noreturn));

static void *font;

unsigned TransferClient_CharacterCode(unsigned unicode)
{
    if (unicode == 0xFF0D) unicode = '-';
    const TransferCharacter *begin = TransferClient_Characters;
    const TransferCharacter *end = TransferClient_CharactersEnd;
    while (begin < end) {
        const TransferCharacter *middle = begin + (end - begin) / 2;
        if (middle->unicode < unicode) begin = middle + 1;
        else end = middle;
    }
    if (begin == TransferClient_CharactersEnd || begin->unicode != unicode) NativeOS_Terminate();
    return begin->code;
}

void TransferClient_OpenFont(void)
{
#if defined(GAME_HG) || defined(GAME_SS)
    font = NativeFont_New(16, 0, 1, 0, 91);
#else
    font = NativeFont_New(14, 0, 1, 0, 91);
#endif
}

void TransferClient_CloseFont(void)
{
    NativeFont_Delete(font);
    font = NULL;
}

void TransferClient_LoadGlyph(void *context, unsigned unicode, void *pixels, u8 *metrics)
{
    (void)context;
    u8 foreground, shadow, background;
    OfficialText_GetColors(&foreground, &shadow, &background);
    NativeText_SetColors(foreground, 0, shadow);
    TransferGlyph glyph = {{0}, 0, 0};
    NativeFont_LoadGlyph(font, TransferClient_CharacterCode(unicode), &glyph);
    memcpy(pixels, glyph.pixels, sizeof(glyph.pixels));
    metrics[0] = 0;
    metrics[1] = glyph.width;
    metrics[2] = glyph.width;
    metrics[3] = glyph.height;
}

unsigned TransferClient_GetGlyphWidth(void *context, unsigned unicode)
{
    (void)context;
    return NativeFont_GetWidth(font, TransferClient_CharacterCode(unicode) - 1);
}
