#include <nds/ndstypes.h>
#include "native_pinyin.h"

typedef struct
{
    u16 capacity;
    u16 length;
    u32 magic;
    u16 text[7];
} PinyinString;

extern void FillWindow(void *pixels, int value);
extern void DrawText(void *font, void *pixels, int x, int y, const void *string, u32 color);
extern void UpdateWindow(void *window);
extern void *CreateWindow(int layer, int x, int y, int width, int height, int palette, int visible);
extern void InitializeWindow(void *window);
extern void ShowWindowLayer(int layer);
extern void DrawKeyboard(void *work, void *layout, int x, int y, int heap);
extern int DeleteName(void *work);
extern void PlaySound(int sound);
extern const u16 gKanaTables[2][67];

static PinyinString sInput;
static int sPage;
static void *sWindow;
static int sKanaIsKatakana = 1;

static u32 *Word(void *work, int offset)
{
    return (u32 *)((u8 *)work + offset);
}

static void *Pointer(void *work, int offset)
{
    return *(void **)((u8 *)work + offset);
}

static int IsPinyin(void *work)
{
    return *Word(work, 0x190) == 0;
}

static void RedrawKeyboard(void *work)
{
    void *window = Pointer(work, 0xDC);
    FillWindow(Pointer(window, 12), 0);
    DrawKeyboard(work, (u8 *)work + 0xE8,
        *Word(work, 0xF4), *Word(work, 0xF0), 30);
}

static void Refresh(void *work)
{
    void *candidates = (u8 *)work + 0x94;
    u16 *text = (u16 *)Pointer(candidates, 0) + 2;
    const u8 *letters = NativePinyin_GetLetters();
    int length = NativePinyin_GetLetterCount();
    int count = NativePinyin_GetCandidateCount();
    int i;

    sInput.length = length;
    for (i = 0; i < length; i++)
        sInput.text[i] = letters[i];
    sInput.text[length] = 0xFFFF;
    FillWindow(Pointer(sWindow, 12), 0);
    DrawText(Pointer(work, 0x38), Pointer(sWindow, 12), 0, 0, &sInput, *Word(work, 0x34));
    UpdateWindow(sWindow);

    for (i = 0; i < 26; i++)
    {
        int index = sPage * 26 + i;
        text[i] = index < count ? NativePinyin_GetCandidate(index) : 0x3000;
    }
    RedrawKeyboard(candidates);
}

const void *Pinyin_WordMap(const void *const *maps, int mode)
{
    return mode == 1 ? gKanaTables[sKanaIsKatakana] : maps[mode];
}

int Pinyin_Init(void)
{
    NativePinyin_Init();
    sInput.capacity = 7;
    sInput.length = 0;
    sInput.magic = 0xB6F8D2EC;
    sInput.text[0] = 0xFFFF;
    sPage = 0;
    sWindow = CreateWindow(3, 12, 0, 8, 2, 15, 1);
    UpdateWindow(sWindow);
    InitializeWindow(sWindow);
    ShowWindowLayer(*((u8 *)sWindow + 2));
    return 1;
}

int Pinyin_KeyAction(const int *cursor, int *position)
{
    static const u8 actions[6][13] = {
        {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
        {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
        {13, 13, 13, 13, 13, 13, 13, 13, 13, 13, 1, 1, 15},
        {1, 13, 13, 13, 13, 13, 13, 13, 13, 13, 1, 1, 14},
        {1, 1, 13, 13, 13, 13, 13, 13, 13, 1, 1, 17, 16},
        {2, 3, 4, 5, 6, 7, 8, 0, 0, 0, 0, 0, 0},
    };
    if (cursor[1] < 5 && position)
    {
        position[0] = cursor[0];
        position[1] = cursor[1];
    }
    return actions[cursor[1]][cursor[0]];
}

int Pinyin_GetAction(void *work, u16 *character)
{
    int action = *Word(work, 0xE4);
    // Route B to the pinyin backspace key while composing.
    if (action == 5 && *Word(work, 0xFC) == 0 && NativePinyin_GetLetterCount() > 0)
        return 13;
    if (character && (action == 1 || action == 2 || action == 9 || action == 12))
        *character = *(u16 *)((u8 *)work + 0xF8);
    return action;
}

int Pinyin_Action(void *work, const u16 *character, int action)
{
    int changed = 0;
    int sound = 0x557;
    if (!IsPinyin(work))
        return sound;
    switch (action)
    {
    case 12:
    {
        u16 letter = *character;
        if (letter >= 0xFF01 && letter <= 0xFF5E)
            letter -= 0xFEE0;
        if (letter >= 'A' && letter <= 'Z')
            letter += 'a' - 'A';
        changed = NativePinyin_Append(letter);
        sPage = 0;
        sound = changed ? 0x54C : 0x557;
        break;
    }
    case 13:
        if (NativePinyin_GetLetterCount() == 0)
            return DeleteName(work) ? 0x553 : 0x557;
        changed = NativePinyin_Delete();
        sPage = 0;
        sound = changed ? 0x553 : 0x557;
        break;
    case 14:
        changed = NativePinyin_GetLetterCount() != 0;
        NativePinyin_Reset();
        sPage = 0;
        sound = changed ? 0x553 : 0x557;
        break;
    case 15:
        if ((sPage + 1) * 26 < NativePinyin_GetCandidateCount())
        {
            sPage++;
            changed = 1;
        }
        sound = changed ? 0x64B : 0x557;
        break;
    case 16:
        if (sPage > 0)
        {
            sPage--;
            changed = 1;
        }
        sound = changed ? 0x64B : 0x557;
        break;
    }
    if (changed)
        Refresh(work);
    return sound;
}

int Pinyin_ChangeMode(void *work, int mode)
{
    int previous = *Word(work, 0x10C);
    if (previous == 1 && mode == 1)
    {
        sKanaIsKatakana ^= 1;
        *(const void **)work = gKanaTables[sKanaIsKatakana];
        RedrawKeyboard(work);
        PlaySound(0x64B);
    }
    if (previous == 0 && mode != 0)
    {
        NativePinyin_Reset();
        sInput.length = 0;
        sInput.text[0] = 0xFFFF;
        sPage = 0;
        FillWindow(Pointer(sWindow, 12), 0);
        UpdateWindow(sWindow);
    }
    return mode;
}

void Pinyin_BeforeAction(void *work, const u16 *character, int action)
{
    if (IsPinyin(work) && ((action == 1 && *character != 0x3000) || action == 6))
    {
        NativePinyin_Reset();
        sPage = 0;
        Refresh(work);
    }
}
