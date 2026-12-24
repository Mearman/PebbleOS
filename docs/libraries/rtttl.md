# RTTTL

RTTTL reads tunes written in Ring Tone Text Transfer Language, the format of
Nokia ringtones, as `name:d=4,o=6,b=63:notes`.

| | |
| --- | --- |
| Directory | `lib/rtttl` |
| Headers | `pbl/rtttl/rtttl.h`, `pbl/rtttl/vibe.h` |
| Kconfig | `CONFIG_RTTTL` |
| API | {apidoc}`API reference <rtttl>` |

## Parser

`pbl_rtttl_init()` reads the header and `pbl_rtttl_next()` gives a note at a
time, as a MIDI note number and a duration. Nothing is allocated. The string
may come from an app or a phone, so it is bounded in length and anything
malformed rejects the whole tune; `pbl_rtttl_scan()` checks a tune before it
is played.

Durations are 1 to 32, octaves 4 to 7, `h` is another name for `b`, the dot
may be written before or after the octave, and case and white space are
ignored.

## On a vibration motor

A motor has no usable pitch. `pbl_rtttl_vibe_step()` keeps the rhythm, sets
the strength by where a note sits in the range of its tune, and ends each
note with a short stop so that repeated notes stay apart.
