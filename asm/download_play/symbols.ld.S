#if defined(B) || defined(W)
#ifdef W
#define MAIN_DELTA 0x18
#define OVERLAY_DELTA 0x20
#else
#define MAIN_DELTA 0
#define OVERLAY_DELTA 0
#endif
MODULE_ADDRESS = 0x021f6f80 + OVERLAY_DELTA;
Native_InitEntry = 0x021f0630 + OVERLAY_DELTA;
Native_StartEntry = 0x021f06ec + OVERLAY_DELTA;
Native_GetStateEntry = 0x021f0c14 + OVERLAY_DELTA;
Native_Callback = 0x021f0a11 + OVERLAY_DELTA;
Native_State = 0x021f6e14 + OVERLAY_DELTA;
MB_CommSetParentStateCallback = 0x021f1a20 + OVERLAY_DELTA;
MB_CommGetChildUser = 0x021f1a48 + OVERLAY_DELTA;
MB_CommResponseRequest = 0x021f1b14 + OVERLAY_DELTA;
Native_AllocAligned32 = 0x0203d620 + MAIN_DELTA;
Native_FreeAligned32 = 0x0203d654 + MAIN_DELTA;
FS_InitFile = 0x020787b8 + MAIN_DELTA;
FS_OpenFile = 0x02078b24 + MAIN_DELTA;
FS_CloseFile = 0x0207898c + MAIN_DELTA;
FS_GetLength = 0x020789a0 + MAIN_DELTA;
FS_TellFile = 0x020789f8 + MAIN_DELTA;
FS_SeekFile = 0x02078a50 + MAIN_DELTA;
FSi_SendCommand = 0x02077c8c + MAIN_DELTA;
WM_SetMPDataToPortEx = 0x0208fbc0 + MAIN_DELTA;
WM_SetPortCallback = 0x0208ea18 + MAIN_DELTA;
OS_DisableInterrupts = 0x02087894 + MAIN_DELTA;
OS_RestoreInterrupts = 0x020878a8 + MAIN_DELTA;
Native_GetOwnerInfo = 0x02087b94 + MAIN_DELTA;
RTC_GetDate = 0x02088770 + MAIN_DELTA;
RTC_GetTime = 0x02088818 + MAIN_DELTA;
#else
#ifdef W2
#define MAIN_DELTA 0x2c
#define OVERLAY_DELTA 0x20
#else
#define MAIN_DELTA 0
#define OVERLAY_DELTA 0
#endif
MODULE_ADDRESS = 0x021a42e0 + OVERLAY_DELTA;
Native_InitEntry = 0x0219e8a8 + OVERLAY_DELTA;
Native_StartEntry = 0x0219e974 + OVERLAY_DELTA;
Native_GetStateEntry = 0x0219eea0 + OVERLAY_DELTA;
Native_Callback = 0x0219eca1 + OVERLAY_DELTA;
Native_State = 0x021a4154 + OVERLAY_DELTA;
MB_CommSetParentStateCallback = 0x021a0305 + OVERLAY_DELTA;
MB_CommGetChildUser = 0x021a0325 + OVERLAY_DELTA;
MB_CommResponseRequest = 0x021a03ad + OVERLAY_DELTA;
Native_AllocAligned32 = 0x02042b85 + MAIN_DELTA;
Native_FreeAligned32 = 0x02042bb1 + MAIN_DELTA;
FS_InitFile = 0x0207095d + MAIN_DELTA;
FS_OpenFile = 0x02070b81 + MAIN_DELTA;
FS_CloseFile = 0x02070a95 + MAIN_DELTA;
FS_GetLength = 0x02070aa1 + MAIN_DELTA;
FS_TellFile = 0x02070ad5 + MAIN_DELTA;
FS_SeekFile = 0x02070b09 + MAIN_DELTA;
FSi_SendCommand = 0x02070235 + MAIN_DELTA;
WM_SetMPDataToPortEx = 0x02081679 + MAIN_DELTA;
WM_SetPortCallback = 0x02080b8d + MAIN_DELTA;
OS_DisableInterrupts = 0x0207bdc4 + MAIN_DELTA;
OS_RestoreInterrupts = 0x0207bdd8 + MAIN_DELTA;
Native_GetOwnerInfo = 0x0207c031 + MAIN_DELTA;
RTC_GetDate = 0x0207c8f1 + MAIN_DELTA;
RTC_GetTime = 0x0207c961 + MAIN_DELTA;
#endif
Native_InitReturn = Native_InitEntry + 9;
Native_StartReturn = Native_StartEntry + 9;
