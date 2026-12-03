// Host tests for the AIS-catcher feed (no board needed):  pio test -e native_test
#include <unity.h>
#include <string.h>
#include "feed_catcher.h"
#include "../../src/feed_catcher.cpp"

using namespace catcher;
void setUp() {}
void tearDown() {}

static ArduinoJson::Allocator *A = ArduinoJson::detail::DefaultAllocator::instance();

static bool addr(const char *t, const char *host, int port) {
    Address a;
    return parseAddress(t, 8119, a) && a.host == host && a.port == port;
}

static void test_address() {
    TEST_ASSERT_TRUE(addr("192.168.1.50:8110", "192.168.1.50", 8110));
    TEST_ASSERT_TRUE(addr("  raspberrypi.local ", "raspberrypi.local", 8119));
    TEST_ASSERT_TRUE(addr("http://pi:8100/api/v1/vessels?limit=5", "pi", 8100));
    Address a;
    for (const char *bad : {"", "   ", "https://pi:8100", "pi:", "pi:0", "pi:70000", "pi:81a", ":8119", "a b", "<b>", "a'b"})
        TEST_ASSERT_FALSE_MESSAGE(parseAddress(bad, 8119, a), bad);
    TEST_ASSERT_FALSE(parseAddress(nullptr, 8119, a));
}

static void test_path() {
    TEST_ASSERT_EQUAL_STRING(
        "/api/v1/vessels?near=46.44283,-72.34720&radius_nm=15.0&sort=distance&limit=100&max_age_s=720",
        vesselsPath(46.44283, -72.3472, 15.0f, 100, 720).c_str());
}

static const char *LIST = R"({"data":[
 {"mmsi":224000001,"name":"CLASS A","destination":"DENIA","class":"passenger","ship_type":60,"mmsi_type":"class_a",
  "lat":38.85,"lon":0.12,"speed_kn":17.2,"course_deg":181.5,"heading_deg":180,"nav_status":"under_way_engine",
  "to_bow_m":100,"to_stern_m":25,"to_port_m":10,"to_starboard_m":12,"draught_m":5.4,
  "eta":{"month":12,"day":4,"hour":9,"minute":30},"age_s":7,"message_types":[1,5]},
 {"mmsi":224000002,"name":null,"destination":null,"class":"class_b","ship_type":null,"mmsi_type":"class_b",
  "lat":38.84,"lon":0.11,"speed_kn":null,"course_deg":null,"heading_deg":null,"nav_status":null,
  "to_bow_m":null,"to_stern_m":null,"to_port_m":null,"to_starboard_m":null,"draught_m":null,"eta":null,"age_s":60},
 {"mmsi":2240001,"class":"base_station","mmsi_type":"base_station","lat":38.8,"lon":0.1,"age_s":1},
 {"mmsi":992240001,"class":"aton","mmsi_type":"aton","lat":38.8,"lon":0.1,"age_s":1},
 {"mmsi":111224001,"class":"helicopter","mmsi_type":"sar_aircraft","lat":38.8,"lon":0.1,"age_s":1},
 {"mmsi":224000003,"name":"NO POSITION","class":"cargo","mmsi_type":"class_a","lat":null,"lon":null,"age_s":1},
 {"mmsi":970000001,"class":"sart_epirb","mmsi_type":"sart_epirb","lat":38.7,"lon":0.2,"nav_status":null,"age_s":3}
],"meta":{"count":7,"complete":true,"next":null}})";

static void test_parse() {
    std::vector<Ship> v; bool complete = false;
    TEST_ASSERT_TRUE(parseVessels(LIST, strlen(LIST), 100000, v, complete, A));
    TEST_ASSERT_TRUE(complete);
    TEST_ASSERT_EQUAL(3, v.size());
    const Ship &a = v[0], &b = v[1];
    TEST_ASSERT_EQUAL(224000001, a.mmsi);
    TEST_ASSERT_EQUAL_STRING("CLASS A", a.name.c_str());
    TEST_ASSERT_EQUAL(NAV_UNDERWAY_ENGINE, a.navStatus);
    TEST_ASSERT_EQUAL(60, a.type);
    TEST_ASSERT_EQUAL(125, a.lengthM);
    TEST_ASSERT_EQUAL(22, a.beamM);
    TEST_ASSERT_FLOAT_WITHIN(0.01, 17.2, a.sogKt);
    TEST_ASSERT_FLOAT_WITHIN(0.01, 5.4, a.draughtM);
    TEST_ASSERT_EQUAL(4, a.etaDay);
    TEST_ASSERT_EQUAL(9, a.etaHour);
    TEST_ASSERT_EQUAL(93000, a.lastSeenMs);
    // Class B with nothing but a position: unknowns stay "unknown", not zero
    TEST_ASSERT_EQUAL_STRING("", b.name.c_str());
    TEST_ASSERT_EQUAL(NAV_UNDEFINED, b.navStatus);
    TEST_ASSERT_TRUE(isnan(b.sogKt) && isnan(b.cogDeg) && isnan(b.headingDeg) && isnan(b.draughtM));
    TEST_ASSERT_EQUAL(24, b.etaHour);
    TEST_ASSERT_EQUAL(NAV_AIS_SART, v[2].navStatus);
}

static void test_age_survives_millis_wrap() {
    std::vector<Ship> v; bool c;
    parseVessels(LIST, strlen(LIST), 1000, v, c, A);                       // booted 1 s ago, heard 7 s ago
    TEST_ASSERT_EQUAL_UINT32(7000, (uint32_t)(1000u - v[0].lastSeenMs));
}

static void test_short_rows_and_partial() {
    const char *j = R"({"data":[{"mmsi":5,"lat":1,"lon":2,"length_m":80,"age_s":0}],"meta":{"next":"/v1/vessels?cursor=x"}})";
    std::vector<Ship> v; bool c = true;
    TEST_ASSERT_TRUE(parseVessels(j, strlen(j), 0, v, c, A));
    TEST_ASSERT_FALSE(c);
    TEST_ASSERT_EQUAL(80, v[0].lengthM);
}

static void test_bad_bodies() {
    std::vector<Ship> v; bool c;
    for (const char *j : {"", "<html>hi</html>", "{\"data\":", "[]", "{\"title\":\"Not found\",\"status\":404}"})
        TEST_ASSERT_FALSE_MESSAGE(parseVessels(j, strlen(j), 0, v, c, A), j);
}

static Ship at(uint32_t mmsi, double lat) { Ship s; s.mmsi = mmsi; s.lat = lat; s.lon = 0; return s; }

static void test_merge() {
    std::map<uint32_t, Ship> t;
    mergeVessels(t, {at(1, 0.1), at(2, 0.2)}, true, 0, 0, 10);
    mergeVessels(t, {at(3, 0.3)}, false, 0, 0, 10);                        // partial: keeps 1 and 2
    TEST_ASSERT_EQUAL(3, t.size());
    mergeVessels(t, {at(4, 0.05)}, false, 0, 0, 2);                        // over the cap: farthest go
    TEST_ASSERT_EQUAL(2, t.size());
    TEST_ASSERT_TRUE(t.count(4) && t.count(1));
    mergeVessels(t, {}, true, 0, 0, 10);                                   // complete and empty: all gone
    TEST_ASSERT_EQUAL(0, t.size());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_address);
    RUN_TEST(test_path);
    RUN_TEST(test_parse);
    RUN_TEST(test_age_survives_millis_wrap);
    RUN_TEST(test_short_rows_and_partial);
    RUN_TEST(test_bad_bodies);
    RUN_TEST(test_merge);
    return UNITY_END();
}
