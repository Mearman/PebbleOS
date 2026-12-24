/* SPDX-FileCopyrightText: 2024 Google LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <pbl/logging/logging.h>
#include <pbl/rtttl/vibe.h>
#include <pbl/util/math.h>
#include <pbl/util/size.h>

#include <pebble/applib/ui/vibes.h>
#include <pebble/applib/ui/vibes_private.h>
#include <pebble/syscalls.h>

#define PATTERN_FROM_DURATIONS(pat, array)                        \
  (pat) = (VibePattern) {                                         \
    .durations = (array), .num_segments = PBL_ARRAY_SIZE((array)) \
  }

static const uint32_t SHORT_PULSE_DURATIONS[] = {250};
static const uint32_t LONG_PULSE_DURATIONS[] = {500};
static const uint32_t DOUBLE_PULSE_DURATIONS[] = {100, 100, 100};

void vibes_short_pulse(void) {
  VibePattern pat;
  PATTERN_FROM_DURATIONS(pat, SHORT_PULSE_DURATIONS);
  vibes_enqueue_custom_pattern(pat);
}

void vibes_long_pulse(void) {
  VibePattern pat;
  PATTERN_FROM_DURATIONS(pat, LONG_PULSE_DURATIONS);
  vibes_enqueue_custom_pattern(pat);
}

void vibes_double_pulse(void) {
  VibePattern pat;
  PATTERN_FROM_DURATIONS(pat, DOUBLE_PULSE_DURATIONS);
  vibes_enqueue_custom_pattern(pat);
}

void vibes_play_effect_scaled(VibeEffect effect, uint8_t scale) {
  sys_vibe_pattern_enqueue_effect(effect, scale);
  sys_vibe_pattern_trigger_start();
}

void vibes_play_effect(VibeEffect effect) {
  vibes_play_effect_scaled(effect, 100);
}

void vibes_hold(uint32_t duration_ms, uint8_t scale) {
  sys_vibe_pattern_hold(duration_ms, scale);
}

void vibes_cancel(void) {
  sys_vibe_pattern_clear();
}

void vibes_enqueue_custom_pattern(VibePattern pattern) {
  if (pattern.durations == nullptr) {
    PBL_LOG_ERR("tried to enqueue a null pattern");
    return;
  }

  bool on = true;
  for (uint32_t i = 0; i < pattern.num_segments; ++i) {
    sys_vibe_pattern_enqueue_step(pattern.durations[i], on);
    on = !on;
  }

  sys_vibe_pattern_trigger_start();
}

void vibes_enqueue_custom_pattern_with_amplitudes(VibePatternWithAmplitudes pattern) {
  if (pattern.durations == nullptr || pattern.amplitudes == nullptr) {
    PBL_LOG_ERR("tried to enqueue a null pattern");
    return;
  }

  for (uint32_t i = 0; i < pattern.num_segments; ++i) {
    uint32_t amp = pattern.amplitudes[i];
    int32_t strength = (int32_t)PBL_MIN(amp, 100U);
    sys_vibe_pattern_enqueue_step_raw(pattern.durations[i], strength);
  }

  sys_vibe_pattern_trigger_start();
}

bool vibes_play_rtttl(const char *tune) {
  struct pbl_rtttl_info info;
  struct pbl_rtttl parser;
  struct pbl_rtttl_note note;
  struct pbl_rtttl_vibe_step step;

  if (pbl_rtttl_scan(tune, &info) != 0) {
    PBL_LOG_ERR("tried to play an invalid RTTTL tune");
    return false;
  }

  // Checked first: steps over the limit would be dropped without a word
  unsigned int num_steps = 0;
  pbl_rtttl_init(&parser, tune);
  while (pbl_rtttl_next(&parser, &note) > 0) {
    pbl_rtttl_vibe_step(&info, &note, &step);
    num_steps += (step.gap_ms > 0) ? 2 : 1;
  }
  if (num_steps > CONFIG_SERVICE_VIBE_PATTERN_MAX_STEPS) {
    PBL_LOG_ERR("RTTTL tune too long to vibrate: %u steps", num_steps);
    return false;
  }

  bool queued_any = false;
  pbl_rtttl_init(&parser, tune);
  while (pbl_rtttl_next(&parser, &note) > 0) {
    pbl_rtttl_vibe_step(&info, &note, &step);
    if (!sys_vibe_pattern_enqueue_step_scaled(step.duration_ms, step.strength) ||
        (step.gap_ms > 0 && !sys_vibe_pattern_enqueue_step_scaled(step.gap_ms, 0))) {
      // Nothing queued means another pattern is playing, which is left alone
      if (queued_any) {
        sys_vibe_pattern_clear();
      }
      return false;
    }
    queued_any = true;
  }

  sys_vibe_pattern_trigger_start();
  return true;
}
