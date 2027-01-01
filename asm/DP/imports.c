#define IMPORT __attribute__((naked))

IMPORT void SaveData_GetPointer() {}
IMPORT void SaveData_GetConfig() {}
IMPORT void Message_Open() {}
IMPORT void Message_Close() {}
IMPORT void Message_String() {}
IMPORT void Message_Raw() {}
IMPORT void String_Set() {}
IMPORT void String_Free() {}
IMPORT void BoxPokemon_Get() {}
IMPORT void SpeciesName_Raw() {}
IMPORT void SpeciesName_String() {}
IMPORT void Pokemon_Box() {}
IMPORT void RegisterPokemonName() {}
IMPORT void Pokemon_Set() {}
IMPORT void Pokemon_SetAbility() {}
IMPORT void Pokemon_CalcStats() {}

IMPORT void Intro_Message() {}
IMPORT void Config_DrawFirst() {}
IMPORT void Config_DrawRow() {}
#if defined(Pt)
IMPORT void Config_Confirm() {}
#else
IMPORT void Config_SetWindow() {}
#endif
IMPORT void Config_MoveCursor() {}
IMPORT void Config_Print() {}
IMPORT void Config_ClearRect() {}
IMPORT void Config_Sound() {}
IMPORT void Config_Transfer() {}
IMPORT void Config_LoadPalette() {}

#if defined(HG) || defined(SS)
IMPORT void ClearPokeWalkerPlayerData() {}
IMPORT void Intro_Buttons() {}
IMPORT void Intro_DeleteButtons() {}
IMPORT void Intro_ClearLayer() {}
IMPORT void Intro_Touch() {}
IMPORT void Intro_Layout() {}
IMPORT void Intro_InitButtons() {}
IMPORT void Intro_Cursor() {}
IMPORT void Intro_Select() {}
IMPORT void SetLayer() {}
IMPORT void SetScroll() {}
IMPORT void Config_Input() {}
IMPORT void Config_Adjust() {}
IMPORT void Config_InitSprites() {}
IMPORT void Config_CreateSprite() {}
IMPORT void Config_SpritePriority() {}
IMPORT void Config_MoveSprite() {}
IMPORT void Config_Tilemap() {}
IMPORT void Config_ShowTilemap() {}
IMPORT void Config_LoadCharacter() {}
IMPORT void Config_Free() {}
IMPORT void Config_HitTest() {}
#else
IMPORT void Intro_List() {}
IMPORT void Intro_AddItem() {}
IMPORT void Config_AddWindow() {}
IMPORT void Config_LoadObject() {}
#if defined(Pt)
IMPORT void Config_DiffParam() {}
IMPORT void Config_Description() {}
IMPORT void Config_PrintSummary() {}
#endif
#endif
