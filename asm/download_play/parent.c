#include "dlp_server.h"
#include "gen5.h"

#define HALF(p, off) (*(u16 *)((u8 *)(p) + (off)))
#define WORD(p, off) (*(u32 *)((u8 *)(p) + (off)))

struct Registry
{
  const char *path;
  const u16 *title;
  const u16 *description;
  const char *icon;
  const char *palette;
  u32 ggid;
  u32 players;
  u8 parameters[32];
};

#if defined(B) || defined(W)
void Native_Init(u32 ggid, u32 tgid);
#else
void Native_Init(u16 heap, u32 ggid, u32 tgid);
#endif
void Native_Start(const struct Registry *registry, u16 channel);
void Native_Callback(u16 aid, u32 event, void *argument);
extern volatile u16 Native_State;
void MB_CommSetParentStateCallback(void (*callback)(u16, u32, void *));
const u8 *MB_CommGetChildUser(u16 aid);
int MB_CommResponseRequest(u16 aid, u32 response);

static struct
{
  void *heap;
  u32 active;
  u32 callback;
  u32 updating;
  u32 booted;
  u32 ready;
  u32 selected;
  u32 finished;
  u32 disconnected;
  u32 ended;
  u32 failed;
  u16 original;
  u16 receiver;
  u8 original_mac[6];
  u8 current_mac[16][6];
  struct Registry registry;
  struct DlpInfo info;
  struct DlpFile files[2];
} relay;

static void native_callback(u16 aid, u32 event, void *argument)
{
  relay.callback = 1;
  Native_Callback(aid, event, argument);
  relay.callback = 0;
}

static void service_notify(u32 aid, u32 event, u32 file)
{
  (void)file;
  if (aid != relay.receiver)
    return;
  if (event == DLP_READY)
    relay.ready = 1;
  else if (event == DLP_FINISHED)
    relay.finished = 1;
  else if (event == DLP_FAILED)
    relay.failed = 1;
}

static void port(u32 number, void *argument)
{
  u32 aid = HALF(argument, 0x12);
  if (relay.active && aid == relay.receiver && HALF(argument, 2) == 0 && HALF(argument, 4) == 0x15)
  {
    if (number == 12)
      relay.selected = 1;
    dlp_request(number, aid, (const void *)WORD(argument, 0xc), HALF(argument, 0x10));
  }
}

static void port12(void *argument) { port(12, argument); }
static void port13(void *argument) { port(13, argument); }
static void port14(void *argument) { port(14, argument); }
static void port15(void *argument) { port(15, argument); }

static void parent_callback(u16 aid, u32 event, void *argument)
{
  u32 i;
  if (event == 12)
  {
    relay.ended = 1;
    return;
  }
  if (aid > 0 && aid < 16)
  {
    if (event == 2 && argument && HALF(argument, 2) == 0 && HALF(argument, 8) == 7)
      for (i = 0; i < 6; i++)
        relay.current_mac[aid][i] = ((u8 *)argument)[0xa + i];
    if (!relay.booted && event == 9)
    {
      relay.booted = 1;
      relay.original = aid;
      for (i = 0; i < 6; i++)
        relay.original_mac[i] = relay.current_mac[aid][i];
      return;
    }
    if (relay.booted)
    {
      if (event == 10)
      {
        const u8 *user = MB_CommGetChildUser(aid);
        u32 accepted = user && (user[0] & 15) == 1 && user[1] == 10;
        for (i = 0; accepted && i < 10; i++)
          accepted = HALF(user, 2 + i * 2) == 0x20;
        for (i = 0; accepted && i < 6; i++)
          accepted = relay.original_mac[i] == relay.current_mac[aid][i];
        if (accepted && !relay.finished)
        {
          relay.receiver = aid;
          dlp_connect(aid);
          MB_CommResponseRequest(aid, 1);
        }
        else
          MB_CommResponseRequest(aid, 0);
      }
      else if (event == 3 && aid == relay.receiver)
      {
        dlp_disconnect(aid);
        relay.disconnected = relay.finished;
        if (!relay.finished)
          relay.failed = 1;
      }
      return;
    }
  }
  native_callback(aid, event, argument);
}

#if defined(B) || defined(W)
void relay_init(u32 ggid, u32 tgid)
#else
void relay_init(u16 heap, u32 ggid, u32 tgid)
#endif
{
  u32 i;
  u8 *bytes = (u8 *)&relay;
  (void)ggid;
  for (i = 0; i < sizeof(relay); i++)
    bytes[i] = 0;
  relay.active = 1;
#if defined(B) || defined(W)
  relay.heap = (void *)0x5d;
  Native_Init(0x400120, tgid);
#else
  relay.heap = (void *)(u32)heap;
  Native_Init(heap, 0x400120, tgid);
#endif
  MB_CommSetParentStateCallback(parent_callback);
}

void relay_start(const struct Registry *registry, u16 channel)
{
  static const char names[2][8] = {{'d','e','m','o','m','e','n','u'}, {'r','o','m','0','0','0','0','d'}};
  u32 i, j;
  for (i = 0; i < sizeof(relay.registry); i++)
    ((u8 *)&relay.registry)[i] = ((const u8 *)registry)[i];
  relay.registry.path = "/dl_rom/station.srl";
  relay.registry.ggid = 0x400120;
  for (i = 0; i < 2; i++)
    for (j = 0; j < 8; j++)
      relay.files[i].name[j] = names[i][j];
  relay.files[0].path = "/dl_rom/demomenu";
  relay.files[1].path = registry->path;
  relay.info.data[1] = 1;
  relay.info.data[2] = 1;
  if (!dlp_init(relay.heap, relay.files, 2, &relay.info, service_notify))
  {
    Native_State = 7;
    return;
  }
  Native_Start(&relay.registry, channel);
  WM_SetPortCallback(12, port12, 0);
  WM_SetPortCallback(13, port13, 0);
  WM_SetPortCallback(14, port14, 0);
  WM_SetPortCallback(15, port15, 0);
}

u16 relay_get_state(void)
{
  if (relay.active && !relay.callback && !relay.updating)
  {
    relay.updating = 1;
    if (relay.ended)
    {
      if (dlp_stop())
      {
        WM_SetPortCallback(12, 0, 0);
        WM_SetPortCallback(13, 0, 0);
        WM_SetPortCallback(14, 0, 0);
        WM_SetPortCallback(15, 0, 0);
        native_callback(0, 12, 0);
        relay.active = 0;
      }
    }
    else if (relay.disconnected)
    {
      if (dlp_stop())
      {
        relay.disconnected = 0;
        native_callback(relay.original, 9, 0);
      }
    }
    else
    {
      if (relay.selected)
      {
        relay.selected = 0;
        RTC_GetDate(relay.info.data);
        RTC_GetTime(relay.info.data + 4);
        OS_GetOwnerInfo(relay.info.data + 7);
        dlp_set_info(&relay.info);
      }
      dlp_update();
      if (relay.ready)
        dlp_finish(1u << relay.receiver);
      if (relay.failed)
        Native_State = 7;
    }
    relay.updating = 0;
  }
  return Native_State;
}
