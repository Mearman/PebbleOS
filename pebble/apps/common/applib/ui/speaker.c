/* SPDX-FileCopyrightText: 2026 Core Devices LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#include <pbl/logging/logging.h>
#include <pbl/rtttl/rtttl.h>
#include <pbl/util/math.h>

#include <pebble/applib/applib_malloc.h>
#include <pebble/applib/ui/speaker.h>
#include <pebble/process_state/app_state/app_state.h>
#include <pebble/services/speaker/limits.h>
#include <pebble/services/speaker/speaker_service.h>
#include <pebble/syscalls.h>

bool speaker_play_notes(const SpeakerNote *notes, uint32_t num_notes, uint8_t volume) {
  if (!notes || num_notes == 0) {
    PBL_LOG_ERR("tried to play null or empty note sequence");
    return false;
  }

  return sys_speaker_play_note_seq(notes, num_notes, 0 /* SpeakerPriorityApp */, volume);
}

bool speaker_play_tone(uint16_t frequency_hz, uint32_t duration_ms, uint8_t volume,
                       SpeakerWaveform waveform) {
  if (duration_ms > 10000) {
    duration_ms = 10000;
  }

  return sys_speaker_play_tone(frequency_hz, (uint16_t)duration_ms, (uint8_t)waveform,
                               0 /* use global volume */, 0 /* SpeakerPriorityApp */, volume);
}

// Rest that keeps a repeated note from sounding as one long note
#define RTTTL_REPEAT_GAP_MS 10

bool speaker_play_rtttl(const char *tune, uint8_t volume) {
  struct pbl_rtttl_info info;
  struct pbl_rtttl parser;
  struct pbl_rtttl_note note;

  if (pbl_rtttl_scan(tune, &info) != 0) {
    PBL_LOG_ERR("tried to play an invalid RTTTL tune");
    return false;
  }

  // Room for a rest before every note
  SpeakerNote *notes = applib_malloc(info.num_notes * 2U * sizeof(SpeakerNote));
  if (!notes) {
    return false;
  }

  uint32_t count = 0;
  pbl_rtttl_init(&parser, tune);
  while (pbl_rtttl_next(&parser, &note) > 0) {
    if (note.midi_note != 0 && count > 0 && notes[count - 1].midi_note == note.midi_note) {
      const uint16_t gap = PBL_MIN(notes[count - 1].duration_ms / 8, RTTTL_REPEAT_GAP_MS);
      notes[count - 1].duration_ms -= gap;
      notes[count++] = (SpeakerNote){.duration_ms = gap};
    }
    notes[count++] = (SpeakerNote){
      .midi_note = note.midi_note,
      .waveform = SpeakerWaveformSquare,
      .duration_ms = note.duration_ms,
    };
  }

  const bool playing = count <= SPEAKER_MAX_NOTES && speaker_play_notes(notes, count, volume);
  applib_free(notes);
  return playing;
}

bool speaker_stream_open(SpeakerPcmFormat format, uint8_t volume) {
  return sys_speaker_stream_open(0 /* SpeakerPriorityApp */, volume, (uint8_t)format);
}

uint32_t speaker_stream_write(const void *data, uint32_t num_bytes) {
  if (!data || num_bytes == 0) {
    return 0;
  }

  return sys_speaker_stream_write(data, num_bytes);
}

void speaker_stream_close(void) {
  sys_speaker_stream_close();
}

void speaker_stop(void) {
  sys_speaker_stop();
}

void speaker_set_volume(uint8_t volume) {
  sys_speaker_set_volume(volume);
}

SpeakerStatus speaker_get_status(void) {
  return (SpeakerStatus)sys_speaker_get_state();
}

bool speaker_is_muted(void) {
  return sys_speaker_is_muted();
}

bool speaker_play_tracks(const SpeakerTrack *tracks, uint32_t num_tracks, uint8_t volume) {
  if (!tracks || num_tracks == 0) {
    PBL_LOG_ERR("tried to play null or empty track list");
    return false;
  }

  return sys_speaker_play_tracks(tracks, num_tracks, 0 /* SpeakerPriorityApp */, volume);
}

static void prv_finish_handler(void *data, void *context) {
  SpeakerFinishedCallback cb = app_state_get_speaker_finish_handler();
  if (cb == nullptr) {
    return;
  }
  cb((SpeakerFinishReason)(uintptr_t)data, app_state_get_speaker_finish_ctx());
}

void speaker_set_finish_callback(SpeakerFinishedCallback cb, void *ctx) {
  struct pbl_wire_subscriber *subscriber = app_state_get_speaker_finish_subscriber();
  SpeakerFinishedCallback prev = app_state_get_speaker_finish_handler();

  if (cb) {
    app_state_set_speaker_finish_handler(cb);
    app_state_set_speaker_finish_ctx(ctx);
    if (prev == nullptr) {
      // First registration — subscribe and tell the service to publish.
      *subscriber = (struct pbl_wire_subscriber){
        .chan = &speaker_finish_chan,
        .fn = prv_finish_handler,
      };
      pbl_wire_subscribe(subscriber);
      sys_speaker_register_finish();
    }
  } else {
    if (prev != nullptr) {
      pbl_wire_unsubscribe(subscriber);
    }
    app_state_set_speaker_finish_handler(nullptr);
    app_state_set_speaker_finish_ctx(nullptr);
  }
}
