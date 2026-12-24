/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <errno.h>
#include <stddef.h>

#include <pbl/rtttl/rtttl.h>

static char prv_lower(char c) {
  return (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c;
}

static bool prv_is_digit(char c) {
  return c >= '0' && c <= '9';
}

static void prv_skip_space(const char **next) {
  while (**next == ' ' || **next == '\t' || **next == '\r' || **next == '\n') {
    (*next)++;
  }
}

static char prv_peek(const char **next) {
  prv_skip_space(next);
  return prv_lower(**next);
}

static bool prv_accept(const char **next, char c) {
  if (prv_peek(next) != c) {
    return false;
  }
  (*next)++;
  return true;
}

// Reads digits, saturating well above any value accepted so that it cannot wrap
static bool prv_number(const char **next, uint32_t *value) {
  if (!prv_is_digit(prv_peek(next))) {
    return false;
  }
  *value = 0;
  while (prv_is_digit(**next)) {
    if (*value < 100000) {
      *value = *value * 10 + (uint32_t)(**next - '0');
    }
    (*next)++;
  }
  return true;
}

static bool prv_is_duration(uint32_t value) {
  return value == 1 || value == 2 || value == 4 || value == 8 || value == 16 || value == 32;
}

static bool prv_is_octave(uint32_t value) {
  return value >= 4 && value <= 7;
}

static int prv_parse_defaults(struct pbl_rtttl *parser) {
  const char **next = &parser->next;

  while (!prv_accept(next, ':')) {
    const char key = prv_peek(next);
    uint32_t value;
    if (key == '\0') {
      return -EINVAL;
    }
    (*next)++;
    if (!prv_accept(next, '=') || !prv_number(next, &value)) {
      return -EINVAL;
    }
    if (key == 'd' && prv_is_duration(value)) {
      parser->duration = (uint8_t)value;
    } else if (key == 'o' && prv_is_octave(value)) {
      parser->octave = (uint8_t)value;
    } else if (key == 'b' && value >= 1 && value <= PBL_RTTTL_MAX_BPM) {
      parser->bpm = (uint16_t)value;
    } else {
      return -EINVAL;
    }
    if (!prv_accept(next, ',') && prv_peek(next) != ':') {
      return -EINVAL;
    }
  }
  return 0;
}

int pbl_rtttl_init(struct pbl_rtttl *parser, const char *tune) {
  if (tune == nullptr) {
    return -EINVAL;
  }
  size_t length = 0;
  while (tune[length] != '\0') {
    if (++length > PBL_RTTTL_MAX_LENGTH) {
      return -E2BIG;
    }
  }

  // The name is not used
  while (*tune != ':') {
    if (*tune == '\0') {
      return -EINVAL;
    }
    tune++;
  }

  *parser = (struct pbl_rtttl){.next = tune + 1, .bpm = 63, .duration = 4, .octave = 6};
  return prv_parse_defaults(parser);
}

int pbl_rtttl_next(struct pbl_rtttl *parser, struct pbl_rtttl_note *note) {
  // Semitones above C of a to g
  static const uint8_t s_semitones[] = {9, 11, 0, 2, 4, 5, 7};
  const char **next = &parser->next;

  if (prv_peek(next) == '\0') {
    return 0;
  }

  uint32_t duration = parser->duration;
  if (prv_number(next, &duration) && !prv_is_duration(duration)) {
    return -EINVAL;
  }

  char letter = prv_peek(next);
  // German for b
  if (letter == 'h') {
    letter = 'b';
  }
  const bool rest = (letter == 'p');
  if (!rest && (letter < 'a' || letter > 'g')) {
    return -EINVAL;
  }
  (*next)++;

  const bool sharp = prv_accept(next, '#') || prv_accept(next, '_');
  if (rest && sharp) {
    return -EINVAL;
  }

  // The dot is written either side of the octave
  bool dotted = prv_accept(next, '.');
  uint32_t octave = parser->octave;
  if (prv_number(next, &octave) && !prv_is_octave(octave)) {
    return -EINVAL;
  }
  if (prv_accept(next, '.')) {
    if (dotted) {
      return -EINVAL;
    }
    dotted = true;
  }

  // A trailing comma is accepted
  if (!prv_accept(next, ',') && prv_peek(next) != '\0') {
    return -EINVAL;
  }

  // A whole note lasts four beats; divided once so that truncation does not add up
  const uint32_t duration_ms = (240000U * (dotted ? 3U : 2U)) / (2U * parser->bpm * duration);
  if (duration_ms > PBL_RTTTL_MAX_NOTE_MS) {
    return -EINVAL;
  }

  note->duration_ms = (uint16_t)duration_ms;
  note->midi_note =
      rest ? 0 : (uint8_t)(12U * (octave + 1U) + s_semitones[letter - 'a'] + (sharp ? 1U : 0U));
  return 1;
}

int pbl_rtttl_scan(const char *tune, struct pbl_rtttl_info *info) {
  struct pbl_rtttl parser;
  struct pbl_rtttl_note note;
  int ret = pbl_rtttl_init(&parser, tune);
  if (ret != 0) {
    return ret;
  }

  *info = (struct pbl_rtttl_info){.midi_min = UINT8_MAX};
  while ((ret = pbl_rtttl_next(&parser, &note)) > 0) {
    info->num_notes++;
    if (note.midi_note == 0) {
      continue;
    }
    if (note.midi_note < info->midi_min) {
      info->midi_min = note.midi_note;
    }
    if (note.midi_note > info->midi_max) {
      info->midi_max = note.midi_note;
    }
  }

  if (ret == 0 && info->midi_max == 0) {
    ret = -EINVAL;
  }
  return ret;
}
