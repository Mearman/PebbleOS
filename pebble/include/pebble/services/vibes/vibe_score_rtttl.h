/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include <pebble/services/vibes/vibe_score.h>

/**
 * @addtogroup services_vibes
 * @{
 */

/** @brief Pause before a tune built from RTTTL repeats, in milliseconds. */
#define VIBE_SCORE_RTTTL_REPEAT_DELAY_MS 1000

/** @brief Longest tune a score is built from, in milliseconds, so that alarms keep repeating. */
#define VIBE_SCORE_RTTTL_MAX_DURATION_MS 60000

/**
 * @brief Build a vibe score from an RTTTL tune.
 *
 * @param tune Tune, see @ref rtttl. NULL is accepted.
 * @param strength_percent Strength of the score, 0 to 100, as a share of the tune's own.
 * @return Score to be freed with vibe_score_destroy(), or NULL if the tune is invalid, needs
 *         more steps than a vibe pattern holds, lasts longer than
 *         @ref VIBE_SCORE_RTTTL_MAX_DURATION_MS, or memory runs out.
 */
VibeScore *vibe_score_create_from_rtttl(const char *tune, uint8_t strength_percent);

/** @} */
