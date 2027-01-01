#include "pokemon_name.h"

enum
{
    BAD_EGG = 3,
    SPECIES = 5,
    LANGUAGE = 12,
    EGG = 76,
    HAS_NICKNAME = 77,
    EGG_NAME = 494,
    BAD_EGG_NAME = 495,
#if defined(D) || defined(P)
    MESSAGE_ARCHIVE = 26,
    JAPANESE_NAMES = 610,
#elif defined(Pt)
    MESSAGE_ARCHIVE = 26,
    JAPANESE_NAMES = 709,
#else
    MESSAGE_ARCHIVE = 27,
    JAPANESE_NAMES = 814,
#endif
    JAPANESE_TRADES = JAPANESE_NAMES + 1
};

typedef struct
{
    u32 mode;
    u32 species;
    u32 form;
    u32 maxLength;
    u32 sex;
    u32 cancel;
    StringBuffer *buffer;
    u16 text[20];
} NameInput;

extern u32 BoxPokemon_Get(const void *pokemon, u32 field, void *out);
extern void SpeciesName_Raw(u32 species, u32 heap, u16 *out);
extern StringBuffer *SpeciesName_String(u32 species, u32 heap);

static int NameMode(void)
{
    return *SaveData_GetConfig(SaveData_GetPointer()) & NAME_JAPANESE;
}

static void JapaneseName(u32 species, u32 heap, u16 *out)
{
    void *message = Message_Open(1, MESSAGE_ARCHIVE, JAPANESE_NAMES, heap);
    Message_Raw(message, species, out);
    Message_Close(message);
}

void Name_DefaultRaw(u32 species, u32 heap, u16 *out)
{
    if (NameMode())
        JapaneseName(species, heap, out);
    else
        SpeciesName_Raw(species, heap, out);
}

StringBuffer *Name_CreateDefault(u32 species, u32 heap)
{
    if (!NameMode())
        return SpeciesName_String(species, heap);
    void *message = Message_Open(1, MESSAGE_ARCHIVE, JAPANESE_NAMES, heap);
    StringBuffer *name = Message_String(message, species);
    Message_Close(message);
    return name;
}

static int Matches(const u16 *text, const u16 *name)
{
    for (int i = 0; i < 11; i++)
    {
        if (text[i] != name[i])
            return 0;
        if (text[i] == 0xFFFF)
            return 1;
    }
    return 0;
}

void Name_Finish(StringBuffer *out, const u16 *text, NameInput *input)
{
    if (input->mode == 1 && NameMode())
    {
        u16 name[11];
        SpeciesName_Raw(input->species, 0, name);
        if (Matches(text, name))
        {
            JapaneseName(input->species, 0, input->text);
            text = input->text;
        }
    }
    String_Set(out, text);
}

static int IsJapaneseName(u32 species, const u16 *text)
{
    u16 name[11];
    JapaneseName(species, 0, name);
    return Matches(text, name);
}

static u32 DisplaySpecies(const void *pokemon, const u16 *name)
{
    if (BoxPokemon_Get(pokemon, BAD_EGG, NULL))
        return BAD_EGG_NAME;
    if (BoxPokemon_Get(pokemon, LANGUAGE, NULL) != 1)
        return 0;
    u32 species = EGG_NAME;
    if (!BoxPokemon_Get(pokemon, EGG, NULL))
    {
        if (BoxPokemon_Get(pokemon, HAS_NICKNAME, NULL))
            return 0;
        species = BoxPokemon_Get(pokemon, SPECIES, NULL);
        if (species == 0 || species >= EGG_NAME)
            return 0;
    }
    return IsJapaneseName(species, name) ? species : 0;
}

static void DisplayName(StringBuffer *out, u32 species)
{
    u16 name[11];
    SpeciesName_Raw(species, 0, name);
    String_Set(out, name);
}

u32 Name_Display(const void *pokemon, u32 field, StringBuffer *out)
{
    u32 result = BoxPokemon_Get(pokemon, field, out);
    u32 species = DisplaySpecies(pokemon, out->text);
    if (species)
        DisplayName(out, species);
    return result;
}

void Name_DisplayText(StringBuffer *out, const u16 *text, u32 species)
{
    if (species > 0 && species < EGG_NAME && IsJapaneseName(species, text))
        DisplayName(out, species);
    else
        String_Set(out, text);
}

void *Name_Trade(u32 mode, u32 archive, u32 bank, u32 heap)
{
    return Message_Open(mode, archive, NameMode() ? JAPANESE_TRADES : bank, heap);
}

#if defined(HG) || defined(SS)
static int TradeNamesMatch(const void *pokemon, u32 trade, u32 bank)
{
    u16 text[11], expected[11];
    void *message = Message_Open(1, MESSAGE_ARCHIVE, bank, 11);
    BoxPokemon_Get(pokemon, 117, text);
    Message_Raw(message, trade, expected);
    int match = Matches(text, expected);
    if (match)
    {
        BoxPokemon_Get(pokemon, 144, text);
        Message_Raw(message, trade + 13, expected);
        match = Matches(text, expected);
    }
    Message_Close(message);
    return match;
}

int Name_CheckTrade(const void *pokemon, u32 trade)
{
    return TradeNamesMatch(pokemon, trade, 198) || TradeNamesMatch(pokemon, trade, JAPANESE_TRADES);
}
#endif
