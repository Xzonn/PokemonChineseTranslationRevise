#pragma once

#include <nds/ndstypes.h>

typedef struct
{
    u16 capacity;
    u16 length;
    u32 magic;
    u16 text[];
} StringBuffer;

enum { NAME_JAPANESE = 0x8000 };

extern void *SaveData_GetPointer(void);
extern u16 *SaveData_GetConfig(void *save);
extern void *Message_Open(u32 mode, u32 archive, u32 bank, u32 heap);
extern void Message_Close(void *message);
extern StringBuffer *Message_String(void *message, u32 index);
extern void Message_Raw(void *message, u32 index, u16 *out);
extern void String_Set(StringBuffer *out, const u16 *text);
extern void String_Free(StringBuffer *text);

static inline void Name_SetMode(u16 *config, u32 mode)
{
    *config = (*config & ~NAME_JAPANESE) | (mode << 15);
}
