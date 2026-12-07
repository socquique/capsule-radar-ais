// Host tests for the Open Waters feed (no board needed):  pio test -e native_test
#include <unity.h>
#include <string.h>
#include "feed_openwaters.h"
#include "../../src/feed_openwaters.cpp"
#include "frames.h"

using namespace openwaters;
void setUp() {}
void tearDown() {}

static Kind kind(const char *j, JsonDocument &doc) { return parse(j, strlen(j), doc); }

static Ship applied(const char *j, Ship sh = Ship()) {
    JsonDocument doc;
    TEST_ASSERT_EQUAL(FRAME_EVENT, kind(j, doc));
    apply(doc, sh, 1234);
    return sh;
}

static void test_subscribe() {
    // Denia, 15 nm half-side: 0.25 deg of latitude, a bit more of longitude
    TEST_ASSERT_EQUAL_STRING(
        "{\"type\":\"subscribe\",\"bbox\":[[38.59090,-0.21507,39.09090,0.42687]],\"snapshot\":true}",
        subscribeMsg(38.8409, 0.1059, 15.0f).c_str());
    // the largest range (40 nm x 1.5) stays far under the 100 square degree anonymous limit
    const std::string s = subscribeMsg(38.8409, 0.1059, 60.0f);
    double a, b, c, d;
    TEST_ASSERT_EQUAL(4, sscanf(s.c_str(), "{\"type\":\"subscribe\",\"bbox\":[[%lf,%lf,%lf,%lf", &a, &b, &c, &d));
    TEST_ASSERT_TRUE((c - a) * (d - b) < 10.0);
    // near a pole the box is clamped to valid coordinates
    TEST_ASSERT_NOT_NULL(strstr(subscribeMsg(89.9, 179.9, 60.0f).c_str(), "90.00000,180.00000"));
}

static void test_kinds() {
    JsonDocument doc;
    TEST_ASSERT_EQUAL(FRAME_WELCOME, kind(WELCOME, doc));
    TEST_ASSERT_EQUAL(FRAME_ERROR, kind("{\"error\":\"bbox not allowed for this key\",\"type\":\"error\"}", doc));
    TEST_ASSERT_EQUAL_STRING("bbox not allowed for this key", errorText(doc));
    TEST_ASSERT_EQUAL(FRAME_OTHER, kind("{\"type\":\"pong\"}", doc));
    for (const char *j : {"", "<html>", "{\"type\":"})
        TEST_ASSERT_EQUAL_MESSAGE(FRAME_BAD, kind(j, doc), j);
}

static void test_class_a() {
    const Ship s = applied(CLASS_A_POS);
    TEST_ASSERT_EQUAL(224137460, s.mmsi);
    TEST_ASSERT_FLOAT_WITHIN(1e-4, 41.17972, s.lat);
    TEST_ASSERT_FLOAT_WITHIN(1e-4, 1.94825, s.lon);
    TEST_ASSERT_FLOAT_WITHIN(0.01, 2.4, s.sogKt);
    TEST_ASSERT_FLOAT_WITHIN(0.01, 70, s.cogDeg);
    TEST_ASSERT_TRUE(isnan(s.headingDeg));                      // 511
    TEST_ASSERT_EQUAL(NAV_FISHING, s.navStatus);
    TEST_ASSERT_EQUAL(1234, s.lastSeenMs);

    const Ship t = applied(STATIC_A, s);                         // another vessel's static data
    TEST_ASSERT_EQUAL(224014120, t.mmsi);
    TEST_ASSERT_EQUAL_STRING("FRANCESC I LLUIS", t.name.c_str());
    TEST_ASSERT_EQUAL(30, t.type);
    TEST_ASSERT_EQUAL(23, t.lengthM);
    TEST_ASSERT_EQUAL(5, t.beamM);
    TEST_ASSERT_TRUE(isnan(t.draughtM));                        // 0 = not available
    TEST_ASSERT_EQUAL_STRING("", t.dest.c_str());
    TEST_ASSERT_EQUAL(24, t.etaHour);                           // Day 0 = no ETA
}

static void test_class_b() {
    Ship s = applied(CLASS_B_POS);
    TEST_ASSERT_EQUAL(368490680, s.mmsi);
    TEST_ASSERT_FLOAT_WITHIN(0.01, 0, s.sogKt);
    TEST_ASSERT_TRUE(isnan(s.cogDeg));                          // 360
    TEST_ASSERT_TRUE(isnan(s.headingDeg));
    TEST_ASSERT_EQUAL(NAV_UNDEFINED, s.navStatus);              // class B has none
    s = applied(STATIC_NO_DIM, s);                              // same vessel, snapshot replay
    TEST_ASSERT_EQUAL_STRING("MYTHELIUM", s.name.c_str());
    TEST_ASSERT_EQUAL(37, s.type);
    TEST_ASSERT_EQUAL(0, s.lengthM);

    Ship b = applied(STATIC_B_PART_B);                          // message 24 part B: type and size
    TEST_ASSERT_EQUAL(36, b.type);
    TEST_ASSERT_EQUAL(17, b.lengthM);
    TEST_ASSERT_EQUAL_STRING("", b.name.c_str());
    Ship a = applied(STATIC_B_PART_A);                          // part A: the name only
    TEST_ASSERT_EQUAL_STRING("TRION", a.name.c_str());
    TEST_ASSERT_EQUAL(0, a.type);
}

static void test_missing_fields_keep_what_we_had() {
    Ship s = applied(STATIC_A);
    s = applied(R"({"type":"event","mmsi":224014120,"msg_type":"ShipStaticData","lat":91,"lon":181,
                    "message":{"Name":"@@@@@@@@","Type":0,"Dimension":{"A":0,"B":0,"C":0,"D":0},
                               "Destination":"VALENCIA  @@","MaximumStaticDraught":3.4,
                               "Eta":{"Month":12,"Day":8,"Hour":6,"Minute":15}}})", s);
    TEST_ASSERT_EQUAL_STRING("FRANCESC I LLUIS", s.name.c_str());   // padding only: keep the name
    TEST_ASSERT_EQUAL(30, s.type);
    TEST_ASSERT_EQUAL(23, s.lengthM);
    TEST_ASSERT_FLOAT_WITHIN(1e-4, 41.13615, s.lat);                // 91/181 = no position
    TEST_ASSERT_EQUAL_STRING("VALENCIA", s.dest.c_str());
    TEST_ASSERT_FLOAT_WITHIN(0.01, 3.4, s.draughtM);
    TEST_ASSERT_EQUAL(8, s.etaDay);
    TEST_ASSERT_EQUAL(6, s.etaHour);
    TEST_ASSERT_EQUAL(15, s.etaMin);
}

static std::string event(uint32_t mmsi, double lat, double lon) {
    char b[160];
    snprintf(b, sizeof(b), "{\"type\":\"event\",\"mmsi\":%u,\"msg_type\":\"PositionReport\",\"lat\":%.4f,\"lon\":%.4f,\"message\":{}}",
             (unsigned)mmsi, lat, lon);
    return b;
}

static bool feed(std::map<uint32_t, Ship> &t, const std::string &j, size_t cap = 3) {
    JsonDocument doc;
    parse(j.c_str(), j.size(), doc);
    return merge(t, doc, 38.84, 0.10, cap, 1);
}

static void test_merge_keeps_the_nearest() {
    std::map<uint32_t, Ship> t;
    TEST_ASSERT_TRUE(feed(t, event(1, 39.40, 0.10)));          // ~34 nm
    TEST_ASSERT_TRUE(feed(t, event(2, 38.90, 0.10)));          // ~4 nm
    TEST_ASSERT_TRUE(feed(t, event(3, 39.20, 0.10)));          // ~22 nm
    TEST_ASSERT_TRUE(feed(t, event(4, 38.80, 0.10)));          // full: replaces 1, the farthest
    TEST_ASSERT_EQUAL(3, t.size());
    TEST_ASSERT_FALSE(t.count(1));
    TEST_ASSERT_FALSE(feed(t, event(5, 39.60, 0.10)));         // farther than all: dropped
    TEST_ASSERT_TRUE(feed(t, event(3, 39.60, 0.10)));          // a vessel we have always updates
    TEST_ASSERT_FLOAT_WITHIN(1e-4, 39.60, t[3].lat);
    TEST_ASSERT_FALSE(feed(t, "{\"type\":\"event\",\"msg_type\":\"PositionReport\"}"));   // no MMSI
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_subscribe);
    RUN_TEST(test_kinds);
    RUN_TEST(test_class_a);
    RUN_TEST(test_class_b);
    RUN_TEST(test_missing_fields_keep_what_we_had);
    RUN_TEST(test_merge_keeps_the_nearest);
    return UNITY_END();
}
