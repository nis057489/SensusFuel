/* link.h - what the two programs of the app tell each other, in a block of shared memory.
 *
 * Only the view can ask the unit for its position, its units and its tile: the unit knows an app by the run its view was
 * started with. The service does everything else. Numbers that belong together are guarded by a counter that is odd
 * while they are being written. */
#pragma once

#define LINK_MAP L"SensusFuelLink"
#define LINK_LOAD(p) __atomic_load_n(&(p), __ATOMIC_ACQUIRE)
#define LINK_STORE(p, v) __atomic_store_n(&(p), (v), __ATOMIC_RELEASE)

enum { GPS_OFF, GPS_ASKED, GPS_MISSING };

typedef struct {
  unsigned gps_want;                        /* service: 1 while the position is wanted */
  unsigned gps_state;                       /* view: GPS_... */
  unsigned gps_seq;                         /* view: grows with each position */
  int gps_lat, gps_lon;                     /* view: thousandths of an arcsecond, as the unit gives them */
  unsigned units_known;                     /* view: 1 once the three below are read */
  int temp, clock, speed;                   /* view: 0 C, 24 h, km/h; 1 F, 12 h, mph; else not known */
  unsigned tile_seq;                        /* service: grows with each new text */
  char tile_text[64];                       /* service: "Gothenburg 12°", UTF-8; "" for only the app's name */
  char tile_icon[40];                       /* service: tile-<this>.png */
  unsigned nav_seq;                         /* service: grows with each destination for the car's navigation */
  int nav_lat, nav_lon;                     /* service: thousandths of an arcsecond, as the unit wants them */
  unsigned car_use;                         /* view: what the trip computer says the car uses on average, tenths of a litre for 100 km; 0: not known */
  unsigned nav_done, nav_ok;                /* view: the nav_seq it has passed on, and 1 if the unit took it */
} link_block;
