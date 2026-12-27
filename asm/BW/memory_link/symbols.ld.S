#ifdef W
#define SDK 0x18
#define PRINT 0x1c
#define MENU 0x1c
#define LIST 0x54
#define DATA 0x20
MenuExtension = 0x021bd920;
#else
#define SDK 0
#define PRINT 0
#define MENU 0
#define LIST 0
#define DATA 0
MenuExtension = 0x021bd8e0;
#endif

LinkApplication = 0x021b9440 + DATA;
OfficialClientBase = 0x021c8800;
MenuTable = 0x021bd4e0 + LIST;
MenuTemplate = 0x021bd510 + LIST;
MenuFrameCount = 0x021bb22a + LIST;
Native_MenuEnd = 0x021b9eb5 + MENU;
Native_MenuRelease = 0x021ba041 + MENU;
Native_MenuInitWait = 0x021ba169 + MENU;
Native_MenuMain = 0x021ba1d9 + MENU;
Native_PutListObj = 0x021bb485 + LIST;
Native_PutListItem = 0x021bb63d + LIST;
Native_ScrollObj = 0x021bb6fd + LIST;
Native_Button = 0x021bbf51 + LIST;
Native_GetSave = 0x020070a5;
Native_GetBlock = 0x020071d1;
Native_PlaySound = 0x020061e5;
Native_Print = 0x0201c805 + PRINT;
Native_AddFrame = 0x0202c87d + SDK;
Native_BindWindow = 0x0202ccfd + SDK;
Native_FrameBuffer = 0x0202cdc5 + SDK;
Native_Keys = 0x02036134 + SDK;
Native_WriteScreen = 0x02040f28 + SDK;
Native_LoadScreen = 0x020419c4 + SDK;
Native_CreateWindow = 0x02044ffc + SDK;
Native_DeleteWindow = 0x020451f4 + SDK;
Native_UpdateWindow = 0x02045240 + SDK;
Native_Bitmap = 0x0204567c + SDK;
NativeVBlank_Create = 0x020056a1;
NativeVBlank_Delete = 0x02030d04 + SDK;
NativeTouch_GetPosition = 0x02035b10 + SDK;
NativeHeap_Create = 0x020304a4 + SDK;
NativeHeap_Delete = 0x02030548 + SDK;
NativeHeap_Alloc = 0x0203058c + SDK;
NativeHeap_Free = 0x02030608 + SDK;
NativeProc_Next = 0x02031150 + SDK;
NativeProc_Free = 0x0203142c + SDK;
NativeOverlay_Unload = 0x020348b4 + SDK;
NativeOverlay_Load = 0x0203491c + SDK;
NativeFS_InitFile = 0x020787b8 + SDK;
NativeFS_OpenFile = 0x02078b24 + SDK;
NativeFS_CloseFile = 0x0207898c + SDK;
NativeFS_SeekFile = 0x02078a50 + SDK;
NativeFS_ReadFile = 0x02078a7c + SDK;
NativeMATH_CRC16InitTable = 0x020818c4 + SDK;
NativeMATH_CRC16Update = 0x0208194c + SDK;
NativeDC_InvalidateRange = 0x020861c4 + SDK;
NativeDC_FlushRange = 0x020861fc + SDK;
NativeOS_IsRunOnTwl = 0x02085c48 + SDK;
NativeOS_DisableInterrupts = 0x02087894 + SDK;
NativeOS_RestoreInterrupts = 0x020878a8 + SDK;
NativeOS_Terminate = 0x020881cc + SDK;
NativeRTC_GetDate = 0x02088770 + SDK;
NativeRTC_GetTime = 0x02088818 + SDK;
NativeSND_Init = 0x02089754 + SDK;
NativeSND_RecvReply = 0x02089884 + SDK;
NativeSND_AllocCommand = 0x02089984 + SDK;
NativeSND_PushCommand = 0x02089a0c + SDK;
NativeSND_FlushCommand = 0x02089a44 + SDK;
NativeSND_WaitForProc = 0x02089be0 + SDK;
NativeSND_GetCurrentTag = 0x02089c4c + SDK;
NativeSND_IsTagFinished = 0x02089c78 + SDK;
NativeSND_IncAlarmId = 0x02089ecc + SDK;
NativeSND_SetAlarmHandler = 0x02089eec + SDK;
NativeSND_SharedWork = 0x02152d40 + DATA;
NativeTP_GetUserInfo = 0x0208a8a4 + SDK;
NativeTP_SetCalibrateParam = 0x0208a938 + SDK;
NativeTP_CalcCalibrateParam = 0x0208ae24 + SDK;
NativePM_ReadRegister = 0x0208bce4 + SDK;
NativeWM_SetPortCallback = 0x0208ea18 + SDK;
NativeWM_GetMPSendBufferSize = 0x0208eb40 + SDK;
NativeWM_GetMPReceiveBufferSize = 0x0208ebb0 + SDK;
NativeWM_GetAllowedChannel = 0x0208ed6c + SDK;
NativeWM_GetLinkLevel = 0x0208eda8 + SDK;
NativeWM_Initialize = 0x0208f27c + SDK;
NativeWM_Reset = 0x0208f30c + SDK;
NativeWM_End = 0x0208f348 + SDK;
NativeWMi_SetCallback = 0x0208e234 + SDK;
NativeWMi_SendCommandDirect = 0x0208e358 + SDK;
NativeWM_EndScan = 0x0208f714 + SDK;
NativeWM_StartConnectEx = 0x0208f758 + SDK;
NativeWM_Disconnect = 0x0208f844 + SDK;
NativeWMi_StartMP = 0x0208f934 + SDK;
NativeWM_StartMP = 0x0208fb58 + SDK;
NativeWM_SetMPDataToPortEx = 0x0208fbc0 + SDK;
NativeWM_SetLifeTime = 0x02090cf8 + SDK;

OfficialCommon_Continue = OfficialClientBase + 0xdc4;
OfficialCommon_Update = OfficialClientBase + 0xf30;
OfficialCommon_Draw = OfficialClientBase + 0xd88;
OfficialCommon_VBlank = OfficialClientBase + 0xfa4;
OfficialCommon_VBlankCallback = OfficialClientBase + 0xf68;
OfficialGraphics_EndFrame = OfficialClientBase + 0x1a205;
OfficialSound_Init = OfficialClientBase + 0x221c0;
OfficialSound_StopBGM = OfficialClientBase + 0x9b5c;
OfficialChild_Start = OfficialClientBase + 0xd28;
OfficialChild_Main = OfficialClientBase + 0xe184;
OfficialChild_Exit = OfficialClientBase + 0xe114;
OfficialFadeOut = OfficialClientBase + 0xe6c0;
OfficialMessage_IsFinished = OfficialClientBase + 0xd6cc;
OfficialMessage_Set = OfficialClientBase + 0xd444;
OfficialMessage_SetMode = OfficialClientBase + 0xd6e0;
OfficialNetwork_Template = OfficialClientBase + 0x37a14;
OfficialNetwork_Show = OfficialClientBase + 0x11b59;
OfficialNetwork_Configure = OfficialClientBase + 0x11bfd;
OfficialSND_SharedWork = OfficialClientBase + 0x3f000 + (0x02116d40 - 0x020dc880 - 0x30000);
