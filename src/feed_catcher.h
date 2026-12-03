#pragma once
// Local receiver feed: AIS-catcher's read API (GET /api/v1/vessels, AIS-catcher v0.71+).
// Portable on purpose (no Arduino networking): request building, JSON parsing and the
// table merge all run in the host tests. The HTTP transport lives in ais_client.cpp.
// API reference: https://docs.aiscatcher.org/api/reference/
#include <map>
#include <string>
#include <vector>
#include <ArduinoJson.h>
#include "ship.h"

namespace catcher {

struct Address {
    std::string host;        // IP, DNS name or *.local
    uint16_t    port = 0;
};

// Parse what a person types: "192.168.1.50:8110", "raspberrypi.local", "http://host:8119/".
// No port -> defaultPort. Rejects https, spaces and anything that isn't a plain host.
bool parseAddress(const char *text, uint16_t defaultPort, Address &out);

// Request path for the vessels around home, nearest first.
std::string vesselsPath(double lat, double lon, float radiusNm, int limit, uint32_t maxAgeS);

// Parse a vessel list. Rows that aren't vessels (base stations, aids to navigation, aircraft)
// or have no position are skipped. `complete` = the list holds every vessel that matched.
// Returns false if the body isn't a vessel list.
bool parseVessels(const char *json, size_t len, uint32_t nowMs, std::vector<Ship> &out,
                  bool &complete, ArduinoJson::Allocator *alloc);

// Merge a list into the table. A complete list replaces it; a partial one only updates.
// Over `cap`, the vessels farthest from home go first.
void mergeVessels(std::map<uint32_t, Ship> &ships, const std::vector<Ship> &rows, bool complete,
                  double homeLat, double homeLon, size_t cap);

}  // namespace catcher
