/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <pbl/rtttl/rtttl.h>
#include <pbl/rtttl/vibe.h>

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  // An exact allocation, so that reading past the terminator is caught
  char *tune = malloc(size + 1);
  memcpy(tune, data, size);
  tune[size] = '\0';

  struct pbl_rtttl_info info;
  if (pbl_rtttl_scan(tune, &info) == 0) {
    struct pbl_rtttl parser;
    struct pbl_rtttl_note note;
    unsigned int count = 0;

    assert(pbl_rtttl_init(&parser, tune) == 0);
    while (pbl_rtttl_next(&parser, &note) > 0) {
      struct pbl_rtttl_vibe_step step;
      assert(note.midi_note <= 127 && note.duration_ms <= PBL_RTTTL_MAX_NOTE_MS);
      pbl_rtttl_vibe_step(&info, &note, &step);
      assert(step.duration_ms + step.gap_ms == note.duration_ms && step.strength <= 100);
      count++;
    }
    assert(count == info.num_notes);
  }

  free(tune);
  return 0;
}
