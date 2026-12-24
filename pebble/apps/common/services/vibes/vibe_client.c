/* SPDX-FileCopyrightText: 2024 Google LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <pbl/kernel/fatal.h>
#include <pbl/kernel/malloc.h>
#include <pbl/kernel/work.h>
#include <pbl/logging/logging.h>
#include <pbl/rtttl/rtttl.h>

#include <pebble/applib/applib_malloc.h>
#include <pebble/services/notifications/alerts_preferences_private.h>
#include <pebble/services/vibes/vibe_client.h>
#include <pebble/services/vibes/vibe_intensity.h>
#include <pebble/services/vibes/vibe_score.h>
#include <pebble/services/vibes/vibe_score_info.h>
#include <pebble/services/vibes/vibe_score_rtttl.h>

PBL_LOG_MODULE_DEFINE(service_vibes, CONFIG_SERVICE_VIBES_LOG_LEVEL);

static VibeScoreId prv_get_resource_for_client(VibeClient client) {
  if (client == VibeClient_AlarmsLPM) {
    return VibeScoreId_AlarmsLPM;
  }
  return alerts_preferences_get_vibe_score_for_client(client);
}

static VibeScoreId prv_default_for_client(VibeClient client) {
  switch (client) {
    case VibeClient_Notifications:
      return DEFAULT_VIBE_SCORE_NOTIFS;
    case VibeClient_PhoneCalls:
      return DEFAULT_VIBE_SCORE_INCOMING_CALLS;
    case VibeClient_Alarms:
    case VibeClient_AlarmsLPM:
      return DEFAULT_VIBE_SCORE_ALARMS;
    case VibeClient_Hourly:
      return DEFAULT_VIBE_SCORE_HOURLY;
    case VibeClient_OnDisconnect:
      return DEFAULT_VIBE_SCORE_ON_DISCONNECT;
    default:
      pbl_panic();
  }
}

static VibeScore *prv_create_custom_score(void) {
  char *tune = applib_malloc(PBL_RTTTL_MAX_LENGTH + 1);
  VibeScore *score = nullptr;
  if (tune && alerts_preferences_get_vibe_rtttl(tune, PBL_RTTTL_MAX_LENGTH + 1)) {
    score = vibe_score_create_from_rtttl(tune, get_strength_for_intensity(vibe_intensity_get()));
  }
  applib_free(tune);
  return score;
}

VibeScore *vibe_client_create_score(VibeClient client, VibeScoreId id) {
  if (id == VibeScoreId_Custom) {
    VibeScore *score = prv_create_custom_score();
    if (score) {
      return score;
    }
    PBL_LOG_WRN("No usable custom vibe tune, client=%d", client);
    id = prv_default_for_client(client);
  }
  if (id == VibeScoreId_Disabled) {
    return nullptr;
  }
  VibeScore *score =
      vibe_score_create_with_resource_system(SYSTEM_APP, vibe_score_info_get_resource_id(id));
  if (!score) {
    PBL_LOG_ERR("Got a null VibeScore resource: client=%d, score=%d", client, id);
  }
  return score;
}

VibeScore *vibe_client_get_score(VibeClient client) {
  const VibeScoreId id = prv_get_resource_for_client(client);
  PBL_LOG_DBG("Vibe score: client=%d, score=%d", client, id);
  return vibe_client_create_score(client, id);
}

typedef struct {
  VibeClient client;
  VibeShouldPlay should_play;
  uintptr_t context;
  VibeScore *score;
} DeferredPlay;

static void prv_deferred_free(DeferredPlay *play) {
  vibe_score_destroy(play->score);
  pbl_free(play);
}

static void prv_play_cb(void *data) {
  DeferredPlay *play = data;
  if (play->should_play(play->context)) {
    vibe_score_do_vibe(play->score);
  }
  prv_deferred_free(play);
}

static void prv_load_cb(void *data) {
  DeferredPlay *play = data;
  play->score = vibe_client_get_score(play->client);
  if (!play->score || !pbl_sys_work_call_high(prv_play_cb, play)) {
    prv_deferred_free(play);
  }
}

void vibe_client_play_deferred(VibeClient client, VibeShouldPlay should_play, uintptr_t context) {
  DeferredPlay *play = pbl_malloc(sizeof(*play));
  if (!play) {
    return;
  }
  *play = (DeferredPlay){.client = client, .should_play = should_play, .context = context};
  if (!pbl_sys_work_try_call(prv_load_cb, play)) {
    pbl_free(play);
  }
}
