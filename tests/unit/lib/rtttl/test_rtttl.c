/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <errno.h>
#include <string.h>

#include <pbl/rtttl/rtttl.h>
#include <pbl/rtttl/vibe.h>

#include <pbl_test.h>

static struct pbl_rtttl s_parser;

static struct pbl_rtttl_note prv_first(const char *tune) {
  struct pbl_rtttl_note note = {};
  pbl_test_assert_eq(pbl_rtttl_init(&s_parser, tune), 0);
  pbl_test_assert_eq(pbl_rtttl_next(&s_parser, &note), 1);
  return note;
}

static int prv_scan(const char *tune) {
  struct pbl_rtttl_info info;
  return pbl_rtttl_scan(tune, &info);
}

PBL_TEST(rtttl, defaults_are_quarter_octave_six_63_bpm) {
  const struct pbl_rtttl_note note = prv_first("x::a");
  pbl_test_assert_eq(note.midi_note, 93);
  pbl_test_assert_eq(note.duration_ms, 240000 / 63 / 4);
}

PBL_TEST(rtttl, header_values_apply) {
  const struct pbl_rtttl_note note = prv_first("x:d=8,o=4,b=120:a");
  pbl_test_assert_eq(note.midi_note, 69);
  pbl_test_assert_eq(note.duration_ms, 250);
}

PBL_TEST(rtttl, note_values_override_defaults) {
  const struct pbl_rtttl_note note = prv_first("x:d=8,o=4,b=120:2c#5");
  pbl_test_assert_eq(note.midi_note, 73);
  pbl_test_assert_eq(note.duration_ms, 1000);
}

PBL_TEST(rtttl, dot_either_side_of_the_octave_any_case_and_space) {
  pbl_test_assert_eq(prv_first("x:b=120: 4A.5 ").duration_ms, 750);
  pbl_test_assert_eq(prv_first("x:b=120:4a5.").duration_ms, 750);
  pbl_test_assert_eq(prv_first("x:B=120:H5").midi_note, 83);
}

PBL_TEST(rtttl, b_sharp_is_the_next_c) {
  pbl_test_assert_eq(prv_first("x::b#4").midi_note, 72);
}

PBL_TEST(rtttl, rest) {
  pbl_test_assert_eq(prv_first("x::p").midi_note, 0);
}

PBL_TEST(rtttl, scan_counts_notes_and_range) {
  struct pbl_rtttl_info info;
  pbl_test_assert_eq(pbl_rtttl_scan("x::c4,p,g5,", &info), 0);
  pbl_test_assert_eq(info.num_notes, 3);
  pbl_test_assert_eq(info.midi_min, 60);
  pbl_test_assert_eq(info.midi_max, 79);
}

PBL_TEST(rtttl, malformed_is_rejected) {
  static const char *const s_tunes[] = {
    "",        "noheader",  "x:",      "x:d=3:c",         "x:o=3:c", "x:o=8:c",
    "x:b=0:c", "x:b=901:c", "x:q=1:c", "x:d=4 o=5:c",     "x::",     "x::p,p",
    "x::z",    "x::3c",     "x::c3",   "x::c..",          "x::c.5.", "x::cd",
    "x::p#",   "x::4",      "x::c,,d", "x::99999999999c",
  };
  for (unsigned int i = 0; i < sizeof(s_tunes) / sizeof(s_tunes[0]); i++) {
    pbl_test_assert_eq(prv_scan(s_tunes[i]), -EINVAL);
  }
}

PBL_TEST(rtttl, note_longer_than_the_step_limit_is_rejected) {
  // A dotted whole note at 25 bpm lasts 14.4 s
  pbl_test_assert_eq(prv_scan("x:b=25:1c."), -EINVAL);
  pbl_test_assert_eq(prv_scan("x:b=24:1c"), 0);
}

PBL_TEST(rtttl, length_is_bounded) {
  char tune[PBL_RTTTL_MAX_LENGTH + 2];
  memset(tune, ' ', sizeof(tune));
  memcpy(tune, "x::c", 4);
  tune[PBL_RTTTL_MAX_LENGTH] = '\0';
  pbl_test_assert_eq(prv_scan(tune), 0);
  tune[PBL_RTTTL_MAX_LENGTH] = ' ';
  tune[PBL_RTTTL_MAX_LENGTH + 1] = '\0';
  pbl_test_assert_eq(prv_scan(tune), -E2BIG);
}

PBL_TEST(rtttl, vibe_step_gap_and_strength) {
  struct pbl_rtttl_info info = {.num_notes = 2, .midi_min = 60, .midi_max = 72};
  struct pbl_rtttl_vibe_step step;

  pbl_rtttl_vibe_step(&info, &(struct pbl_rtttl_note){.midi_note = 60, .duration_ms = 500}, &step);
  pbl_test_assert_eq(step.duration_ms, 470);
  pbl_test_assert_eq(step.gap_ms, 30);
  pbl_test_assert_eq(step.strength, 40);

  pbl_rtttl_vibe_step(&info, &(struct pbl_rtttl_note){.midi_note = 72, .duration_ms = 40}, &step);
  pbl_test_assert_eq(step.duration_ms, 30);
  pbl_test_assert_eq(step.gap_ms, 10);
  pbl_test_assert_eq(step.strength, 100);

  pbl_rtttl_vibe_step(&info, &(struct pbl_rtttl_note){.duration_ms = 200}, &step);
  pbl_test_assert_eq(step.duration_ms, 200);
  pbl_test_assert_eq(step.gap_ms, 0);
  pbl_test_assert_eq(step.strength, 0);
}

PBL_TEST(rtttl, single_pitch_tune_is_full_strength) {
  struct pbl_rtttl_info info = {.num_notes = 1, .midi_min = 60, .midi_max = 60};
  struct pbl_rtttl_vibe_step step;
  pbl_rtttl_vibe_step(&info, &(struct pbl_rtttl_note){.midi_note = 60, .duration_ms = 500}, &step);
  pbl_test_assert_eq(step.strength, 100);
}
