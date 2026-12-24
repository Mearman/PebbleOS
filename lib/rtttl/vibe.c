/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <pbl/rtttl/vibe.h>

// Untuned starting values
#define GAP_MS           30
#define STRENGTH_LOWEST  40
#define STRENGTH_HIGHEST 100

void pbl_rtttl_vibe_step(const struct pbl_rtttl_info *info, const struct pbl_rtttl_note *note,
                         struct pbl_rtttl_vibe_step *step) {
  if (note->midi_note == 0) {
    *step = (struct pbl_rtttl_vibe_step){.duration_ms = note->duration_ms};
    return;
  }

  const uint32_t quarter = note->duration_ms / 4;
  const uint8_t gap = (uint8_t)(quarter < GAP_MS ? quarter : GAP_MS);
  const uint32_t range = info->midi_max - info->midi_min;
  const uint32_t strength =
      range == 0 ? STRENGTH_HIGHEST
                 : STRENGTH_LOWEST + (STRENGTH_HIGHEST - STRENGTH_LOWEST) *
                                         (uint32_t)(note->midi_note - info->midi_min) / range;

  *step = (struct pbl_rtttl_vibe_step){
    .duration_ms = (uint16_t)(note->duration_ms - gap),
    .gap_ms = gap,
    .strength = (uint8_t)strength,
  };
}
