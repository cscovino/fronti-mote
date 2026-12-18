#include <unity.h>

#include "link_state.h"

void setUp() {}
void tearDown() {}

static void test_connected_is_online_at_once() {
  TEST_ASSERT_TRUE(nextLinkStatus(LinkStatus::Connecting, true, 0,
                                  kLinkDebounceMs) == LinkStatus::Online);
  TEST_ASSERT_TRUE(nextLinkStatus(LinkStatus::Online, true, 1,
                                  kLinkDebounceMs) == LinkStatus::Online);
  TEST_ASSERT_TRUE(nextLinkStatus(LinkStatus::Offline, true, 0,
                                  kLinkDebounceMs) == LinkStatus::Online);
}

static void test_connecting_becomes_offline_after_the_debounce() {
  TEST_ASSERT_TRUE(nextLinkStatus(LinkStatus::Connecting, false,
                                  kLinkDebounceMs - 1,
                                  kLinkDebounceMs) == LinkStatus::Connecting);
  TEST_ASSERT_TRUE(nextLinkStatus(LinkStatus::Connecting, false,
                                  kLinkDebounceMs,
                                  kLinkDebounceMs) == LinkStatus::Offline);
}

static void test_online_survives_a_short_drop() {
  TEST_ASSERT_TRUE(nextLinkStatus(LinkStatus::Online, false,
                                  kLinkDebounceMs - 1,
                                  kLinkDebounceMs) == LinkStatus::Online);
  TEST_ASSERT_TRUE(nextLinkStatus(LinkStatus::Online, false, kLinkDebounceMs,
                                  kLinkDebounceMs) == LinkStatus::Offline);
}

static void test_offline_waits_for_a_connection() {
  TEST_ASSERT_TRUE(nextLinkStatus(LinkStatus::Offline, false, 60000,
                                  kLinkDebounceMs) == LinkStatus::Offline);
}

static void test_retry_waits_for_the_previous_attempt() {
  TEST_ASSERT_FALSE(
      wifiRetryDue(LinkStatus::Offline, false, 60000, 0, kWifiRetryIntervalMs));
}

static void test_retry_waits_for_the_gap() {
  TEST_ASSERT_FALSE(
      wifiRetryDue(LinkStatus::Offline, true, 9999, 0, kWifiRetryIntervalMs));
  TEST_ASSERT_TRUE(
      wifiRetryDue(LinkStatus::Offline, true, 10000, 0, kWifiRetryIntervalMs));
}

static void test_online_never_retries() {
  TEST_ASSERT_FALSE(
      wifiRetryDue(LinkStatus::Online, true, 60000, 0, kWifiRetryIntervalMs));
}

static void test_retry_survives_a_millis_rollover() {
  TEST_ASSERT_TRUE(wifiRetryDue(LinkStatus::Offline, true, 6000, 0xFFFFF000u,
                                kWifiRetryIntervalMs));
}

static void test_coming_online_adopts_the_plain_reading() {
  TEST_ASSERT_EQUAL_UINT8(3, nextBand(0, -50));
  TEST_ASSERT_EQUAL_UINT8(2, nextBand(0, -60));
  TEST_ASSERT_EQUAL_UINT8(1, nextBand(0, -85));
}

static void test_band_hovers_at_an_edge() {
  // -52 clears the -55 floor but not the -51 entry gate.
  TEST_ASSERT_EQUAL_UINT8(2, nextBand(2, -52));
  TEST_ASSERT_EQUAL_UINT8(3, nextBand(2, -51));
  // Losing the old floor steps down the same sample.
  TEST_ASSERT_EQUAL_UINT8(2, nextBand(3, -56));
  TEST_ASSERT_EQUAL_UINT8(3, nextBand(3, -55));
}

static void test_band_drops_straight_down() {
  TEST_ASSERT_EQUAL_UINT8(1, nextBand(3, -85));
  TEST_ASSERT_EQUAL_UINT8(1, nextBand(3, -80));
  TEST_ASSERT_EQUAL_UINT8(2, nextBand(3, -60));
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_connected_is_online_at_once);
  RUN_TEST(test_connecting_becomes_offline_after_the_debounce);
  RUN_TEST(test_online_survives_a_short_drop);
  RUN_TEST(test_offline_waits_for_a_connection);
  RUN_TEST(test_retry_waits_for_the_previous_attempt);
  RUN_TEST(test_retry_waits_for_the_gap);
  RUN_TEST(test_online_never_retries);
  RUN_TEST(test_retry_survives_a_millis_rollover);
  RUN_TEST(test_coming_online_adopts_the_plain_reading);
  RUN_TEST(test_band_hovers_at_an_edge);
  RUN_TEST(test_band_drops_straight_down);
  return UNITY_END();
}
