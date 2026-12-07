#pragma once
// Capsule Radar — Marine (AIS) — build & user configuration.
// Sibling of the aircraft "Capsule Radar". The pin map, panel gaps, touch driver and
// which peripherals exist all live in a per-board header (see the Board section below).

#define FW_VERSION "0.3.0"   // shown on the web config page + Stats screen; bump on release

// ---------- Home location (default: Dénia, Spain — coastal, good AIS coverage) ----------
// Overridable at runtime via the captive portal (stored in NVS).
#define HOME_LAT_DEFAULT   38.8409
#define HOME_LON_DEFAULT    0.1059

// ---------- Radar (range in NAUTICAL MILES — marine convention) ----------
#define RANGE_NM_DEFAULT    10.0f          // display range (outer ring)
static const float RANGE_STEPS_NM[] = {2.0f, 5.0f, 10.0f, 20.0f, 40.0f};
// The AIS subscription bounding box is built from home ± a delta wider than the display
// range, so vessels just outside the scope show as edge markers. 1 deg lat ~= 60 nm;
// 1 deg lon ~= 60*cos(lat) nm. AIS_BOX_NM is the half-extent of the box (per side).
#define AIS_BOX_MARGIN      1.5f           // box half-extent = display range * this factor
#define MOTION_INTERP       1              // 1 = glyphs glide between updates; 0 = snap
// Ships report far less often than planes (moving: 2-10 s, anchored: ~3 min) and move
// slowly, so expire gently — don't drop a vessel that simply went quiet at anchor.
#define SHIP_STALE_MS       (12 * 60 * 1000)   // drop vessels not seen in ~12 min
#define AIS_MAX_SHIPS       100                // hard cap parsed/kept (protect RAM in busy harbours)
#ifndef RADAR_MAX_DRAWN
#define RADAR_MAX_DRAWN     60                 // nearest vessels drawn on the scope and in the list (was 20; +8% loop time on a 1.75)
#endif

// Colour mode: 0 = by navigation status (under way / anchored / moored / fishing / sailing),
// 1 = by ship type category (cargo / tanker / passenger / fishing / sailing / service / other).
// Default is navigation status (the richer marine signal); switchable in settings.
#define COLOR_MODE_DEFAULT  0

// ---------- Screen (CO5300 AMOLED) ----------
#define SCREEN_W            466
#define SCREEN_H            466
#define SCREEN_CX           233
#define SCREEN_CY           233
#define RADAR_R_OUTER_PX    218            // outer ring radius in pixels
#define LV_COLOR_DEPTH_BITS 16
// LCD_COL_OFFSET / LCD_ROW_OFFSET / LCD_QSPI_HZ are panel-specific -> board header.
#define BRIGHTNESS_DEFAULT  200            // 0..255, panel brightness via cmd 0x51
#define TZ_STR              "CET-1CEST,M3.5.0,M10.5.0/3"  // POSIX TZ (Spain) for local time/date
#define BRIGHTNESS_IDLE     25             // dimmed after no touch for IDLE_DIM_MS
#define IDLE_DIM_MS         20000          // dim the screen after this long without a touch

// ---------- AIS feed: Open Waters AIS (free for personal use, no key; openwaters.io/ais) ----------
// Open ONE persistent secure WebSocket, send the bounding-box subscription, then receive
// vessel messages pushed in real time. Protocol notes in feed_openwaters.h; see docs/DATA_SOURCE.md.
// Anonymous limits (7 Dec 2026): 2 sockets per address, 20 messages/s, 100 square degrees.
#define AIS_HOST            "ais.openwaters.io"
#define AIS_PORT            443
#define AIS_PATH            "/v1/stream"
// Open Waters asks for the app's name and a contact URL in the User-Agent.
#define AIS_USER_AGENT      "CapsuleRadarMarine/" FW_VERSION " (ESP32-S3 hobby; +https://github.com/socquique/capsule-radar-ais)"
#define AIS_TLS_INSECURE    1               // 1 = setInsecure() (hobby). 0 = pin a root CA.
// Keepalive, ours rather than the library's: its heartbeat pings the moment the socket opens and
// allows 3 s for the pong, which waits behind the snapshot burst; and its miss counter is never
// reset on reconnect, so after two misses every connection was dropped within seconds.
#define AIS_WS_PING_MS        30000UL       // send a ping this often while connected
#define AIS_WS_SILENT_MS      90000UL       // nothing at all received (vessel or pong) -> reconnect
#define AIS_WS_LOOPS_PER_TICK 16            // drain up to this many frames per ais_task pass
#define AIS_RECONNECT_MIN_MS  2000UL        // retry interval in the first minute without data
#define AIS_RECONNECT_MID_MS  30000UL       // ...in the first ten minutes
#define AIS_RECONNECT_MAX_MS  300000UL      // ...and after that
// A TLS handshake needs two ~17 KB contiguous internal blocks. If the heap is too fragmented
// for that, only a reboot helps. Never reboot just because the server is down.
#define AIS_TLS_MIN_BLOCK     (20 * 1024)
#define AIS_HEAP_REBOOT_MIN_UPTIME_MS (60UL * 60 * 1000)   // at most one such reboot an hour
// Self-heal: a socket can stay "connected" yet stream nothing (seen with aisstream). If no AIS message
// arrives for this long while connected, drop + reopen the socket (re-subscribes).
#define AIS_STALE_RECONNECT_MS (8 * 60 * 1000)

// ---------- AIS feed: AIS-catcher receiver on the local network (plain HTTP) ----------
#define AIS_RX_PORT_DEFAULT   8119          // the "Main" server of a standard AIS-catcher install
#define AIS_RX_POLL_MS        10000UL       // one vessel list every 10 s
#define AIS_RX_POLL_MAX_MS    60000UL       // backoff ceiling while the receiver doesn't answer
#define AIS_RX_MAX_BODY       (1024 * 1024) // give up on a larger reply (PSRAM)

// ---------- Debug ----------
#ifndef DEBUG_MEM
#define DEBUG_MEM           0               // 1 = print a [mem] heap/fps line every 5s on serial
#endif

// ---------- Board ----------
// The pin map, panel gaps, touch driver and which peripherals exist all live in a
// per-board header. Select one with a build flag in platformio.ini; the 1.75 is the
// default so an unflagged build behaves exactly as before.
//   -DBOARD_AMOLED_143  -> Waveshare ESP32-S3-Touch-AMOLED-1.43
//   (none)              -> Waveshare ESP32-S3-Touch-AMOLED-1.75  (reference board)
// Never guess pins for a new board: take them from the vendor demo or the Arduino
// core board variant, then confirm them on hardware before committing.
#if defined(BOARD_AMOLED_143)
#  include "boards/board_amoled_143.h"
#else
#  include "boards/board_amoled_175.h"
#endif

// Safety net: catches a board header that still has placeholder pins in it.
#if (PIN_LCD_SCLK < 0) || (PIN_I2C_SDA < 0)
#  error "board header: QSPI/I2C pins are placeholders (-1). Fill in the real values."
#endif
