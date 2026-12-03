#include "feed_catcher.h"
#include "geo.h"
#include <algorithm>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace catcher {

bool parseAddress(const char *text, uint16_t defaultPort, Address &out) {
    if (!text) return false;
    std::string s(text);
    const size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return false;
    s = s.substr(a, s.find_last_not_of(" \t\r\n") - a + 1);
    if (s.compare(0, 7, "http://") == 0) s.erase(0, 7);
    s = s.substr(0, s.find('/'));

    uint16_t port = defaultPort;
    const size_t colon = s.find(':');
    if (colon != std::string::npos) {
        const std::string p = s.substr(colon + 1);
        if (p.empty() || p.size() > 5 || p.find_first_not_of("0123456789") != std::string::npos) return false;
        const long v = strtol(p.c_str(), nullptr, 10);
        if (v < 1 || v > 65535) return false;
        port = (uint16_t)v;
        s.resize(colon);
    }
    if (s.empty() || s.size() > 63) return false;
    for (char c : s)
        if (!isalnum((unsigned char)c) && c != '.' && c != '-' && c != '_') return false;
    out.host = s;
    out.port = port;
    return true;
}

std::string vesselsPath(double lat, double lon, float radiusNm, int limit, uint32_t maxAgeS) {
    char b[160];
    snprintf(b, sizeof(b), "/api/v1/vessels?near=%.5f,%.5f&radius_nm=%.1f&sort=distance&limit=%d&max_age_s=%u",
             lat, lon, (double)radiusNm, limit, (unsigned)maxAgeS);
    return b;
}

static uint8_t navStatusCode(const char *s) {
    static const struct { const char *name; uint8_t code; } T[] = {
        {"under_way_engine", 0}, {"at_anchor", 1}, {"not_under_command", 2},
        {"restricted_manoeuvrability", 3}, {"constrained_by_draught", 4}, {"moored", 5},
        {"aground", 6}, {"fishing", 7}, {"under_way_sailing", 8}, {"reserved_hsc", 9},
        {"reserved_wig", 10}, {"towing_astern", 11}, {"pushing_ahead", 12}, {"reserved", 13},
        {"ais_sart_active", 14},
    };
    if (s) for (const auto &e : T) if (strcmp(s, e.name) == 0) return e.code;
    return NAV_UNDEFINED;
}

static bool isVessel(const char *mmsiType, const char *cls) {
    static const char *const NOT_VESSEL[] = {"base_station", "aton", "sar_aircraft", "plane", "helicopter"};
    for (const char *n : NOT_VESSEL)
        if ((mmsiType && strcmp(mmsiType, n) == 0) || (cls && strcmp(cls, n) == 0)) return false;
    return true;
}

bool parseVessels(const char *json, size_t len, uint32_t nowMs, std::vector<Ship> &out,
                  bool &complete, ArduinoJson::Allocator *alloc) {
    out.clear();
    complete = false;

    // Keep only the fields we use: a full row is well over 1 KB of JSON.
    JsonDocument filter(alloc);
    JsonObject f = filter["data"][0].to<JsonObject>();
    for (const char *k : {"mmsi", "name", "destination", "class", "ship_type", "mmsi_type", "lat", "lon",
                          "speed_kn", "course_deg", "heading_deg", "nav_status", "to_bow_m", "to_stern_m",
                          "to_port_m", "to_starboard_m", "length_m", "draught_m", "eta", "age_s"})
        f[k] = true;
    filter["meta"]["complete"] = true;
    filter["meta"]["next"] = true;

    JsonDocument doc(alloc);
    if (deserializeJson(doc, json, len, DeserializationOption::Filter(filter))) return false;
    if (!doc["data"].is<JsonArrayConst>()) return false;

    const JsonObjectConst meta = doc["meta"];
    complete = meta["complete"].is<bool>() ? meta["complete"].as<bool>() : meta["next"].isNull();

    for (JsonObjectConst v : doc["data"].as<JsonArrayConst>()) {
        const uint32_t mmsi = v["mmsi"] | 0u;
        if (mmsi == 0 || !v["lat"].is<double>() || !v["lon"].is<double>()) continue;
        const char *mtype = v["mmsi_type"] | (const char *)nullptr;
        if (!isVessel(mtype, v["class"] | (const char *)nullptr)) continue;

        Ship s;
        s.mmsi = mmsi;
        s.lat = v["lat"];
        s.lon = v["lon"];
        s.name = v["name"] | "";
        s.dest = v["destination"] | "";
        s.sogKt = v["speed_kn"] | NAN;
        s.cogDeg = v["course_deg"] | NAN;
        s.headingDeg = v["heading_deg"] | NAN;
        s.navStatus = navStatusCode(v["nav_status"] | (const char *)nullptr);
        if (mtype && strcmp(mtype, "sart_epirb") == 0) s.navStatus = NAV_AIS_SART;   // distress beacon
        s.type = (uint16_t)(v["ship_type"] | 0);
        s.lengthM = (uint16_t)((v["to_bow_m"] | 0) + (v["to_stern_m"] | 0));
        if (s.lengthM == 0) s.lengthM = (uint16_t)(v["length_m"] | 0);   // short rows carry only this
        s.beamM = (uint16_t)((v["to_port_m"] | 0) + (v["to_starboard_m"] | 0));
        s.draughtM = v["draught_m"] | NAN;
        s.etaDay  = (uint8_t)(v["eta"]["day"] | 0);
        s.etaHour = (uint8_t)(v["eta"]["hour"] | 24);
        s.etaMin  = (uint8_t)(v["eta"]["minute"] | 60);
        s.lastSeenMs = nowMs - (v["age_s"] | 0u) * 1000u;   // wraps safely, like millis() itself
        out.push_back(s);
    }
    return true;
}

void mergeVessels(std::map<uint32_t, Ship> &ships, const std::vector<Ship> &rows, bool complete,
                  double homeLat, double homeLon, size_t cap) {
    if (complete) ships.clear();
    for (const Ship &s : rows) ships[s.mmsi] = s;
    if (ships.size() <= cap) return;

    std::vector<std::pair<double, uint32_t>> byDist;
    byDist.reserve(ships.size());
    for (const auto &e : ships)
        byDist.push_back({geo::haversineKm(homeLat, homeLon, e.second.lat, e.second.lon), e.first});
    std::sort(byDist.begin(), byDist.end());
    for (size_t i = cap; i < byDist.size(); ++i) ships.erase(byDist[i].second);
}

}  // namespace catcher
