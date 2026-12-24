/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <pbl/kernel/compiler.h>

#include <pebble/services/vibes/vibe_score.h>
#include <pebble/services/vibes/vibe_score_rtttl.h>

PBL_WEAK VibeScore *vibe_score_create_with_resource_system(ResAppNum app_num,
                                                           uint32_t resource_id) {
  return nullptr;
}

PBL_WEAK void vibe_score_do_vibe(VibeScore *score) {
}

PBL_WEAK void vibe_score_destroy(VibeScore *score) {
}

PBL_WEAK VibeScore *vibe_score_create_from_rtttl(const char *tune, uint8_t strength_percent) {
  return nullptr;
}
