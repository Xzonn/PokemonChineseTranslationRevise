#include <nds/ndstypes.h>

typedef struct
{
    u16 capacity;
    u16 length;
    u32 magic;
    u16 text[];
} StringBuffer;

typedef struct
{
    u32 reserved[2];
    void *archive;
    u32 state[6];
    u32 start;
} MessageFile;

typedef struct
{
    u16 *header;
    void *data;
    u32 entry[2];
    u32 offset;
    MessageFile *file;
} Message;

typedef struct
{
    u32 mode;
    u16 species;
    u16 form;
    u32 fields[5];
    u32 cancel;
    StringBuffer *name;
} NameInput;

enum
{
    BAD_EGG = 3,
    SPECIES = 5,
    LANGUAGE = 12,
    EGG = 76,
    NICKNAME = 115,
    HAS_NICKNAME = 117,
    EGG_NAME = 650,
    BAD_EGG_NAME = 651
};

extern Message *GlobalMsg_PokeName;
extern u8 NameMode;
extern int MessageSection(u16 *header);
extern void GetStringRaw(Message *message, u32 index, u16 *out, u32 length);
extern void GetString(Message *message, u32 index, StringBuffer *out);
extern StringBuffer *CreateString(Message *message, u32 index);
extern void CopyString(StringBuffer *out, const StringBuffer *source);
extern void SetString(StringBuffer *out, const u16 *text);
extern u32 PP_Get(const void *pokemon, u32 field, StringBuffer *out);
extern u32 PPP_Get(const void *pokemon, u32 field, StringBuffer *out);
extern void RegisterWord(void *words, u32 index, StringBuffer *name, u32 sex, u32 singular, u32 language);
extern u32 TradeSpecies(const void *save, u32 type, u32 version);
extern const u16 *TradeNickname(const void *save, u32 type);

static u8 sNameSection;
static u16 sEvolutionSpecies;

#if defined(B) || defined(W)
__attribute__((target("arm")))
#endif
int Name_Section(Message *message)
{
    Message *names = GlobalMsg_PokeName;
    if (names && message->file && names->offset == message->offset &&
        names->file->archive == message->file->archive && names->file->start == message->file->start)
        return sNameSection;
    return MessageSection(message->header);
}

void Name_DefaultRaw(Message *message, u32 species, u16 *out, u32 length)
{
    sNameSection = NameMode;
    GetStringRaw(message, species, out, length);
    sNameSection = 0;
}

StringBuffer *Name_CreateDefault(Message *message, u32 species)
{
    sNameSection = NameMode;
    StringBuffer *name = CreateString(message, species);
    sNameSection = 0;
    return name;
}

static int Matches(u32 species, const u16 *text, u8 section)
{
    u16 name[32];
    if (species >= GlobalMsg_PokeName->header[1])
        return 0;
    sNameSection = section;
    GetStringRaw(GlobalMsg_PokeName, species, name, 32);
    sNameSection = 0;
    for (int i = 0; i < 32; i++)
    {
        if (text[i] != name[i])
            return 0;
        if (name[i] == 0xFFFF)
            return 1;
    }
    return 0;
}

static u32 DisplaySpecies(const void *pokemon, const StringBuffer *name)
{
    if (PPP_Get(pokemon, BAD_EGG, NULL))
        return BAD_EGG_NAME;
    if (PPP_Get(pokemon, LANGUAGE, NULL) != 1)
        return 0;
    u32 species = EGG_NAME;
    if (!PPP_Get(pokemon, EGG, NULL))
    {
        if (PPP_Get(pokemon, HAS_NICKNAME, NULL))
            return 0;
        species = PPP_Get(pokemon, SPECIES, NULL);
    }
    return Matches(species, name->text, 1) ? species : 0;
}

void Name_Display(const void *pokemon, u32 field, StringBuffer *out)
{
    PPP_Get(pokemon, field, out);
    u32 species = DisplaySpecies(pokemon, out);
    if (species)
        GetString(GlobalMsg_PokeName, species, out);
}

void Name_BeforeEvolution(const void *pokemon, u32 field, StringBuffer *out)
{
    PP_Get(pokemon, field, out);
    sEvolutionSpecies = DisplaySpecies(pokemon, out);
}

void Name_Evolution(void *words, u32 index, StringBuffer *name, u32 sex, u32 singular, u32 language)
{
    if (sEvolutionSpecies)
    {
        name = ((StringBuffer **)words)[3];
        GetString(GlobalMsg_PokeName, sEvolutionSpecies, name);
    }
    RegisterWord(words, index, name, sex, singular, language);
}

void Name_Hall(void *words, u32 index, StringBuffer *name, const u16 *record, u32 singular, u32 language)
{
    u32 species = record[8];
    if (Matches(species, name->text, 1))
    {
        name = ((StringBuffer **)words)[3];
        GetString(GlobalMsg_PokeName, species, name);
    }
    RegisterWord(words, index, name, 0, singular, language);
}

void Name_Trade(const void *save, u32 type, StringBuffer *out)
{
#if defined(B)
    const u32 version = 21;
#elif defined(W)
    const u32 version = 20;
#elif defined(B2)
    const u32 version = 23;
#else
    const u32 version = 22;
#endif
    u32 species = TradeSpecies(save, type, version);
    const u16 *nickname = TradeNickname(save, type);
    if (Matches(species, nickname, 1))
        GetString(GlobalMsg_PokeName, species, out);
    else
        SetString(out, nickname);
}

void Name_BoxPrompt(const NameInput *input, StringBuffer *out)
{
    if (Matches(input->species, input->name->text, 1))
        GetString(GlobalMsg_PokeName, input->species, out);
    else
        CopyString(out, input->name);
}

void Name_Finish(void *work)
{
#if defined(B) || defined(W)
    NameInput *input = *(NameInput **)((u8 *)work + 0x2BC);
#else
    NameInput *input = *(NameInput **)((u8 *)work + 0x2D0);
#endif
    if (input->mode == 1 && !input->cancel && NameMode == 1 && Matches(input->species, input->name->text, 0))
    {
        sNameSection = 1;
        GetString(GlobalMsg_PokeName, input->species, input->name);
        sNameSection = 0;
    }
}
