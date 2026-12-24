/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <pbl/kernel/compiler.h>

#include <pebble/services/vibes/vibe_client.h>
#include <pebble/services/vibes/vibe_score_info.h>

PBL_WEAK VibeScore *vibe_client_get_score(VibeClient client) {
  return nullptr;
}

PBL_WEAK VibeScore *vibe_client_create_score(VibeClient client, VibeScoreId id) {
  return nullptr;
}

PBL_WEAK void vibe_client_play_deferred(VibeClient client, VibeShouldPlay should_play,
                                        uintptr_t context) {
}
