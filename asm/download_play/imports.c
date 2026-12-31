#include "gen5.h"

#define IMPORT __attribute__((naked))
#define IMPORT_ARM __attribute__((naked, target("arm")))

#if defined(B) || defined(W)
#define IMPORT_SDK IMPORT_ARM
#else
#define IMPORT_SDK IMPORT
#endif

IMPORT_SDK void FS_InitFile(FSFile *file) {}
IMPORT_SDK int FS_OpenFile(FSFile *file, const char *path) {}
IMPORT_SDK int FS_CloseFile(FSFile *file) {}
IMPORT_SDK int FS_SeekFile(FSFile *file, int offset, int whence) {}
IMPORT_SDK unsigned int FS_GetLength(FSFile *file) {}
IMPORT_SDK unsigned int FS_TellFile(FSFile *file) {}
IMPORT_SDK int FSi_SendCommand(FSFile *file, unsigned int command, int synchronous) {}
IMPORT_SDK void *Native_AllocAligned32(unsigned short heap, unsigned int size, const char *file, unsigned short line) {}
IMPORT_SDK void Native_FreeAligned32(void *memory) {}
IMPORT_SDK int WM_SetMPDataToPortEx(void (*callback)(void *), void *argument, const void *data,
                                  unsigned short size, unsigned short destinations, unsigned short port,
                                  unsigned short priority) {}
IMPORT_SDK int WM_SetPortCallback(unsigned short port, void (*callback)(void *), void *argument) {}
IMPORT_ARM unsigned int OS_DisableInterrupts(void) {}
IMPORT_ARM unsigned int OS_RestoreInterrupts(unsigned int interrupts) {}
IMPORT_SDK void Native_GetOwnerInfo(void *info) {}
IMPORT_SDK int RTC_GetDate(void *date) {}
IMPORT_SDK int RTC_GetTime(void *time) {}
IMPORT void Native_Callback(unsigned short aid, unsigned int event, void *argument) {}
IMPORT_SDK void MB_CommSetParentStateCallback(void (*callback)(unsigned short, unsigned int, void *)) {}
IMPORT_SDK const unsigned char *MB_CommGetChildUser(unsigned short aid) {}
IMPORT_SDK int MB_CommResponseRequest(unsigned short aid, unsigned int response) {}
