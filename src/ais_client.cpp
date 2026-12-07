// AIS feed client. Two transports, one vessel table:
//  - Open Waters AIS: opens one secure WebSocket, sends the bounding-box subscription on
//    connect, then merges the pushed AIS messages by MMSI (protocol: feed_openwaters.h).
//  - AIS-catcher on the local network: plain HTTP, a vessel list every AIS_RX_POLL_MS. Memory-safe: ArduinoJson parses into PSRAM
// (a persistent WS means one TLS handshake, unlike the aircraft project's repeated
// HTTPS polls — but that one handshake still needs a contiguous internal block, so we
// keep all JSON/parse buffers in PSRAM). See docs/ARCHITECTURE.md.
#include "ais_client.h"
#include "config.h"
#include "feed_openwaters.h"
#include <Arduino.h>
#include <WiFi.h>
#include <WebSocketsClient.h>
#include <HTTPClient.h>
#include <ESPmDNS.h>
#include <ArduinoJson.h>
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <math.h>

// Parse AIS JSON in PSRAM, not internal RAM, so the per-message alloc/free churn never
// fragments the internal heap that mbedTLS needs for the (re)connect TLS handshake.
struct PsramJsonAllocator : ArduinoJson::Allocator {
    void* allocate(size_t n) override { return heap_caps_malloc(n, MALLOC_CAP_SPIRAM); }
    void  deallocate(void* p) override { heap_caps_free(p); }
    void* reallocate(void* p, size_t n) override { return heap_caps_realloc(p, n, MALLOC_CAP_SPIRAM); }
};
static PsramJsonAllocator s_jsonPsram;

static WebSocketsClient s_ws;
static AisClient*       s_self = nullptr;
static SemaphoreHandle_t s_mutex = nullptr;

void AisClient::begin(const AisConfig& cfg, double homeLat, double homeLon, float rangeNm) {
    _cfg = cfg;
    _lat = homeLat; _lon = homeLon; _rangeNm = rangeNm;
    if (!s_mutex) s_mutex = xSemaphoreCreateMutex();
    s_self = this;

    if (_cfg.source == AIS_SRC_CATCHER) {
        if (!catcher::parseAddress(_cfg.rxAddress.c_str(), AIS_RX_PORT_DEFAULT, _rx)) {
            Serial.println("[ais] no receiver address set - feed disabled (enter it in the web config)");
            return;
        }
        _begun = true;
        _state = AIS_FEED_CONNECTING;
        Serial.printf("[ais] polling AIS-catcher at %s:%u\n", _rx.host.c_str(), _rx.port);
        return;
    }

    s_ws.beginSSL(AIS_HOST, AIS_PORT, AIS_PATH);   // WSS. TLS validation: see AIS_TLS_INSECURE note below.
    // Open Waters asks every client to name itself. The library adds its own generic
    // User-Agent after the extra headers; the server goes by the first one (checked 7 Dec 2026).
    s_ws.setExtraHeaders("User-Agent: " AIS_USER_AGENT);
    s_ws.onEvent(AisClient::eventTrampoline);
    s_ws.setReconnectInterval(AIS_RECONNECT_MIN_MS);   // loop() widens it while the feed stays down
    // No enableHeartbeat(): loop() keeps the socket alive itself (see AIS_WS_PING_MS).
    _begun = true;
    _state = AIS_FEED_CONNECTING;
    _downSinceMs = millis();
    Serial.printf("[ais] WSS client started -> wss://%s%s\n", AIS_HOST, AIS_PATH);
}

void AisClient::setHome(double lat, double lon) {
    if (s_mutex) xSemaphoreTake(s_mutex, portMAX_DELAY);
    _lat = lat; _lon = lon;
    if (s_mutex) xSemaphoreGive(s_mutex);
    _areaChanged = true;
}

void AisClient::setRange(float rangeNm) {
    if (s_mutex) xSemaphoreTake(s_mutex, portMAX_DELAY);
    _rangeNm = rangeNm;
    if (s_mutex) xSemaphoreGive(s_mutex);
    _areaChanged = true;
}

void AisClient::area(double& lat, double& lon, float& rangeNm) {
    xSemaphoreTake(s_mutex, portMAX_DELAY);
    lat = _lat; lon = _lon; rangeNm = _rangeNm;
    xSemaphoreGive(s_mutex);
}

void AisClient::loop() {
    if (!_begun) return;
    const uint32_t now = millis();

    if (_cfg.source == AIS_SRC_CATCHER) {
        if (_areaChanged) {
            _areaChanged = false;
            if (_state == AIS_FEED_OK) _nextPollMs = now;       // don't jump the queue while backing off
        }
        if (WiFi.status() == WL_CONNECTED && (int32_t)(now - _nextPollMs) >= 0) pollCatcher();
        return;
    }

    if (WiFi.status() != WL_CONNECTED) {
        _downSinceMs = now;                  // our outage, not theirs: retry at once when WiFi is back
        if (!_connected) return;
    }
    if (_areaChanged && _connected) { _areaChanged = false; sendSubscription(); }

    // The library retries at a fixed interval, so widen it the longer the feed is down:
    // a dead server must not get a TLS handshake every 2 s from every device, for ever.
    const uint32_t down = now - _downSinceMs;
    s_ws.setReconnectInterval(down < 60000UL  ? AIS_RECONNECT_MIN_MS :
                              down < 600000UL ? AIS_RECONNECT_MID_MS : AIS_RECONNECT_MAX_MS);
    if (!_connected && _state == AIS_FEED_CONNECTING && down > 60000UL) _state = AIS_FEED_UNREACHABLE;
    // One call handles at most one frame. The snapshot after a subscribe is hundreds of frames,
    // so drain several per pass; with nothing waiting each call returns at once.
    for (int i = 0; i < AIS_WS_LOOPS_PER_TICK; ++i) s_ws.loop();

    if (_connected) {
        const uint32_t t = millis();         // not `now`: the frames just handled may be newer
        if ((int32_t)(t - _lastPingMs) >= (int32_t)AIS_WS_PING_MS) { s_ws.sendPing(); _lastPingMs = t; }
        if ((int32_t)(t - _lastRxMs) > (int32_t)AIS_WS_SILENT_MS) {
            Serial.println("[ais] nothing received for 90 s (not even a pong) -> reconnecting");
            forceReconnect();
        }
    }
}

bool AisClient::fresh() const {
    if (!_connected || _lastMsgMs == 0) return false;
    return millis() - _lastMsgMs < (_cfg.source == AIS_SRC_CATCHER ? 3UL * AIS_RX_POLL_MS : 30000UL);
}

const char* AisClient::stateText() const {
    const bool rx = (_cfg.source == AIS_SRC_CATCHER);
    switch (_state) {
        case AIS_FEED_NOT_SET:     return "no receiver set";
        case AIS_FEED_CONNECTING:  return "connecting";
        case AIS_FEED_OK:          return "ok";
        case AIS_FEED_UNREACHABLE: return rx ? "receiver not found" : "Open Waters not reachable";
        case AIS_FEED_BAD_KEY:     return "receiver refused the key";
        case AIS_FEED_LIMITED:     return "too many requests, waiting";
        default:                   return rx ? "not an AIS-catcher API" : "Open Waters refused the request";
    }
}

// ------------------------------ AIS-catcher polling ------------------------------

// Collects a response body in PSRAM; HTTPClient::writeToStream undoes chunked encoding for us.
class PsramSink : public Stream {
public:
    void   reset() { _len = 0; }
    char  *data() const { return _buf; }
    size_t size() const { return _len; }
    size_t write(uint8_t c) override { return write(&c, 1); }
    size_t write(const uint8_t *p, size_t n) override {
        if (_len + n > AIS_RX_MAX_BODY) return 0;              // refuse: HTTPClient reports an error
        if (_len + n > _cap) {
            size_t cap = _cap ? _cap : 32768;
            while (cap < _len + n) cap *= 2;
            char *b = (char *)heap_caps_realloc(_buf, cap, MALLOC_CAP_SPIRAM);
            if (!b) return 0;
            _buf = b; _cap = cap;
        }
        memcpy(_buf + _len, p, n);
        _len += n;
        return n;
    }
    int available() override { return 0; }
    int read() override { return -1; }
    int peek() override { return -1; }
private:
    char  *_buf = nullptr;
    size_t _len = 0, _cap = 0;
};

void AisClient::pollCatcher() {
    static PsramSink body;
    body.reset();

    double lat, lon; float rangeNm;
    area(lat, lon, rangeNm);

    int code = 0;
    uint32_t retryAfterS = 0;
    bool bodyOk = false;

    // lwIP doesn't resolve *.local names, so ask mDNS for those.
    String host = _rx.host.c_str();
    if (host.endsWith(".local")) {
        const IPAddress ip = MDNS.queryHost(host.substring(0, host.length() - 6), 2000);
        host = ((uint32_t)ip != 0) ? ip.toString() : String();
    }
    if (host.length()) {
        WiFiClient net;
        HTTPClient http;
        http.setConnectTimeout(3000);
        http.setTimeout(5000);
        http.setUserAgent(AIS_USER_AGENT);
        const std::string path = catcher::vesselsPath(lat, lon, rangeNm * AIS_BOX_MARGIN,
                                                      AIS_MAX_SHIPS, SHIP_STALE_MS / 1000);
        if (http.begin(net, host, _rx.port, path.c_str())) {
            static const char *HDRS[] = {"Retry-After"};
            http.collectHeaders(HDRS, 1);
            if (_cfg.rxKey.length()) http.addHeader("Authorization", "Bearer " + _cfg.rxKey);
            code = http.GET();
            if (code == HTTP_CODE_OK) bodyOk = http.writeToStream(&body) >= 0;
            else if (code == 429) retryAfterS = (uint32_t)http.header("Retry-After").toInt();
            http.end();
        }
    }

    const uint32_t now = millis();
    int state;
    std::vector<Ship> rows;
    bool complete = false;
    if (code <= 0)                         state = AIS_FEED_UNREACHABLE;
    else if (code == 401 || code == 403)   state = AIS_FEED_BAD_KEY;
    else if (code == 429)                  state = AIS_FEED_LIMITED;
    else if (bodyOk && catcher::parseVessels(body.data(), body.size(), now, rows, complete, &s_jsonPsram))
                                           state = AIS_FEED_OK;
    else                                   state = AIS_FEED_BAD_REPLY;

    if (state == AIS_FEED_OK) {
        xSemaphoreTake(s_mutex, portMAX_DELAY);
        catcher::mergeVessels(_ships, rows, complete, lat, lon, AIS_MAX_SHIPS);
        xSemaphoreGive(s_mutex);
        _lastMsgMs = now;
        _pollFails = 0;
        _nextPollMs = now + AIS_RX_POLL_MS;
    } else {
        uint32_t wait = (uint32_t)AIS_RX_POLL_MS << (_pollFails < 3 ? _pollFails : 3);   // 10, 20, 40, 60 s
        if (wait > AIS_RX_POLL_MAX_MS) wait = AIS_RX_POLL_MAX_MS;
        if (host.length() == 0 && _pollFails == 0) wait = 2000;   // mDNS may still be starting up
        if (state == AIS_FEED_LIMITED) {
            if (retryAfterS == 0)    retryAfterS = 300;
            if (retryAfterS > 3600)  retryAfterS = 3600;
            wait = retryAfterS * 1000UL;
        }
        _pollFails++;
        _nextPollMs = now + wait;
    }
    if (state != _state)
        Serial.printf("[ais] receiver: HTTP %d, %u bytes, %u vessels\n", code, (unsigned)body.size(), (unsigned)rows.size());
    _state = state;
    _connected = (state == AIS_FEED_OK);
}

// ------------------------------ Open Waters WebSocket ------------------------------

// Drop and reopen the secure WebSocket. Used by the stale-feed watchdog: a socket can
// stay "connected" yet stream nothing (seen with aisstream during outages) — a fresh
// connection re-sends the subscription, and its snapshot refills the table.
void AisClient::forceReconnect() {
    if (!_begun || _cfg.source != AIS_SRC_OPENWATERS) return;
    Serial.println("[ais] forcing WSS reconnect (stale feed)");
    _connected = false;
    s_ws.disconnect();
    s_ws.beginSSL(AIS_HOST, AIS_PORT, AIS_PATH);   // re-initiate; CONNECTED -> re-subscribe
    _lastConnectMs = millis();                      // reset the staleness clock
    _lastRxMs = _lastConnectMs;
}

// Send the bounding-box subscription; it replaces any earlier one on this socket.
void AisClient::sendSubscription() {
    double lat, lon; float rangeNm;
    area(lat, lon, rangeNm);
    const std::string msg = openwaters::subscribeMsg(lat, lon, rangeNm * AIS_BOX_MARGIN);
    s_ws.sendTXT(msg.c_str());
    Serial.printf("[ais] subscribed: %s\n", msg.c_str());
}

void AisClient::eventTrampoline(int type, uint8_t* payload, size_t length) {
    if (s_self) s_self->onEvent(type, payload, length);
}

void AisClient::onEvent(int type, uint8_t* payload, size_t length) {
    switch ((WStype_t)type) {
        case WStype_CONNECTED:
            _connected = true;
            _lastConnectMs = _lastRxMs = _lastPingMs = millis();
            Serial.println("[ais] WebSocket connected");
            sendSubscription();
            break;
        case WStype_DISCONNECTED:
            if (_state == AIS_FEED_OK) _state = AIS_FEED_CONNECTING;
            _connected = false;
            Serial.println("[ais] WebSocket disconnected — will reconnect");
            break;
        case WStype_TEXT:
        case WStype_BIN:                 // aisstream sent BINARY frames; Open Waters sends TEXT
            _lastRxMs = millis();
            ingest((const char*)payload, length);
            break;
        case WStype_PONG:
            _lastRxMs = millis();
            break;
        case WStype_ERROR:
            Serial.println("[ais] WebSocket error");
            break;
        default:
            break;   // BIN / PING / PONG / fragments: ignore
    }
}

// Parse one frame and merge a vessel message into the table by MMSI.
void AisClient::ingest(const char* json, size_t len) {
    JsonDocument doc(&s_jsonPsram);
    switch (openwaters::parse(json, len, doc)) {
        case openwaters::FRAME_EVENT:
            break;
        case openwaters::FRAME_ERROR:
            Serial.printf("[ais] Open Waters refused: %s\n", openwaters::errorText(doc));
            _state = AIS_FEED_BAD_REPLY;
            return;
        case openwaters::FRAME_BAD: {
            static int e = 0; if (e++ < 5) Serial.println("[ais] frame is not JSON");   // rate-limited
            return;
        }
        default:
            return;                       // welcome and anything else we don't use
    }
    const uint32_t now = millis();
    if (xSemaphoreTake(s_mutex, pdMS_TO_TICKS(50)) != pdTRUE) return;
    // AIS_MAX_SHIPS protects RAM in a busy box; over it, the nearest vessels are kept.
    openwaters::merge(_ships, doc, _lat, _lon, AIS_MAX_SHIPS, now);
    _lastMsgMs = now;
    _downSinceMs = now;
    _state = AIS_FEED_OK;
    xSemaphoreGive(s_mutex);
}

void AisClient::snapshot(std::vector<Ship>& out) {
    out.clear();
    if (!s_mutex) return;
    const uint32_t now = millis();
    if (xSemaphoreTake(s_mutex, pdMS_TO_TICKS(50)) != pdTRUE) return;
    out.reserve(_ships.size());
    for (auto it = _ships.begin(); it != _ships.end(); ) {
        if (now - it->second.lastSeenMs > (uint32_t)SHIP_STALE_MS) {
            it = _ships.erase(it);                 // expire vessels gone quiet
        } else {
            if (it->second.lat != 0.0 || it->second.lon != 0.0) out.push_back(it->second);
            ++it;
        }
    }
    xSemaphoreGive(s_mutex);
}

size_t AisClient::trackedCount() {
    if (!s_mutex) return 0;
    size_t n = 0;
    if (xSemaphoreTake(s_mutex, pdMS_TO_TICKS(50)) != pdTRUE) return 0;
    n = _ships.size();
    xSemaphoreGive(s_mutex);
    return n;
}

// --- TLS note ------------------------------------------------------------------
// AIS_TLS_INSECURE=1 (default) accepts the server's cert without pinning — fine for a
// hobby device. arduinoWebSockets' beginSSL() on ESP32 connects without CA validation
// unless beginSslWithCA() is used; to pin a root CA, switch to beginSslWithCA() here.
