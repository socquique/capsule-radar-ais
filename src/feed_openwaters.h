#pragma once
// Open Waters AIS feed (https://openwaters.io/ais/): one secure WebSocket,
// wss://ais.openwaters.io/v1/stream, no account or key needed for a small area.
// Portable on purpose (no Arduino networking): building the subscription and turning a
// frame into vessel fields both run in the host tests. The socket lives in ais_client.cpp.
//
// Protocol, as checked against the live server on 7 Dec 2026:
//  - the server says {"type":"welcome",...} first; we send
//    {"type":"subscribe","bbox":[[minLat,minLon,maxLat,maxLon]],"snapshot":true}.
//    A new subscribe replaces the previous one; "snapshot" replays what is known already.
//  - each vessel message is {"type":"event","mmsi":..,"msg_type":..,"lat":..,"lon":..,
//    "message":{...}}, where "message" uses the same field names aisstream did.
//  - a refused request is {"type":"error","error":"..."} (e.g. a box over the 100 square
//    degree anonymous limit: "bbox not allowed for this key").
// Data credit required: "Open Waters AIS" (shown on the Stats view).
#include <map>
#include <string>
#include <ArduinoJson.h>
#include "ship.h"

namespace openwaters {

enum Kind {
    FRAME_EVENT,      // a vessel message: apply() it
    FRAME_WELCOME,    // greeting after connect
    FRAME_ERROR,      // the server refused something; see errorText()
    FRAME_OTHER,      // valid JSON we don't use
    FRAME_BAD,        // not JSON
};

// Subscription for a square box of half-side halfNm around home, as one JSON text frame.
std::string subscribeMsg(double lat, double lon, float halfNm);

// Parse one frame into `doc` and say what it is.
Kind parse(const char *json, size_t len, JsonDocument &doc);

// For FRAME_EVENT: the vessel's MMSI (0 if missing).
uint32_t mmsiOf(const JsonDocument &doc);

// For FRAME_ERROR: the server's message ("" if none).
const char *errorText(const JsonDocument &doc);

// Merge one vessel message into `sh` (position, motion, name, type, size, destination, ETA).
// Fields the message doesn't carry, or marks "not available", are left as they were.
void apply(const JsonDocument &doc, Ship &sh, uint32_t nowMs);

// Apply a FRAME_EVENT to the table. A vessel we don't have yet is added while there is room;
// when the table holds `cap`, it takes the place of the vessel farthest from home, if it is
// nearer than that one (a snapshot of a busy box arrives in MMSI order, not by distance).
// Returns false if the message was dropped.
bool merge(std::map<uint32_t, Ship> &ships, const JsonDocument &doc, double homeLat, double homeLon,
           size_t cap, uint32_t nowMs);

}  // namespace openwaters
