/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <string.h>

#include <pbl_test.h>
#include <pebble/services/notifications/alerts_preferences_private.h>
#include <pebble/services/vibes/vibe_client.h>
#include <pebble/services/vibes/vibe_score_info.h>
#include <pebble/services/vibes/vibe_score_rtttl.h>

// fakes
static VibeScore s_custom;
static VibeScore s_builtin;
static const char *s_tune;
static uint32_t s_loaded_resource;

bool alerts_preferences_get_vibe_rtttl(char *tune, size_t size) {
  if (!s_tune) {
    return false;
  }
  strncpy(tune, s_tune, size);
  return true;
}

VibeScore *vibe_score_create_from_rtttl(const char *tune, uint8_t strength_percent) {
  return (strcmp(tune, "good") == 0) ? &s_custom : nullptr;
}

uint32_t vibe_score_info_get_resource_id(VibeScoreId id) {
  return (uint32_t)id;
}

VibeScore *vibe_score_create_with_resource_system(ResAppNum app_num, uint32_t resource_id) {
  s_loaded_resource = resource_id;
  return &s_builtin;
}

PBL_TEST_SETUP(vibe_client) {
  s_tune = nullptr;
  s_loaded_resource = 0;
}

PBL_TEST(vibe_client, custom_plays_the_tune) {
  s_tune = "good";
  pbl_test_assert(vibe_client_create_score(VibeClient_Alarms, VibeScoreId_Custom) == &s_custom);
}

// A missing or broken tune must never silence an alert
PBL_TEST(vibe_client, custom_without_usable_tune_plays_the_default) {
  pbl_test_assert(vibe_client_create_score(VibeClient_Alarms, VibeScoreId_Custom) == &s_builtin);
  pbl_test_assert_eq(s_loaded_resource, DEFAULT_VIBE_SCORE_ALARMS);

  s_tune = "broken";
  pbl_test_assert(vibe_client_create_score(VibeClient_PhoneCalls, VibeScoreId_Custom) ==
                  &s_builtin);
  pbl_test_assert_eq(s_loaded_resource, DEFAULT_VIBE_SCORE_INCOMING_CALLS);
}

PBL_TEST(vibe_client, disabled_is_silent) {
  pbl_test_assert(vibe_client_create_score(VibeClient_Alarms, VibeScoreId_Disabled) == nullptr);
}
