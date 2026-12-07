# Data source — AIS

Two sources, picked on the config page (`AisConfig.source`). Both fill the same vessel table.
Without a receiver address the radar uses Open Waters, so a new device shows ships (where
there is coverage) with nothing typed in.

| | AIS-catcher on the local network | Open Waters AIS |
|---|---|---|
| Transport | plain HTTP, every 10 s (`AIS_RX_POLL_MS`) | secure WebSocket, push |
| Class B boats | yes | yes |
| Needs | a receiver and AIS-catcher 0.71+ | nothing (no account, no key) |
| Coverage | what your antenna hears | Norway, Finland, volunteer receivers; sparse elsewhere from mid-Dec 2026 |

aisstream.io, the original online source, closes on 31 Dec 2026; source 0 in NVS now means Open Waters.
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

## Open Waters AIS (free WebSocket, no key)
[openwaters.io/ais](https://openwaters.io/ais/), API docs at [openwaters.io/api/ais](https://openwaters.io/api/ais/).
Free for personal use; commercial use needs a paid plan. Checked against the live server on 7 Dec 2026.

- Endpoint: **`wss://ais.openwaters.io/v1/stream`**. Anonymous limits: 2 sockets per address,
  20 messages/s (excess is thinned), 100 square degrees of boxes, 20 connects/min. The largest
  range (40 nm, box half-side 60 nm) is about 5 square degrees.
- The User-Agent must name the app and a contact URL (`AIS_USER_AGENT`). arduinoWebSockets
  always adds its own generic one; ours goes first through `setExtraHeaders()`, and the server
  accepts the pair.
- The server greets with `{"type":"welcome",...}`. We send, right after connecting:
  ```json
  {"type":"subscribe","bbox":[[minLat,minLon,maxLat,maxLon]],"snapshot":true}
  ```
  A new subscribe **replaces** the previous one (home or range changes just send another).
  `snapshot` replays what the server already knows about the box, names included, so the table
  fills at once instead of waiting minutes for each ship's static report.
- Each vessel message:
  ```json
  {"type":"event","mmsi":224137460,"msg_type":"PositionReport","lat":41.1797,"lon":1.9482,
   "source":"udp:...","message":{"Sog":2.4,"Cog":70,"TrueHeading":511,"NavigationalStatus":7,...}}
  ```
  `message` keeps aisstream's field names. Types used: `PositionReport` (1-3),
  `StandardClassBPositionReport` (18), `ExtendedClassBPositionReport` (19), `ShipStaticData` (5),
  `StaticDataReport` (24; part A has the name, part B type and size). The top-level `lat`/`lon`
  is on every event, static ones included. "Not available" values (Sog 102.3, Cog 360,
  heading 511, lat 91, draught 0, ETA day 0) leave the field unknown.
- A refused request: `{"type":"error","error":"bbox not allowed for this key"}`. The status
  then reads "Open Waters refused the request".
- About 750 bytes a message, text frames.
- Over `AIS_MAX_SHIPS` a new vessel takes the place of the farthest one if it is nearer: a
  snapshot arrives in MMSI order, not by distance.
- Parsing and merging are portable (`feed_openwaters.*`), tested by `pio test -e native_test`
  with real frames.

### Terms and credit
- Attribution is required: the Stats view shows "Ship data: Open Waters AIS".
- Each record carries a `source` and `license`; passing records on to others is redistribution,
  with per-source terms. The radar only displays them.

### Coverage (measured)
- 3 Dec: around Dénia every vessel came from AISHub or aisstream; the nearest volunteer
  receiver was ~110 nm away. Details in [research/fuentes-ais-2027.md](research/fuentes-ais-2027.md).
- 7 Dec, 60 s each: Dénia ±15 nm 0 vessels heard; ±60 nm 344 vessels (all named);
  Barcelona ±15 nm 249 vessels; in an earlier minute there, 240 of 583 messages came from one volunteer receiver.
- Open Waters stops serving AISHub by about 15 Dec 2026
  ([aiscast#318](https://github.com/openwatersio/aiscast/issues/318)), and aisstream closes on
  31 Dec. After that, coverage is government feeds (Norway, Finland) and volunteers.

## Fallbacks / alternatives (future)
- **Self-hosted AIS receiver:** RTL-SDR + `rtl_ais`, or a **dAISy HAT/USB**, produces NMEA 0183
  (`!AIVDM`) locally — no internet, no API key, but needs an antenna near the water. Could feed the
  device over TCP/serial. Best coverage for a specific harbour.
- **MarineTraffic / VesselFinder APIs** — mostly **paid**; avoid for a free hobby device.
- **AISHub** — free but requires you to **contribute your own feed** to gain access.
- **Pelyr** — free non-commercial key per user; asked on 3 Dec about coverage after 1 Jan, no answer yet.

## NMEA AIS note (if you go the local-receiver route)
Raw AIS is NMEA `!AIVDM` sentences with a 6-bit ASCII-armoured payload that must be **bit-unpacked**
per message type (1/2/3 position, 5 static, 18/19 class B, 24 static B). A library like
`AIS-catcher` (host) or a small on-device decoder handles this. Both of our sources already
deliver decoded JSON, so the device never sees NMEA.
