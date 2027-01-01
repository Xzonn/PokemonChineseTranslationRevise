#include "pokemon_name.h"

enum
{
    ASK,
    CHOOSE,
    CLOSE,
    CONTINUE
};

static u8 sStep;

typedef struct
{
    u32 heap;
    void *save;
    u16 *config;
    u32 sequence;
    u32 state[2];
    void *background;
#if defined(HG) || defined(SS)
    u8 windows[0x160 - 0x1C];
    u8 buttons[8];
#else
    u8 windows[0x48 - 0x1C];
    u32 selection;
#endif
} Intro;

extern int Intro_Message(Intro *work, u32 message, u32 mode);

#if defined(HG) || defined(SS)
extern void Intro_Layout(Intro *work, u32 layout);
extern void Intro_InitButtons(u8 *buttons, u32 layout);
extern void Intro_Buttons(Intro *work, u32 first, u32 second, u32 third, u32 count);
extern void Intro_Cursor(Intro *work, u32 layout);
extern int Intro_Select(Intro *work, u32 layout);
extern void Intro_DeleteButtons(Intro *work);
extern void Intro_ClearLayer(void *background, u32 layer);
extern void SetLayer(u32 layer, int visible);
extern void SetScroll(void *background, u32 layer, u32 axis, int offset);
extern int Intro_Touch(const void *boxes);

int Name_IntroTouch(const u8 *boxes)
{
    static const u8 centered[][4] = {{32, 88, 68, 188}, {112, 168, 68, 188}, {0xFF}};
    return Intro_Touch(sStep == CHOOSE ? &centered[0][0] : boxes);
}

int Name_Intro(Intro *work, u32 message, u32 mode)
{
    switch (sStep)
    {
    case ASK:
        if (Intro_Message(work, 63, 2))
        {
            Intro_InitButtons(work->buttons, 1);
            Intro_Layout(work, 1);
            Intro_Buttons(work, 64, 65, 0, 2);
            Intro_Cursor(work, 1);
            work->buttons[2] = 1;
            for (int layer = 4; layer <= 6; layer++)
                SetScroll(work->background, layer, 0, 196);
            SetLayer(5, 1);
            SetLayer(6, 1);
            sStep = CHOOSE;
        }
        break;
    case CHOOSE:
    {
        int choice = Intro_Select(work, 1);
        if (choice >= 0)
        {
            Name_SetMode(work->config, choice);
            sStep = CLOSE;
        }
        break;
    }
    case CLOSE:
        if (Intro_Message(work, 63, 2))
        {
            Intro_DeleteButtons(work);
            Intro_ClearLayer(work->background, 4);
            SetLayer(5, 0);
            SetLayer(6, 0);
            for (int layer = 4; layer <= 6; layer++)
                SetScroll(work->background, layer, 0, 0);
            Intro_InitButtons(work->buttons, 0);
            Intro_Layout(work, 0);
            sStep = CONTINUE;
        }
        break;
    case CONTINUE:
        return Intro_Message(work, message, mode);
    }
    return 0;
}
#else
extern int Intro_List(Intro *work, u32 type, u32 disableCancel);
extern void Intro_AddItem(void *list, void *messages, u32 message, u32 value);

void Name_IntroItem(void *list, void *messages, u32 message, u32 value)
{
    Intro_AddItem(list, messages, sStep == CHOOSE ? 45 + value : message, value);
}

int Name_Intro(Intro *work, u32 message, u32 mode)
{
    switch (sStep)
    {
    case ASK:
        if (Intro_Message(work, 45, 1))
            sStep = CHOOSE;
        break;
    case CHOOSE:
        if (Intro_List(work, 0, 1))
        {
            Name_SetMode(work->config, work->selection - 1);
            sStep = CONTINUE;
        }
        break;
    case CONTINUE:
        return Intro_Message(work, message, mode);
    }
    return 0;
}
#endif
