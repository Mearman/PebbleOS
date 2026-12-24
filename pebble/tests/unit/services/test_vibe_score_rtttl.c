/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <string.h>

#include <pbl_test.h>
#include <pebble/services/vibes/vibe_score.h>
#include <pebble/services/vibes/vibe_score_rtttl.h>

// stub

void sys_vibe_pattern_trigger_start(void) {
}
ResAppNum sys_get_current_resource_num(void) {
  return 0;
}

const uint8_t *sys_resource_read_only_bytes(ResAppNum app_num, uint32_t resource_id,
                                            size_t *num_bytes_out) {
  return nullptr;
}

// fake
typedef struct VibeStep {
  uint32_t duration_ms;
  int strength;
} VibeStep;

static VibeStep s_vibe_queue[256];
static int s_vibe_queue_index;
bool sys_vibe_pattern_enqueue_step_raw(uint32_t duration_ms, int32_t strength) {
  s_vibe_queue[s_vibe_queue_index] = (VibeStep){.duration_ms = duration_ms, .strength = strength};
  s_vibe_queue_index++;
  return true;
}

static uint8_t *s_resource_buffer;
static size_t s_resource_buffer_size;
size_t sys_resource_load_range(ResAppNum app_num, uint32_t id, uint32_t start_bytes,
                               uint8_t *buffer, size_t num_bytes) {
  memcpy(buffer, s_resource_buffer + start_bytes, num_bytes);
  return num_bytes;
}
size_t sys_resource_size(ResAppNum app_num, uint32_t id) {
  return s_resource_buffer_size;
}

PBL_TEST_SETUP(vibe_score_rtttl) {
  s_vibe_queue_index = 0;
}

PBL_TEST(vibe_score_rtttl, plays_notes_gaps_and_rests) {
  VibeScore *score = vibe_score_create_from_rtttl("x:d=4,o=4,b=120:c,p,c5", 50);
  pbl_test_assert(score != nullptr);
  pbl_test_assert(vibe_score_validate(
      score, sizeof(VibeScore) - sizeof(struct pbl_generic_attr_list) + score->attr_list_size));
  pbl_test_assert_eq(vibe_score_get_duration_ms(score), 1500);
  pbl_test_assert_eq(vibe_score_get_repeat_delay_ms(score), VIBE_SCORE_RTTTL_REPEAT_DELAY_MS);

  vibe_score_do_vibe(score);
  const VibeStep expected[] = {{470, 20}, {30, 0}, {500, 0}, {470, 50}, {30, 0}};
  pbl_test_assert_eq(s_vibe_queue_index, 5);
  for (int i = 0; i < 5; i++) {
    pbl_test_assert_eq(s_vibe_queue[i].duration_ms, expected[i].duration_ms);
    pbl_test_assert_eq(s_vibe_queue[i].strength, expected[i].strength);
  }
  vibe_score_destroy(score);
}

PBL_TEST(vibe_score_rtttl, rejects_invalid_and_over_long) {
  pbl_test_assert(vibe_score_create_from_rtttl(nullptr, 100) == nullptr);
  pbl_test_assert(vibe_score_create_from_rtttl("x::z", 100) == nullptr);

  // 129 sounding notes need 258 steps
  // Notes short enough to stay within the duration limit
  char tune[32 + 129 * 2] = "x:d=32,b=900:";
  for (int i = 0; i < 129; i++) {
    strcat(tune, "c,");
  }
  pbl_test_assert(vibe_score_create_from_rtttl(tune, 100) == nullptr);
  tune[strlen(tune) - 2] = '\0';
  VibeScore *score = vibe_score_create_from_rtttl(tune, 100);
  pbl_test_assert(score != nullptr);
  vibe_score_destroy(score);
}

PBL_TEST(vibe_score_rtttl, rejects_a_tune_longer_than_the_duration_limit) {
  // Six whole notes of 10 s, then a seventh
  VibeScore *score = vibe_score_create_from_rtttl("x:d=1,b=24:c,c,c,c,c,c", 100);
  pbl_test_assert(score != nullptr);
  vibe_score_destroy(score);
  pbl_test_assert(vibe_score_create_from_rtttl("x:d=1,b=24:c,c,c,c,c,c,c", 100) == nullptr);
}
