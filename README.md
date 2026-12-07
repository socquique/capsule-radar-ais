# Capsule Radar — Marine 🚢

<p align="center">
  <a href="https://socquique.github.io/capsule-radar-ais/"><img src="https://img.shields.io/badge/Flash%20in%20browser-FF6D00?logo=googlechrome&logoColor=white" alt="Flash in browser"></a>
  <img src="https://img.shields.io/badge/MakerWorld-coming%20soon-1A8917?logo=bambulab&logoColor=white" alt="MakerWorld – coming soon">
  <img src="https://img.shields.io/badge/board-ESP32--S3%20round%20AMOLED-E7352C?logo=espressif&logoColor=white" alt="Board: ESP32-S3 round AMOLED">
  <img src="https://img.shields.io/badge/feed-AIS%20%C2%B7%20AIS--catcher%20%2F%20Open%20Waters-0A7EA4" alt="Feed: AIS via AIS-catcher or Open Waters">
  <img src="https://img.shields.io/badge/live%20feed-%E2%9C%93%20verified%20on%20hardware-2ea043" alt="Live feed verified on hardware">
  <a href="https://github.com/socquique/capsule-radar-ais/releases"><img src="https://img.shields.io/github/v/tag/socquique/capsule-radar-ais?label=firmware&color=7B42BC" alt="Firmware version"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/code-MIT-2088FF" alt="License: MIT"></a>
  <a href="https://github.com/socquique/capsule-radar-ais/stargazers"><img src="https://img.shields.io/github/stars/socquique/capsule-radar-ais?style=social" alt="GitHub stars"></a>
</p>

<p align="center">
  <img src="docs/img/device.jpg" width="330" alt="Capsule Radar Marine on its tilt stand">
</p>
<p align="center"><sub>The finished build on its tilt stand — live AIS scope with the coastline, animated sweep, clock and range. Marine sibling of the aircraft Capsule Radar.</sub></p>

A live **AIS ship radar** for the **Waveshare ESP32-S3-Touch-AMOLED-1.75** — a round 466×466 AMOLED with capacitive touch. It gets nearby **vessels** over WiFi from an **AIS** feed or from your own receiver and plots them on a touch radar scope centered on your home, harbour, or a spot by a navigable river/canal — useful by the sea **and** inland. It's the **marine sibling of [Capsule Radar](https://github.com/socquique/capsule-radar)** (the live *aircraft* radar): same board, same look & feel, ships instead of planes.

| Phosphor | Orb | Amber CRT | Military |
|:--:|:--:|:--:|:--:|
| ![Phosphor](docs/img/radar.png) | ![Orb](docs/img/orb.png) | ![Amber](docs/img/amber.png) | ![Military](docs/img/military.png) |

<sub>Real AIS traffic around Dénia (a live snapshot from aisstream, 2026), rendered by the bundled desktop simulator — the device screen is round, so the square corners are off-panel.</sub>

## Features

- **Live vessel traffic** from your own **AIS-catcher** receiver, or online from [Open Waters AIS](https://openwaters.io/ais/) with nothing to set up (coverage varies a lot, see below). Memory-safe parser (JSON in PSRAM); in busy harbours it keeps the nearest 100 vessels.
- **Ship glyphs rotated by course (COG)**, an animated sweep and a coastline map; **anchored/moored vessels** shown as quiet dots, moving ones as arrows, with fading trails.
- **Colour-coded** by **navigation status** (under way / at anchor / moored / fishing / sailing) or by **ship type** (cargo / tanker / passenger / fishing / sailing / service) — switchable.
- **Four themes** (long-press the screen to cycle, or pick on the web; remembered across reboots): **Phosphor**, **Orb**, **Amber CRT**, **Military**.
- **Touch** (CST9217): tap a vessel → detail readout (**name, MMSI, type, speed SOG, course COG, heading, navigation status, destination, distance, bearing**). Swipe between **Radar / List / Stats** circular views; on-screen **range** button cycles nm steps (2 / 5 / 10 / 20 / 40 nm).
- **Big clock + date** with a north marker; **boot splash**; **alert pings** (ES8311 speaker) for **zone / proximity** events — e.g. a vessel entering the harbour, or a watched MMSI appearing (a friend's boat). Volume & mute on the web page.
- **Smooth motion**: glyphs glide between updates (interpolated) using cheap partial redraws.
- **Top HUD**: WiFi status (amber if the feed is stale), NTP/RTC clock, **battery %**, and the date.
- **Battery aware** (AXP2101), **real-time clock** (PCF85063, survives power loss), **smart brightness** (idle auto-dim + **face-down sleep** via the QMI8658 IMU).
- **GPS auto-location** (optional **-G** board variant — see below).
- **Configuration web page** at `http://capsule-marine.local/` — home point (map picker), range (nm), colour mode, theme, **time zone** (auto-detected), brightness, sound, the **ship data source** and its status, WiFi reset, and over-the-air firmware update. Settings persist in NVS.
- **First-boot setup** via a captive portal (`CapsuleMarine-Setup`) for WiFi and the ship data source.

## 📡 Where the ships come from

**The best source is your own receiver**: an RTL-SDR dongle or a dAISy, a VHF antenna, and a computer (a Raspberry Pi will do) running **[AIS-catcher](https://docs.aiscatcher.org/)** 0.71 or newer on the same network. You see what your antenna hears, small Class B boats included, with no account and no internet service involved. [Switch its API on](https://docs.aiscatcher.org/managed/api/), make it reachable from your network, and enter its address (e.g. `192.168.1.50:8119`, plus the key if you set one) on the radar's configuration page.

**Without a receiver, the radar uses [Open Waters AIS](https://openwaters.io/ais/)** online: no account, no key, nothing to type. Its coverage is good in **Norway, Finland** and around its volunteer receivers. Elsewhere it may show few ships or none: from mid-December 2026 it no longer passes on AISHub's data, and aisstream.io (the free feed this project was built on) closes on 31 December 2026. If your spot stays empty, a receiver is the fix, and adding yours to Open Waters helps everyone near you.

Coverage changes, so look at your area on [openwaters.io/ais](https://openwaters.io/ais/) (live map) and [its receiver network](https://openwaters.io/ais/network) before building one for the online feed alone. I'm also looking into other online providers.

## How is this different from [Capsule Radar](https://github.com/socquique/capsule-radar) (aircraft)?

Same board and enclosure family, same web/OTA/NVS plumbing — the **data layer and the scope** change:

| | Capsule Radar (aircraft) | **Capsule Radar — Marine (this)** |
|---|---|---|
| Tracks | Aircraft (ADS-B) | **Vessels (AIS)** |
| Source | airplanes.live — **HTTP polling** | **AIS-catcher on your network (HTTP)**, or Open Waters AIS (WebSocket) |
| Query | centre + radius | **lat/lon bounding box** |
| Glyph | plane triangle, by **altitude** | **ship hull by COG**, by **nav status / ship type**; anchored/moored as dots |
| Range | kilometres | **nautical miles** |
| Detail | callsign, alt, route + aircraft photo (looked up) | **name, MMSI, type, SOG, COG, heading, nav status, destination** (AIS already carries name + destination — no lookups) |
| Cadence | ~2 s polls | push, **slow movers** → longer trails & expiry (~12 min) |
| New dep | — | **`links2004/WebSockets`** (WSS) |

## GPS (optional, -G board variant)

The Waveshare **`-G`** board has an onboard GPS (Quectel **LC76G**). Turn it on from the web page and the radar **sets its own home point automatically**, with an on-screen **satellite status icon** (amber while acquiring, green once it has a fix). Standard boards simply enter their location manually (map picker on the config page). The working LC76G I²C driver is included ([`src/gps.*`](src/gps.cpp)).

## Hardware

Waveshare **ESP32-S3-Touch-AMOLED-1.75**: ESP32-S3R8 (8 MB PSRAM, 16 MB flash), **CO5300** AMOLED over QSPI, **CST9217** touch, **QMI8658** IMU, **PCF85063** RTC, **AXP2101** PMIC, **ES8311** audio + speaker. All pins are in [`src/config.h`](src/config.h) (verified, no guessing). Buy the board **without the plastic case** if you're printing the [enclosure](docs/MAKERWORLD.md).

**Where to buy**: [Waveshare store](https://www.waveshare.com/esp32-s3-touch-amoled-1.75.htm) (often on backorder), or the **-G** version on Amazon — its GPS is genuinely useful here (automatic home point on a boat or on the move): 🇺🇸 [.com](https://www.amazon.com/dp/B0F7XWWMJW?tag=capsuleradar-20) · 🇪🇸 [.es](https://www.amazon.es/dp/B0F7XWWMJW?tag=capsuleradar-21) · 🇩🇪 [.de](https://www.amazon.de/dp/B0F7XWWMJW?tag=capsulerada03-21) · 🇬🇧 [.co.uk](https://www.amazon.co.uk/dp/B0F7XWWMJW?tag=capsulerada0d-21) · 🇮🇹 [.it](https://www.amazon.it/dp/B0F7XWWMJW?tag=capsulerada08-21) · 🇫🇷 [.fr](https://www.amazon.fr/dp/B0F7XWWMJW?tag=capsulerada0e-21) · 🇯🇵 [.co.jp](https://www.amazon.co.jp/dp/B0F7XWWMJW?tag=capsuleradar-22) · 🇨🇦 [.ca](https://www.amazon.ca/dp/B0F7XWWMJW?tag=capsulerada09-20). Optional battery — 1100 mAh protected LiPo, MX1.25 plug: 🇪🇸 [.es](https://www.amazon.es/dp/B0F1FGZQS5?tag=capsuleradar-21) · 🇺🇸 [.com](https://www.amazon.com/dp/B0F1FGZQS5?tag=capsuleradar-20) · 🇮🇹 [.it](https://www.amazon.it/dp/B0F1FGZQS5?tag=capsulerada08-21) · 🇫🇷 [.fr](https://www.amazon.fr/dp/B0F1FGZQS5?tag=capsulerada0e-21) (DE/UK: that exact pack is not listed — search for a *protected* 3.7 V LiPo, ~1100 mAh, size **102540**, 1.25 mm micro-JST plug) — check plug polarity against the board first. Avoid the "-B" (bundled case) and the unrelated "1.75C". <sub>Amazon links are affiliate links; as an Amazon Associate I earn from qualifying purchases.</sub>

## Build & flash (PlatformIO)

```bash
pio run -e esp32-s3-amoled-175 -t upload     # build + flash over USB-C
pio device monitor -b 115200                  # serial log
```
On first boot, connect your phone to the **`CapsuleMarine-Setup`** WiFi, enter your network and, if you have one, your receiver's address (without it, the radar uses Open Waters). Set your home location at `http://capsule-marine.local/`.

## Flash from your browser (no toolchain)

Makers can flash without installing anything using **ESP Web Tools** (Chrome or Edge on desktop):

1. Open the **[web flasher](https://socquique.github.io/capsule-radar-ais/)** (the project's GitHub Pages site).
2. Plug the board in with a USB-C **data** cable and click **Install**.

The flasher is built and published automatically by GitHub Actions ([`.github/workflows/webflasher.yml`](.github/workflows/webflasher.yml)) on every push to `main` — enable it once in **Settings → Pages → Source = GitHub Actions**. Tagged releases (`git tag v0.1.0 && git push origin v0.1.0`) also attach a ready-to-flash `CapsuleRadarMarine-esp32s3.bin` to a **GitHub Release** via [`release.yml`](.github/workflows/release.yml). Preview the flasher locally:

```bash
./scripts/build_webflasher.sh                      # build + merge into web/flash/
python3 -m http.server -d web/flash 8000           # serve (Web Serial works on localhost)
# open http://localhost:8000
```

## Desktop simulator

The whole UI is portable LVGL and runs on your computer (SDL2) — great for iterating without hardware or an API key:
```bash
pio run -e native -t exec     # opens a 466×466 window (needs SDL2: `brew install sdl2`)
```
Mouse = touch · `T` = theme · `C` = colour mode (status ↔ type) · `R` = range · close the window to quit. It runs with mock vessels near Dénia.

## Tests, and trying it without a receiver

```bash
pio test -e native_test              # unit tests for the receiver feed, no board needed
python3 tools/mock_aiscatcher.py     # a pretend receiver with made-up ships, on port 8119
```
Point the radar at your computer's address to see the made-up ships.

## Configuration

Browse to `http://capsule-marine.local/` (or the device IP) on the same WiFi to set the **home lat/lon**, **range (nm)**, **colour mode**, **theme**, **brightness** and the **ship data source**, or to **reset WiFi**. Saving restarts the device to apply.

## Repo layout

```
src/
  config.h           pins + tunables (Dénia, Spain by default; Open Waters host)
  main.cpp           ais_task, WiFi/NTP, web config + data source, brightness/IMU glue
  display.*          CO5300 (Arduino_GFX) + LVGL bring-up
  radar_view.*       the radar scope, vessels, themes (ship glyph + status/type colour)
  ui.*               views (radar/list/stats) + detail card + HUD
  ship.h             the Ship data model (replaces aircraft.h)
  ais_client.*       the feed: AIS-catcher polling or the Open Waters WebSocket, one vessel table
  feed_catcher.*     AIS-catcher API: request, parsing, merging (portable, unit-tested)
  feed_openwaters.*  Open Waters stream: subscription, parsing, merging (portable, unit-tested)
  touch_cst9217.*    capacitive touch driver
  imu_qmi8658.*      accelerometer (face-down sleep)
  battery.*          AXP2101 battery gauge
  rtc_pcf85063.*     PCF85063 real-time clock
  gps.*              LC76G GNSS (optional -G variant)
  coastline.*        coastline map background
  sim_main.cpp       native SDL simulator (not flashed)
include/lv_conf.h    LVGL config (v8)
web/flash/           browser web-flasher (ESP Web Tools) for makers
scripts/             build_webflasher.sh (merge firmware -> single .bin)
docs/                hardware / data-source / architecture / MakerWorld notes
```

<p align="center">
  <img src="docs/img/build.jpg" width="300" alt="The 3D-printed enclosure: tilt stand + magnetic back">
</p>
<p align="center"><sub>Tilt stand, magnetic snap-on back and a built-in speaker — prints with <b>no AMS</b> in ~2 h (6× magnets + 3× M2×6 screws + printed pins). See <a href="docs/MAKERWORLD.md">docs/MAKERWORLD.md</a>.</sub></p>

## Data & license

**Firmware / code: [MIT](LICENSE)** — fork and build on it freely (keep the notice). AIS data: your own receiver, or **[Open Waters AIS](https://openwaters.io/ais/)** (free for personal use; credited on the Stats screen). Personal/hobby project. The 3D-printed enclosure (tilt stand, magnetic back, built-in speaker) prints with **no AMS** in ~2 h — see [`docs/MAKERWORLD.md`](docs/MAKERWORLD.md) (publishing on MakerWorld soon).
