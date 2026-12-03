# Data source — AIS

Two sources, picked on the config page (`AisConfig.source`). Both fill the same vessel table.

| | AIS-catcher on the local network | aisstream.io |
|---|---|---|
| Transport | plain HTTP, every 10 s (`AIS_RX_POLL_MS`) | secure WebSocket, push |
| Class B boats | yes | not requested |
| Needs | a receiver and AIS-catcher 0.71+ | an API key; no new ones, **closes 31 Dec 2026** |

Research on online replacements: [research/fuentes-ais-2027.md](research/fuentes-ais-2027.md) (Spanish).

## AIS-catcher (local receiver)
`GET http://<host>:<port>/api/v1/vessels?near=<lat>,<lon>&radius_nm=<r>&sort=distance&limit=100&max_age_s=720`,
with `Authorization: Bearer <key>` if the server asks for one.
[API reference](https://docs.aiscatcher.org/api/reference/).

- Default port 8119 (the "Main" server of a standard install). The API is off by default, and the server
  answers only its own computer until it is opened to the network.
- `meta.complete` = true: the list replaces the table. Otherwise it only updates it, and over the cap
  the farthest vessels go first.
- Base stations, aids to navigation and aircraft are skipped. `last seen` comes from `age_s`.
- Errors back off (10 s up to 60 s); a 429 waits for `Retry-After`. The config page and the Stats view say why
  there are no ships.
- `*.local` names are resolved over mDNS; lwIP doesn't do it by itself.
- Parsing and merging are portable (`feed_catcher.*`), tested by `pio test -e native_test`.
  `tools/mock_aiscatcher.py` stands in for a receiver.

## aisstream.io (free WebSocket, until 31 December 2026)
- Sign-ups and new API keys are closed.
- Endpoint: **`wss://stream.aisstream.io/v0/stream`** (secure WebSocket — needs `WiFiClientSecure`).
- You **open one persistent WebSocket**, send a **subscription** JSON as the first message, then the
  server **pushes** AIS messages as they arrive. No polling.

### Subscription message (send once, right after connect)
```json
{
  "APIKey": "<YOUR_KEY>",
  "BoundingBoxes": [ [ [latMin, lonMin], [latMax, lonMax] ] ],
  "FilterMessageTypes": ["PositionReport", "ShipStaticData"]
}
```
- `BoundingBoxes` is a list of boxes; each box is `[[south-west lat,lon],[north-east lat,lon]]`.
  Build it from the home position ± a delta (≈ range in nm → degrees: 1° lat ≈ 60 nm;
  1° lon ≈ 60·cos(lat) nm). Re-send the subscription if the user changes home/range.
- You can also filter by MMSI (`FiltersShipMMSI`) — not needed for an area radar.
- ⚠️ If the subscription is malformed or the key is bad, the server sends an **error message**
  then closes — log it. Reconnect with backoff on any close.

### Incoming message shape
Every message has a `MessageType`, a `MetaData` block, and a typed `Message` payload:
```json
{
  "MessageType": "PositionReport",
  "MetaData": { "MMSI": 211234560, "ShipName": "EXAMPLE NAME   ",
                "latitude": 38.81, "longitude": 0.12, "time_utc": "2026-06-22 ..." },
  "Message": { "PositionReport": {
       "UserID": 211234560, "Latitude": 38.81, "Longitude": 0.12,
       "Cog": 187.4, "Sog": 6.2, "TrueHeading": 186, "NavigationalStatus": 0,
       "RateOfTurn": 0 } }
}
```
Use **`MetaData.MMSI`** as the key (also in `Message.*.UserID`). `MetaData.latitude/longitude` and
`time_utc` are convenient (present on every message).

### Fields we use
**PositionReport** (the live track):
- `Latitude`, `Longitude` — position (project with `geo.*`).
- `Cog` — course over ground (deg) → **glyph rotation**.
- `Sog` — speed over ground (**knots**).
- `TrueHeading` — heading (deg, 511 = not available; fall back to Cog).
- `NavigationalStatus` — 0 under way using engine · 1 at anchor · 5 moored · 7 fishing · 8 under way
  sailing · 15 undefined (full table in the AIS spec) → **colour / icon**.
- `RateOfTurn` — optional.

**ShipStaticData** (slower-changing identity — merge by MMSI):
- `Name` (also `MetaData.ShipName`) — vessel name. Trim trailing spaces / `@`.
- `Type` — ship type code (e.g. 70-79 cargo, 80-89 tanker, 60-69 passenger, 30 fishing, 36 sailing,
  37 pleasure craft, 50 pilot, 52 tug...). Map ranges → category + colour.
- `Destination`, `Dimension` (A/B/C/D → length/beam), `MaximumStaticDraught`, `CallSign`, `ImoNumber`.

### Merge & expire
- Keep a `std::map<uint32_t, Ship>` (or vector) keyed by MMSI. PositionReport updates pose;
  ShipStaticData fills in name/type/destination. Stamp `lastSeen` on every message.
- **Expire** vessels not seen in ~**10–15 min** (ships report less often than planes — moving vessels
  every 2-10 s, anchored every 3 min). Don't drop too aggressively.
- Cap the list (e.g. 100) to protect RAM in busy harbours, like the ADS-B `ADSB_MAX_AIRCRAFT` cap.

### Coverage & etiquette
- aisstream aggregates **terrestrial** receivers → great near coasts, ports, busy straits and
  navigable rivers; sparse/none in open ocean. Set the default home somewhere coastal for the demo.
- Free tier / **non-commercial** — exactly this project. Be polite, identify honestly, reconnect with
  backoff (don't hammer on errors). Read aisstream's terms before publishing.

## Fallbacks / alternatives (future)
- **Self-hosted AIS receiver:** RTL-SDR + `rtl_ais`, or a **dAISy HAT/USB**, produces NMEA 0183
  (`!AIVDM`) locally — no internet, no API key, but needs an antenna near the water. Could feed the
  device over TCP/serial. Best coverage for a specific harbour.
- **MarineTraffic / VesselFinder APIs** — mostly **paid**; avoid for a free hobby device.
- **AISHub** — free but requires you to **contribute your own feed** to gain access.

## NMEA AIS note (if you go the local-receiver route)
Raw AIS is NMEA `!AIVDM` sentences with a 6-bit ASCII-armoured payload that must be **bit-unpacked**
per message type (1/2/3 position, 5 static, 18/19 class B, 24 static B). A library like
`AIS-catcher` (host) or a small on-device decoder handles this. The **aisstream JSON path avoids all
of this** — prefer it for v1.
