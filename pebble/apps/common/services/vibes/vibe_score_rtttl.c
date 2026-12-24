/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <string.h>

#include <pbl/rtttl/vibe.h>
#include <pbl/util/math.h>

#include <pebble/applib/applib_malloc.h>
#include <pebble/services/vibes/vibe_score_rtttl.h>

static struct pbl_generic_attr *prv_attr(uint8_t **cursor, VibeAttributeId id, uint16_t length) {
  struct pbl_generic_attr *attr = (struct pbl_generic_attr *)*cursor;
  attr->id = id;
  attr->length = length;
  *cursor += sizeof(*attr) + length;
  return attr;
}

VibeScore *vibe_score_create_from_rtttl(const char *tune, uint8_t strength_percent) {
  struct pbl_rtttl_info info;
  struct pbl_rtttl parser;
  struct pbl_rtttl_note note;
  struct pbl_rtttl_vibe_step step;

  if (pbl_rtttl_scan(tune, &info) != 0) {
    return nullptr;
  }

  unsigned int num_steps = 0;
  uint32_t total_ms = 0;
  pbl_rtttl_init(&parser, tune);
  while (pbl_rtttl_next(&parser, &note) > 0) {
    pbl_rtttl_vibe_step(&info, &note, &step);
    num_steps += (step.gap_ms > 0) ? 2 : 1;
    total_ms += note.duration_ms;
  }
  if (num_steps > CONFIG_SERVICE_VIBE_PATTERN_MAX_STEPS ||
      total_ms > VIBE_SCORE_RTTTL_MAX_DURATION_MS) {
    return nullptr;
  }

  // One table entry per note, played in order
  const size_t notes_size = info.num_notes * sizeof(VibeNote);
  const size_t pattern_size = info.num_notes * sizeof(VibeNoteIndex);
  const size_t attrs_size =
      3 * sizeof(struct pbl_generic_attr) + notes_size + pattern_size + sizeof(uint16_t);
  VibeScore *score = applib_zalloc(sizeof(VibeScore) + attrs_size);
  if (!score) {
    return nullptr;
  }
  score->version = VIBE_SCORE_VERSION;
  score->attr_list_size = sizeof(struct pbl_generic_attr_list) + attrs_size;
  score->attr_list.num_attributes = 3;

  uint8_t *cursor = (uint8_t *)score + sizeof(VibeScore);
  VibeNote *notes = (VibeNote *)prv_attr(&cursor, VibeAttributeId_Notes, notes_size)->data;
  VibeNoteIndex *pattern =
      (VibeNoteIndex *)prv_attr(&cursor, VibeAttributeId_Pattern, pattern_size)->data;
  struct pbl_generic_attr *delay = prv_attr(&cursor, VibeAttributeId_RepeatDelay, sizeof(uint16_t));
  const uint16_t delay_ms = VIBE_SCORE_RTTTL_REPEAT_DELAY_MS;
  memcpy(delay->data, &delay_ms, sizeof(delay_ms));

  pbl_rtttl_init(&parser, tune);
  for (unsigned int i = 0; pbl_rtttl_next(&parser, &note) > 0; i++) {
    pbl_rtttl_vibe_step(&info, &note, &step);
    notes[i] = (VibeNote){
      .vibe_duration_ms = step.duration_ms,
      .brake_duration_ms = step.gap_ms,
      .strength = (int8_t)(step.strength * PBL_MIN(strength_percent, 100) / 100),
    };
    pattern[i] = (VibeNoteIndex)i;
  }

  return score;
}
