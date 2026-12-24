/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <string.h>

#include <pbl/kernel/work.h>

#include <pbl_test.h>
#include <pebble/services/notifications/alerts_preferences_private.h>
#include <pebble/services/vibes/vibe_client.h>
#include <pebble/services/vibes/vibe_score_info.h>
#include <pebble/services/vibes/vibe_score_rtttl.h>

// fakes
static int s_destroyed;

void vibe_score_destroy(VibeScore *score) {
  if (score) {
    s_destroyed++;
  }
}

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

static int s_played;
static bool s_refuse_low;
static bool s_refuse_high;
static pbl_work_call_fn_t s_high_fn;

void vibe_score_do_vibe(VibeScore *score) {
  s_played++;
}

PBL_TEST_SETUP(vibe_client) {
  s_tune = nullptr;
  s_loaded_resource = 0;
  s_played = 0;
  s_destroyed = 0;
  s_refuse_low = false;
  s_refuse_high = false;
  s_high_fn = nullptr;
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

VibeScoreId alerts_preferences_get_vibe_score_for_client(VibeClient client) {
  return VibeScoreId_Custom;
}

static pbl_work_call_fn_t s_low_fn;
static void *s_low_data;
static void *s_high_data;
static bool s_wanted;

bool pbl_sys_work_try_call(pbl_work_call_fn_t fn, void *data) {
  s_low_fn = fn;
  s_low_data = data;
  return !s_refuse_low;
}

bool pbl_sys_work_call_high(pbl_work_call_fn_t fn, void *data) {
  s_high_fn = fn;
  s_high_data = data;
  return !s_refuse_high;
}

static bool prv_wanted(uintptr_t context) {
  return s_wanted;
}

PBL_TEST(vibe_client, deferred_play_loads_low_and_vibrates_high) {
  s_tune = "good";
  s_wanted = true;
  vibe_client_play_deferred(VibeClient_Hourly, prv_wanted, 0);
  pbl_test_assert_eq(s_played, 0);
  s_low_fn(s_low_data);
  pbl_test_assert_eq(s_played, 0);
  s_high_fn(s_high_data);
  pbl_test_assert_eq(s_played, 1);
}

// The alert policy may change while the score loads
PBL_TEST(vibe_client, deferred_play_is_dropped_when_no_longer_wanted) {
  s_tune = "good";
  s_wanted = true;
  vibe_client_play_deferred(VibeClient_Hourly, prv_wanted, 0);
  s_low_fn(s_low_data);
  s_wanted = false;
  s_high_fn(s_high_data);
  pbl_test_assert_eq(s_played, 0);
}

PBL_TEST(vibe_client, deferred_play_is_dropped_when_it_cannot_be_queued) {
  s_tune = "good";
  s_wanted = true;
  s_refuse_low = true;
  vibe_client_play_deferred(VibeClient_Hourly, prv_wanted, 0);
  pbl_test_assert(s_high_fn == nullptr);
  pbl_test_assert_eq(s_destroyed, 0);

  s_refuse_low = false;
  s_refuse_high = true;
  vibe_client_play_deferred(VibeClient_Hourly, prv_wanted, 0);
  s_low_fn(s_low_data);
  pbl_test_assert_eq(s_destroyed, 1);
  pbl_test_assert_eq(s_played, 0);
}
