/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include <pbl/rtttl/rtttl.h>

/**
 * @defgroup rtttl_vibe RTTTL on a vibration motor
 * @ingroup rtttl
 * @brief Renders a note as a vibration step.
 *
 * A motor has no usable pitch, so the note's place in the range of the tune sets the strength.
 * A short pause ends every note, or repeated notes would merge into one.
 * @{
 */

/** @brief A vibration step: the motor runs, then stops. */
struct pbl_rtttl_vibe_step {
  /** Time of the step's first part, in milliseconds. */
  uint16_t duration_ms;
  /** Motor stop after it, in milliseconds. */
  uint8_t gap_ms;
  /** Percentage of full strength during @ref duration_ms, 0 for a rest. */
  uint8_t strength;
};

/**
 * @brief Render a note.
 *
 * @param info The tune's info.
 * @param note Note of that tune.
 * @param[out] step Step, lasting as long as the note.
 */
void pbl_rtttl_vibe_step(const struct pbl_rtttl_info *info, const struct pbl_rtttl_note *note,
                         struct pbl_rtttl_vibe_step *step);

/** @} */
