/* unit.cpp - what only the view can get from the unit, passed on to the service through the block in core/link.h:
 * where the car is, the units chosen in the car's own settings, and the other way what the collapsed tile shows.
 *
 * All of it was read from the 3.2's own QtVictoriaIF.dll, its position interface has not been tried in a car. Every
 * function is looked up while running; without it the app has places to search for and settings of its own. */
#include "view.h"
#include "../core/link.h"

static link_block *g_link;
static WeatherShell *g_shell;

/* ---- the position --------------------------------------------------------------------------- */

/* QVICIFLocation calls this object back from a thread of its own: a pointer to { destructor, the position }. The position
 * comes by value, 24 bytes, of which the first two words are used here: longitude and latitude in thousandths of an
 * arcsecond. After it the satellites, which nobody here needs. */
static volatile int fix_lon, fix_lat;
static volatile unsigned fix_seq;                        /* odd while the two are written */
static void loc_gone(void *) {}
static void loc_fix(void *, int lon, int lat, unsigned, unsigned, unsigned, unsigned, const void *, int)
{
  unsigned s = fix_seq;
  LINK_STORE(fix_seq, s + 1);
  fix_lon = lon; fix_lat = lat;
  LINK_STORE(fix_seq, s + 2);
}
static void *const loc_vtable[2] = { (void *)loc_gone, (void *)loc_fix };
static struct { void *const *vtable; } loc_callback = { loc_vtable };

static struct {
  void *(*instance)();
  void (*initialize)(void *);
  int (*set_on)(void *, void *callback);
  int (*set_off)(void *);
  int (*request)(void *, int start);
} loc;
static bool gps_on;

static void gps(HANDLE m, bool on)
{
  if (on == gps_on) return;
  gps_on = on;
  void *o = loc.request ? loc.instance() : 0;
  if (on && !o && m) {
    *(void **)&loc.instance = GetProcAddressW(m, L"?GetInstance@QVICIFLocation@@SAPAV1@XZ");
    *(void **)&loc.initialize = GetProcAddressW(m, L"?Initialize@QVICIFLocation@@QAAXXZ");
    *(void **)&loc.set_on = GetProcAddressW(m, L"?SetOnEventCallback@QVICIFLocation@@QAA_NPAVAbstractQVICIFLocationCallback@@@Z");
    *(void **)&loc.set_off = GetProcAddressW(m, L"?SetOffEventCallback@QVICIFLocation@@QAA_NXZ");
    *(void **)&loc.request = GetProcAddressW(m, L"?RequestGNSSData@QVICIFLocation@@QBA_N_N@Z");
    if (!loc.instance || !loc.initialize || !loc.set_on || !loc.set_off) loc.request = 0;
    o = loc.request ? loc.instance() : 0;
  }
  if (!o) { ihu_log(L"[gps] this unit does not have it"); LINK_STORE(g_link->gps_state, GPS_MISSING); return; }
  if (on) {
    loc.initialize(o);                                   /* does nothing the second time */
    int set = loc.set_on(o, &loc_callback) & 0xff, asked = loc.request(o, 1) & 0xff;
    ihu_log(L"[gps] asked for the position: %d %d", set, asked);
    LINK_STORE(g_link->gps_state, set && asked ? GPS_ASKED : GPS_MISSING);
  } else {
    int stopped = loc.request(o, 0) & 0xff, off = loc.set_off(o) & 0xff;
    ihu_log(L"[gps] no longer wanted: %d %d", stopped, off);
    LINK_STORE(g_link->gps_state, GPS_OFF);
  }
}

/* ---- a destination for the car's own navigation ------------------------------------------------- */

/* RequestBuiltInNaviDestination(longitude, latitude), thousandths of an arcsecond. QtArbiter.exe of the 3.2 takes the message
 * ("NTF_requestBuiltInNaviDestination() ... Lon=%d Lat=%d"), leaves it when a navigation app of Qt is running, and hands it to
 * the built-in navigation otherwise. Read from both files; in a car the call is taken. */
static unsigned nav_seen;
static void navigate(HANDLE m)
{
  static void *(*instance)();
  static void (*initialize)(void *);
  static int (*go)(void *, int lon, int lat);
  unsigned s = LINK_LOAD(g_link->nav_seq);
  if (s == nav_seen || (s & 1)) return;
  int lat = g_link->nav_lat, lon = g_link->nav_lon;
  if (LINK_LOAD(g_link->nav_seq) != s) return;            /* written meanwhile: the next time */
  nav_seen = s;
  if (!go && m) {
    *(void **)&instance = GetProcAddressW(m, L"?GetInstance@QVICIFBuiltInNavi@@SAPAV1@XZ");
    *(void **)&initialize = GetProcAddressW(m, L"?Initialize@QVICIFBuiltInNavi@@QAAXXZ");
    if (instance && initialize) *(void **)&go = GetProcAddressW(m, L"?RequestBuiltInNaviDestination@QVICIFBuiltInNavi@@QBA_NHH@Z");
  }
  void *o = go ? instance() : 0;
  int took = 0;
  if (o) { initialize(o); took = go(o, lon, lat) & 0xff; }  /* the first does nothing the second time */
  ihu_log(L"[nav] a destination for the car's navigation: there %d, taken %d", o != 0, took);      /* not which */
  g_link->nav_ok = took != 0;
  LINK_STORE(g_link->nav_done, s);
}

/* ---- the units of the car's own settings ------------------------------------------------------ */

static void units(HANDLE m)
{
  static void *(*instance)();
  static int (*temp)(void *), (*clock)(void *), (*speed)(void *);
  static bool looked;
  if (!looked) {
    looked = true;
    if (m) {
      *(void **)&instance = GetProcAddressW(m, L"?GetInstance@QVICIFLocale@@SAPAV1@XZ");
      *(void **)&temp = GetProcAddressW(m, L"?RequestGetTemperatureUnit@QVICIFLocale@@QBA?AW4QVICIF_TEMP_UNIT@QVICIFCommon@@XZ");
      *(void **)&clock = GetProcAddressW(m, L"?RequestGetClockFormat@QVICIFLocale@@QBA?AW4QVICIF_CLK_FMT@QVICIFCommon@@XZ");
      *(void **)&speed = GetProcAddressW(m, L"?RequestGetSpeedUnit@QVICIFLocale@@QBA?AW4QVICIF_SPD_UNIT@QVICIFCommon@@XZ");
    }
    ihu_log(L"[units] the car's own: %d %d %d %d", instance != 0, temp != 0, clock != 0, speed != 0);
  }
  void *o = instance ? instance() : 0;
  if (!o) return;
  int t = temp ? temp(o) : 2, c = clock ? clock(o) : 2, s = speed ? speed(o) : 2;
  if (g_link->units_known && t == g_link->temp && c == g_link->clock && s == g_link->speed) return;
  g_link->temp = t; g_link->clock = c; g_link->speed = s;
  LINK_STORE(g_link->units_known, 1);
  ihu_log(L"[units] temperature %d, clock %d, speed %d", t, c, s);
}

/* ---- what the car uses ------------------------------------------------------------------------- */

/* The trip computer's average, as QtArbiter.exe reads it: APS_UserDataSetting of AppSettingLib.dll, which looks into the
 * unit's shared memory. Neither file says how the number is scaled. Tenths are taken for granted and anything that no car
 * uses is left out; only when the car is set to litres (unit 0). The log has the number as it came: 0 in a car in battery save mode. */
static void consumption()
{
  static void (*make)(void *), (*unmake)(void *);
  static int (*average)(void *), (*unit)(void *);
  static bool looked;
  static int told = -1, last = -1;
  if (!looked) {
    looked = true;
    HANDLE m = LoadLibraryW(L"AppSettingLib.dll");
    if (m) {
      *(void **)&make = GetProcAddressW(m, L"??0APS_UserDataSetting@@QAA@XZ");
      *(void **)&unmake = GetProcAddressW(m, L"??1APS_UserDataSetting@@UAA@XZ");
      *(void **)&average = GetProcAddressW(m, L"?GetAvgFuelConsumption@APS_UserDataSetting@@QAAHXZ");
      *(void **)&unit = GetProcAddressW(m, L"?GetFuelConsumptionUnit@APS_UserDataSetting@@QAAEXZ");
    }
    if (!make || !unmake || !average || !unit) { average = 0; ihu_log(L"[use] this unit does not tell"); }
  }
  if (!average) return;
  static unsigned long long room[64];                     /* the unit's own programs give it 72 bytes */
  make(room);
  int a = average(room), u = unit(room) & 0xff;
  unmake(room);
  if (told != u || last != a) { told = u; last = a; ihu_log(L"[use] the trip computer's average: %d, unit %d", a, u); }
  LINK_STORE(g_link->car_use, u == 0 && a >= 15 && a <= 300 ? (unsigned)a : 0u);
}

/* ---- the tile, and all of it twice a second ------------------------------------------------------ */

static void tile()
{
  static unsigned seen;
  char text[64], icon[40];
  wchar_t wt[64], wi[40];
  unsigned s = LINK_LOAD(g_link->tile_seq);
  int i;
  if (s == seen || (s & 1)) return;
  for (i = 0; i < 64; i++) text[i] = g_link->tile_text[i];
  for (i = 0; i < 40; i++) icon[i] = g_link->tile_icon[i];
  if (LINK_LOAD(g_link->tile_seq) != s) return;           /* written meanwhile: the next time */
  text[63] = icon[39] = 0;
  seen = s;
  if (MultiByteToWideChar(65001, 0, text, -1, wt, 64) <= 0) wt[0] = 0;
  for (i = 0; icon[i]; i++) wi[i] = (wchar_t)icon[i];
  wi[i] = 0;
  shell_tile(g_shell, wt, wi);
}

class UnitPump : public QObject {
public:
  explicit UnitPump(HANDLE m) : QObject(0), dll(m), beats(0) {}
  const QMetaObject *metaObject() const override { return qobject_meta_import; }   /* no signals or slots of its own */
protected:
  void timerEvent(QTimerEvent *) override
  {
    gps(dll, LINK_LOAD(g_link->gps_want) != 0);
    unsigned s = LINK_LOAD(fix_seq);
    if (gps_on && s && !(s & 1) && s != passed) {
      int lon = fix_lon, lat = fix_lat;
      if (LINK_LOAD(fix_seq) == s) {
        passed = s;
        unsigned q = g_link->gps_seq | 1;                /* also when a view before this one ended while writing */
        LINK_STORE(g_link->gps_seq, q);
        g_link->gps_lat = lat; g_link->gps_lon = lon;
        LINK_STORE(g_link->gps_seq, q + 1);
      }
    }
    if (beats % 40 == 21) consumption();
    if (beats++ % 40 == 1) units(dll);                   /* they may be changed in the car's settings at any time */
    navigate(dll);
    tile();
  }
private:
  HANDLE dll;
  unsigned beats, passed = 0;
};

void unit_start(WeatherShell *shell)
{
  g_shell = shell;
  HANDLE h = CreateFileMappingW(INVALID_HANDLE_VALUE, 0, PAGE_READWRITE, 0, sizeof(link_block), LINK_MAP);
  g_link = h ? (link_block *)MapViewOfFile(h, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(link_block)) : 0;
  if (!g_link) { ihu_log(L"[fuel] no shared memory with the service, error %u", GetLastError()); return; }
  LINK_STORE(g_link->gps_state, GPS_OFF);
  nav_seen = LINK_LOAD(g_link->nav_seq);                  /* asked of a view before this one: too late */
  HANDLE m = LoadLibraryW(L"QtVictoriaIF.dll");
  UnitPump *p = new (ihu_alloc(sizeof(UnitPump) + 64)) UnitPump(m);
  ihu_log(L"[fuel] looking after the unit, timer %d", p->startTimer(500, Qt::CoarseTimer));
}

void unit_stop()
{
  if (g_link) gps(0, false);
}
