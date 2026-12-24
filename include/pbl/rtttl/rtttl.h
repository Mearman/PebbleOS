/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

/**
 * @defgroup rtttl RTTTL
 * @ingroup lib
 * @brief Ring Tone Text Transfer Language tunes, note by note.
 *
 * A tune is "name:d=4,o=6,b=63:notes". The string is untrusted: it is bounded in length, and
 * anything malformed or out of range rejects the whole tune. Nothing is allocated.
 *
 * @code{.c}
 * struct pbl_rtttl parser;
 * struct pbl_rtttl_note note;
 *
 * if (pbl_rtttl_init(&parser, "beep:d=8,o=5,b=120:c,e,g") == 0) {
 *   while (pbl_rtttl_next(&parser, &note) > 0) {
 *     play(note.midi_note, note.duration_ms);
 *   }
 * }
 * @endcode
 * @{
 */

/** Longest tune accepted, in characters, without the NUL terminator. */
#define PBL_RTTTL_MAX_LENGTH 512
/** Longest note or rest accepted, in milliseconds. */
#define PBL_RTTTL_MAX_NOTE_MS 10000
/** Largest tempo accepted, in quarter notes per minute. */
#define PBL_RTTTL_MAX_BPM 900

/** @brief Parser state. */
struct pbl_rtttl {
  /** Next character to parse. */
  const char *next;
  /** Tempo, in quarter notes per minute. */
  uint16_t bpm;
  /** Default duration, as a fraction of a whole note. */
  uint8_t duration;
  /** Default octave. */
  uint8_t octave;
};

/** @brief A note or a rest. */
struct pbl_rtttl_note {
  /** MIDI note number, 0 for a rest. */
  uint8_t midi_note;
  /** Duration in milliseconds, 1 to @ref PBL_RTTTL_MAX_NOTE_MS. */
  uint16_t duration_ms;
};

/** @brief What a whole tune holds. */
struct pbl_rtttl_info {
  /** Notes and rests. */
  uint16_t num_notes;
  /** Lowest note, rests aside. */
  uint8_t midi_min;
  /** Highest note, rests aside. */
  uint8_t midi_max;
};

/**
 * @brief Start parsing a tune.
 *
 * @param[out] parser Parser.
 * @param tune Tune, which must outlive the parser.
 * @return 0, -E2BIG if longer than @ref PBL_RTTTL_MAX_LENGTH, -EINVAL if the header is
 *         malformed.
 */
int pbl_rtttl_init(struct pbl_rtttl *parser, const char *tune);

/**
 * @brief Get the next note.
 *
 * @param parser Parser.
 * @param[out] note Note.
 * @return 1 with a note, 0 at the end of the tune, -EINVAL if the note is malformed.
 */
int pbl_rtttl_next(struct pbl_rtttl *parser, struct pbl_rtttl_note *note);

/**
 * @brief Validate a whole tune.
 *
 * @param tune Tune.
 * @param[out] info What the tune holds.
 * @return 0, -E2BIG if the tune is too long, -EINVAL if it is malformed or has no sounding
 *         note.
 */
int pbl_rtttl_scan(const char *tune, struct pbl_rtttl_info *info);

/** @} */
