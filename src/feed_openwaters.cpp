#include "feed_openwaters.h"
#include "geo.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

namespace openwaters {

std::string subscribeMsg(double lat, double lon, float halfNm) {
    const double dLat = halfNm / 60.0;                          // 1 deg of latitude ~= 60 nm
    const double cosL = cos(lat * M_PI / 180.0);
    const double dLon = halfNm / (60.0 * (cosL > 0.01 ? cosL : 0.01));
    auto clamp = [](double v, double lim) { return v < -lim ? -lim : (v > lim ? lim : v); };
    char b[200];
    snprintf(b, sizeof(b),
             "{\"type\":\"subscribe\",\"bbox\":[[%.5f,%.5f,%.5f,%.5f]],\"snapshot\":true}",
             clamp(lat - dLat, 90), clamp(lon - dLon, 180), clamp(lat + dLat, 90), clamp(lon + dLon, 180));
    return b;
}

Kind parse(const char *json, size_t len, JsonDocument &doc) {
    if (!json || deserializeJson(doc, json, len)) return FRAME_BAD;
    const char *t = doc["type"] | "";
    if (strcmp(t, "event") == 0)   return FRAME_EVENT;
    if (strcmp(t, "welcome") == 0) return FRAME_WELCOME;
    if (strcmp(t, "error") == 0 || doc["error"].is<const char *>()) return FRAME_ERROR;
    return FRAME_OTHER;
}

uint32_t mmsiOf(const JsonDocument &doc) {
    return doc["mmsi"] | doc["message"]["UserID"] | 0u;
}

const char *errorText(const JsonDocument &doc) {
    return doc["error"] | "";
}

// AIS text is padded with spaces and '@'. Empty after trimming = not set.
static bool setText(String &dst, const char *src) {
    if (!src) return false;
    size_t n = strlen(src);
    while (n && (src[n - 1] == ' ' || src[n - 1] == '@')) n--;
    if (n == 0) return false;
    dst = std::string(src, n).c_str();
    return true;
}

static void setDimension(JsonObjectConst dim, Ship &sh) {
    if (dim.isNull()) return;
    const int len = (dim["A"] | 0) + (dim["B"] | 0);
    const int beam = (dim["C"] | 0) + (dim["D"] | 0);
    if (len > 0)  sh.lengthM = (uint16_t)len;
    if (beam > 0) sh.beamM = (uint16_t)beam;
}

static void setType(int type, Ship &sh) {
    if (type > 0 && type < 100) sh.type = (uint16_t)type;
}

// Course, speed and heading, shared by the class A and class B position reports.
static void setMotion(JsonObjectConst m, Ship &sh) {
    if (m["Sog"].is<float>()) {
        const float v = m["Sog"];
        sh.sogKt = (v >= 0 && v < 102.25f) ? v : NAN;           // 102.3 = not available
    }
    if (m["Cog"].is<float>()) {
        const float v = m["Cog"];
        sh.cogDeg = (v >= 0 && v < 360.0f) ? v : NAN;           // 360 = not available
    }
    if (m["TrueHeading"].is<float>()) {
        const float v = m["TrueHeading"];
        sh.headingDeg = (v >= 0 && v < 360.0f) ? v : NAN;       // 511 = not available
    }
}

void apply(const JsonDocument &doc, Ship &sh, uint32_t nowMs) {
    sh.lastSeenMs = nowMs;
    const uint32_t mmsi = mmsiOf(doc);
    if (mmsi) sh.mmsi = mmsi;

    // Every event carries the vessel's position at the top, static messages included.
    if (doc["lat"].is<double>() && doc["lon"].is<double>()) {
        const double lat = doc["lat"], lon = doc["lon"];
        if (fabs(lat) <= 90.0 && fabs(lon) <= 180.0 && (lat != 0.0 || lon != 0.0)) {
            sh.lat = lat;
            sh.lon = lon;
        }
    }

    const char *t = doc["msg_type"] | "";
    JsonObjectConst m = doc["message"];
    if (m.isNull()) return;

    if (strcmp(t, "PositionReport") == 0) {                       // class A, messages 1-3
        setMotion(m, sh);
        if (m["NavigationalStatus"].is<int>()) sh.navStatus = (uint8_t)(m["NavigationalStatus"].as<int>() & 0x0F);
    } else if (strcmp(t, "StandardClassBPositionReport") == 0) {  // class B, message 18
        setMotion(m, sh);
    } else if (strcmp(t, "ExtendedClassBPositionReport") == 0) {  // class B, message 19
        setMotion(m, sh);
        setText(sh.name, m["Name"] | (const char *)nullptr);
        setType(m["Type"] | 0, sh);
        setDimension(m["Dimension"], sh);
    } else if (strcmp(t, "ShipStaticData") == 0) {                // class A, message 5
        setText(sh.name, m["Name"] | (const char *)nullptr);
        setText(sh.dest, m["Destination"] | (const char *)nullptr);
        setType(m["Type"] | 0, sh);
        setDimension(m["Dimension"], sh);
        const float d = m["MaximumStaticDraught"] | 0.0f;
        if (d > 0) sh.draughtM = d;
        JsonObjectConst eta = m["Eta"];
        if (!eta.isNull() && (eta["Day"] | 0) > 0) {
            sh.etaDay  = (uint8_t)(eta["Day"] | 0);
            sh.etaHour = (uint8_t)(eta["Hour"] | 24);
            sh.etaMin  = (uint8_t)(eta["Minute"] | 60);
        }
    } else if (strcmp(t, "StaticDataReport") == 0) {              // class B, message 24 (A: name, B: the rest)
        JsonObjectConst a = m["ReportA"], b = m["ReportB"];
        if (a["Valid"] | false) setText(sh.name, a["Name"] | (const char *)nullptr);
        if (b["Valid"] | false) {
            setType(b["ShipType"] | 0, sh);
            setDimension(b["Dimension"], sh);
        }
    }
}

static double distanceKm(const Ship &s, double homeLat, double homeLon) {
    if (s.lat == 0.0 && s.lon == 0.0) return 1e9;              // no position yet: first to go
    return geo::haversineKm(homeLat, homeLon, s.lat, s.lon);
}

bool merge(std::map<uint32_t, Ship> &ships, const JsonDocument &doc, double homeLat, double homeLon,
           size_t cap, uint32_t nowMs) {
    const uint32_t mmsi = mmsiOf(doc);
    if (mmsi == 0) return false;
    auto it = ships.find(mmsi);
    if (it != ships.end()) { apply(doc, it->second, nowMs); return true; }

    Ship s;
    s.mmsi = mmsi;
    apply(doc, s, nowMs);
    if (ships.size() >= cap) {
        auto far = ships.end();
        double farKm = -1;
        for (auto e = ships.begin(); e != ships.end(); ++e) {
            const double d = distanceKm(e->second, homeLat, homeLon);
            if (d > farKm) { farKm = d; far = e; }
        }
        if (far == ships.end() || distanceKm(s, homeLat, homeLon) >= farKm) return false;
        ships.erase(far);
    }
    ships.emplace(mmsi, s);
    return true;
}

}  // namespace openwaters
