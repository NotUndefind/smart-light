#include <unity.h>
#include "dimmer.h"

using namespace dimmer;

void setUp() {}
void tearDown() {}

void test_off_below_deadzone() {
  TEST_ASSERT_EQUAL_UINT8(0, brightnessFromMv(0));
  TEST_ASSERT_EQUAL_UINT8(0, brightnessFromMv(MV_OFF));
}

void test_full_at_max_and_above() {
  TEST_ASSERT_EQUAL_UINT8(255, brightnessFromMv(MV_MAX));
  TEST_ASSERT_EQUAL_UINT8(255, brightnessFromMv(3300));
}

void test_just_above_deadzone_is_visible() {
  TEST_ASSERT_GREATER_OR_EQUAL_UINT8(MIN_LEVEL, brightnessFromMv(MV_OFF + 1));
}

void test_monotonic() {
  uint8_t prev = 0;
  for (int mv = 0; mv <= 3300; mv += 10) {
    uint8_t b = brightnessFromMv(mv);
    TEST_ASSERT_TRUE(b >= prev);
    prev = b;
  }
}

void test_scale() {
  TEST_ASSERT_EQUAL_UINT8(0, scale(255, 0));
  TEST_ASSERT_EQUAL_UINT8(255, scale(255, 255));
  TEST_ASSERT_EQUAL_UINT8(128, scale(255, 128));
  TEST_ASSERT_EQUAL_UINT8(0, scale(0, 255));
}

// --- Potar vs Home Assistant : la dernière action gagne ---

void test_pot_first_reading_applies() {
  PotControl pot;
  TEST_ASSERT_TRUE(pot.update(100, 0));
}

void test_pot_noise_ignored() {
  PotControl pot;
  pot.update(100, 0);
  TEST_ASSERT_FALSE(pot.update(101, 100));
  TEST_ASSERT_FALSE(pot.update(99, 100));
}

void test_pot_small_move_applies_when_pot_owns_light() {
  PotControl pot;
  pot.update(100, 0);
  TEST_ASSERT_TRUE(pot.update(100 + HYSTERESIS + 1, 100));
}

void test_pot_edges_always_pass() {
  PotControl pot;
  pot.update(254, 0);
  TEST_ASSERT_TRUE(pot.update(255, 254));
  pot.update(1, 255);
  TEST_ASSERT_TRUE(pot.update(0, 1));
}

void test_ha_change_wins_over_pot_small_move() {
  PotControl pot;
  pot.update(200, 0);
  // HA règle la lampe à 50 : le potar immobile (bruit) ne reprend pas la main.
  TEST_ASSERT_FALSE(pot.update(203, 50));
  TEST_ASSERT_FALSE(pot.update(200 + TAKEOVER, 50));
}

void test_pot_clear_move_takes_back_control() {
  PotControl pot;
  pot.update(200, 0);
  TEST_ASSERT_TRUE(pot.update(200 - TAKEOVER - 1, 50));
  // Le potar a repris la main : retour au seuil fin.
  TEST_ASSERT_TRUE(pot.update(200 - TAKEOVER - 1 - HYSTERESIS - 1,
                              200 - TAKEOVER - 1));
}

void test_ha_turn_off_then_pot_noise_stays_off() {
  PotControl pot;
  pot.update(128, 0);
  TEST_ASSERT_FALSE(pot.update(130, 0));  // HA a éteint (niveau actuel 0)
}

void test_slow_turn_accumulates_until_takeover() {
  PotControl pot;
  pot.update(100, 0);
  for (int t = 101; t <= 100 + TAKEOVER; ++t)
    TEST_ASSERT_FALSE(pot.update(uint8_t(t), 40));
  TEST_ASSERT_TRUE(pot.update(100 + TAKEOVER + 1, 40));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_off_below_deadzone);
  RUN_TEST(test_full_at_max_and_above);
  RUN_TEST(test_just_above_deadzone_is_visible);
  RUN_TEST(test_monotonic);
  RUN_TEST(test_scale);
  RUN_TEST(test_pot_first_reading_applies);
  RUN_TEST(test_pot_noise_ignored);
  RUN_TEST(test_pot_small_move_applies_when_pot_owns_light);
  RUN_TEST(test_pot_edges_always_pass);
  RUN_TEST(test_ha_change_wins_over_pot_small_move);
  RUN_TEST(test_pot_clear_move_takes_back_control);
  RUN_TEST(test_ha_turn_off_then_pot_noise_stays_off);
  RUN_TEST(test_slow_turn_accumulates_until_takeover);
  return UNITY_END();
}
