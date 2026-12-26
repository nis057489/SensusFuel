/* places.c - finds places by name and names positions, from content\places.tsv: no connection needed, and nobody else
 * learns what is typed. The table is read when it is first wanted and given back later. */
#include "app.h"
#include "platform/platform.h"

#define KEEP_MS 120000u

static char g_path[300], *g_text;
static u32 g_used, g_size;

void places_init(const char *path) { st_copy(g_path, sizeof g_path, path); }

static const char *table(void)
{
  g_used = pl_ticks();
  if (!g_text) {
    g_text = pl_read_all(g_path, &g_size, 8u << 20);
    pl_log("table of places: %u kB", g_text ? g_size / 1024u : 0u);
  }
  return g_text;
}

void places_tidy(void)
{
  pl_lock();
  if (g_text && pl_ticks() - g_used > KEEP_MS) { pl_free(g_text); g_text = 0; }
  pl_unlock();
}

/* lower case, without accents, dots and apostrophes, "-" as a space: as the names to search in are written */
static void fold(const char *s, char *out, u32 cap)
{
  static const char LATIN1[] = "aaaaaa\1ceeeeiiiidnooooo\1ouuuuy\1\1aaaaaa\1ceeeeiiiidnooooo\1ouuuuy\1y";      /* U+00C0..U+00FF; 1: two letters */
  u32 n = 0;
  while (*s == ' ') s++;
  for (; *s && n + 3 < cap; s++) {
    u8 c = (u8)*s;
    if (c == 0xC3 && ((u8)s[1] & 0xC0) == 0x80) {
      u32 i = (u32)((u8)*++s & 0x3F);
      if (LATIN1[i] != 1) out[n++] = LATIN1[i];
      else { const char *two = (i & 31) == 6 ? "ae" : (i & 31) == 30 ? "th" : i == 31 ? "ss" : ""; while (*two) out[n++] = *two++; }
    } else if (c == '-') out[n++] = ' ';
    else if (c == '.' || c == '\'') continue;           /* st. petersburg, l'aquila */
    else out[n++] = st_lower((char)c);
  }
  while (n && out[n - 1] == ' ') n--;
  out[n] = 0;
}

typedef struct { const char *f[6]; u32 len[6]; } row;

/* the next line; 0 at the end */
static const char *next(const char *p, row *r)
{
  u32 i = 0;
  if (!*p) return 0;
  memset(r, 0, sizeof *r);
  r->f[0] = p;
  for (; *p && *p != '\n'; p++)
    if (*p == '\t' && i < 5) { r->len[i] = (u32)(p - r->f[i]); r->f[++i] = p + 1; }
  r->len[i] = (u32)(p - r->f[i]);
  return *p ? p + 1 : p;
}

static void take(char *out, u32 cap, const char *s, u32 n) { u32 k = n < cap - 1 ? n : cap - 1; while (k && k < n && ((u8)s[k] & 0xC0) == 0x80) k--; memcpy(out, s, k); out[k] = 0; }

static void country(const char *t, const char *code, char *out, u32 cap)
{
  out[0] = 0;
  for (; *t == '#'; t++) {
    if (t[1] == code[0] && t[2] == code[1]) { u32 n = 0; while (t[4 + n] && t[4 + n] != '\n') n++; take(out, cap, t + 4, n); return; }
    while (*t && *t != '\n') t++;
    if (!*t) return;
  }
}

static void subtitle(const char *t, const row *r, char *out, u32 cap)
{
  char c[60];
  country(t, r->f[2], c, sizeof c);
  take(out, cap, r->f[3], r->len[3]);
  if (out[0] && c[0]) st_cat(out, cap, ", ");
  st_cat(out, cap, c);
}

static int whole(const char *s) { int neg = *s == '-', v = 0; if (neg) s++; for (; *s >= '0' && *s <= '9'; s++) v = v * 10 + (*s - '0'); return neg ? -v : v; }

/* 3: its own name is just this, 2: one begins with it, 1: a later word of one does, 0: no */
static int match(const char *key, u32 klen, const char *q, u32 n)
{
  int best = 0;
  u32 i, j;
  for (i = 0; i + n <= klen; i++) {
    if (i && key[i - 1] != '|' && key[i - 1] != ' ') continue;
    for (j = 0; j < n && key[i + j] == q[j]; j++) {}
    if (j < n) continue;
    if (i && key[i - 1] == ' ') { if (!best) best = 1; }
    else if (!i && (n == klen || key[n] == '|')) return 3;
    else best = 2;
  }
  return best;
}

int places_search(const char *text, st_buf *b, u32 most)
{
  enum { FOUND = 12 };
  const char *t, *p, *hit[4][FOUND];
  u32 nhit[4] = { 0, 0, 0, 0 }, n, done = 0, i;
  char q[80], where[60], sub[96], f[100], one[80];
  int k;
  row r;
  sb_str(b, "[");
  pl_lock();
  t = table();
  fold(text, q, sizeof q);
  where[0] = 0;
  for (n = 0; q[n] && q[n] != ','; n++) {}
  if (q[n] == ',') { fold(q + n + 1, where, sizeof where); q[n] = 0; while (n && q[n - 1] == ' ') q[--n] = 0; }      /* "paris, tex" */
  if (most > FOUND) most = FOUND;
  if (t && n) {
    for (p = t; *p == '#'; ) { while (*p && *p != '\n') p++; if (*p) p++; }
    while (p && *p) {
      const char *line = p;
      p = next(p, &r);
      k = match(r.f[1] ? r.f[1] : "", r.len[1], q, n);
      if (!k || nhit[k] >= FOUND) continue;
      if (where[0]) { subtitle(t, &r, sub, sizeof sub); fold(sub, f, sizeof f); if (!match(f, st_len(f), where, st_len(where)) && !(st_len(where) == 2 && st_lower(r.f[2][0]) == where[0] && st_lower(r.f[2][1]) == where[1])) continue; }
      hit[k][nhit[k]++] = line;                       /* the table has the largest first */
    }
    for (k = 3; k >= 1; k--)
      for (i = 0; i < nhit[k] && done < most; i++) {
        next(hit[k][i], &r);
        take(one, sizeof one, r.f[0], r.len[0]);
        subtitle(t, &r, sub, sizeof sub);
        sb_str(b, done++ ? ",{\"name\":" : "{\"name\":"); sb_json(b, one);
        sb_str(b, ",\"sub\":"); sb_json(b, sub);
        sb_fmt(b, ",\"lat\":%d,\"lon\":%d}", whole(r.f[4]), whole(r.f[5]));
      }
  }
  pl_unlock();
  sb_str(b, "]");
  return (int)done;
}

static double cosine(double degrees)
{
  double x = degrees * 0.017453292519943295, s = x * x;
  return 1 - s / 2 * (1 - s / 12 * (1 - s / 30 * (1 - s / 56 * (1 - s / 90))));
}

/* both in millionths of a degree; metres, and how far east and north */
int geo_metres(int lat, int lon, int lat2, int lon2, int *east, int *north)
{
  double c = cosine(lat / 1000000.0), x, y, sq, root;
  int d = lon2 - lon, i;
  if (d > 180000000) d -= 360000000; else if (d < -180000000) d += 360000000;
  x = d * c * 0.11132; y = (lat2 - lat) * 0.11132;
  if (east) *east = (int)x;
  if (north) *north = (int)y;
  sq = x * x + y * y;
  if (sq < 1) return 0;
  for (root = 10000, i = 0; i < 40; i++) root = (root + sq / root) / 2;      /* Newton's square root */
  return (int)root;
}

double places_near(int lat, int lon, char *name, u32 namecap, char *sub, u32 subcap, char cc[3], char *region, u32 regioncap)
{
  const char *t, *p, *best = 0;
  double c = cosine(lat / 1000.0), least = 1e30, root;
  row r;
  int i;
  name[0] = sub[0] = cc[0] = region[0] = 0;
  pl_lock();
  t = table();
  if (t) {
    for (p = t; *p == '#'; ) { while (*p && *p != '\n') p++; if (*p) p++; }
    while (p && *p) {
      const char *line = p;
      double x, y;
      int d;
      p = next(p, &r);
      if (!r.f[5]) continue;
      d = whole(r.f[4]) - lat;
      if (d > 3000 || d < -3000) continue;            /* 330 km away is no name for it */
      y = d;
      d = whole(r.f[5]) - lon;
      if (d > 180000) d -= 360000; else if (d < -180000) d += 360000;
      x = d * c;
      if (x * x + y * y < least) { least = x * x + y * y; best = line; }
    }
    if (best) { next(best, &r); take(name, namecap, r.f[0], r.len[0]); subtitle(t, &r, sub, subcap); take(cc, 3, r.f[2], r.len[2]); take(region, regioncap, r.f[3], r.len[3]); }
  }
  pl_unlock();
  if (!best) return -1;
  for (root = 1000, i = 0; i < 40; i++) root = (root + least / root) / 2;      /* Newton's square root */
  root *= 0.11132;                                    /* thousandths of a degree to km */
  if (root > 400) { name[0] = sub[0] = cc[0] = region[0] = 0; return -1; }      /* at sea: no name for it */
  return root;
}
