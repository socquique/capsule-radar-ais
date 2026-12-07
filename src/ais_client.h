#pragma once
// AIS feed client: keeps the mutex-guarded vessel table, filled from one of two sources.
//   AIS_SRC_OPENWATERS - Open Waters AIS, ONE persistent secure WebSocket, no key needed
//   AIS_SRC_CATCHER - an AIS-catcher receiver on the local network, polled over HTTP
// See docs/DATA_SOURCE.md.
//
// Lives on core 0 (ais_task). loop() must be called frequently. The render loop on
// core 1 reads vessels via snapshot() (copies the table under the mutex). setHome() and
// setRange() may be called from core 1: they only leave a note for loop() to act on.
#include <vector>
#include <map>
#include "ship.h"
#include "feed_catcher.h"

// 0 was aisstream.io (closes 31 Dec 2026); devices that saved it now get Open Waters.
enum AisSource { AIS_SRC_OPENWATERS = 0, AIS_SRC_CATCHER = 1 };

enum AisFeedState {
    AIS_FEED_NOT_SET = 0,     // no receiver address yet
    AIS_FEED_CONNECTING,
    AIS_FEED_OK,
    AIS_FEED_UNREACHABLE,
    AIS_FEED_BAD_KEY,
    AIS_FEED_LIMITED,         // told to slow down (HTTP 429)
    AIS_FEED_BAD_REPLY,       // answered, but not with vessels (or refused the request)
};

struct AisConfig {
    int    source = AIS_SRC_OPENWATERS;
    String rxAddress;         // AIS-catcher "host[:port]"
    String rxKey;             // AIS-catcher key (optional)
};

class AisClient {
public:
    void begin(const AisConfig& cfg, double homeLat, double homeLon, float rangeNm);

    void setHome(double lat, double lon);
    void setRange(float rangeNm);

    // Pump the feed. Call often from ais_task (core 0); a poll may block it for a few seconds.
    void loop();

    // Copy the current (non-stale) vessels into `out` under the mutex. Safe to call
    // from the render loop (core 1). Expires vessels not seen in SHIP_STALE_MS.
    void snapshot(std::vector<Ship>& out);

    int      source() const { return _cfg.source; }
    bool     configured() const { return _begun; }       // has what it needs to connect
    bool     connected() const { return _connected; }    // socket up / last poll answered
    bool     fresh() const;                              // data arrived recently
    const char* stateText() const;                       // short ASCII line for the UI and web page
    uint32_t lastMsgMs() const { return _lastMsgMs; }    // 0 until the first message
    // Most recent sign of life (last message, or last connect) — for stale-feed self-heal.
    uint32_t lastActivityMs() const { return _lastMsgMs > _lastConnectMs ? _lastMsgMs : _lastConnectMs; }
    void     forceReconnect();                           // drop + reopen the WSS (re-subscribes)
    size_t   trackedCount();                             // vessels currently in the table

private:
    void sendSubscription();
    void onEvent(int type, uint8_t* payload, size_t length);   // WStype_t as int
    void ingest(const char* json, size_t len);                 // parse one Open Waters frame
    static void eventTrampoline(int type, uint8_t* payload, size_t length);
    void pollCatcher();
    void area(double& lat, double& lon, float& rangeNm);        // consistent copy

    AisConfig _cfg;
    catcher::Address _rx;
    double   _lat = 0, _lon = 0;
    float    _rangeNm = 10.0f;
    volatile bool _areaChanged = false;
    volatile bool _connected = false;
    volatile int  _state = AIS_FEED_NOT_SET;
    bool     _begun = false;
    volatile uint32_t _lastMsgMs = 0;
    volatile uint32_t _lastConnectMs = 0;
    uint32_t _lastRxMs = 0;          // WebSocket: last frame of any kind (keepalive)
    uint32_t _lastPingMs = 0;
    uint32_t _downSinceMs = 0;         // WebSocket: when the feed last worked (paces reconnects)
    uint32_t _nextPollMs = 0;
    uint32_t _pollFails = 0;
    std::map<uint32_t, Ship> _ships;   // keyed by MMSI
};
