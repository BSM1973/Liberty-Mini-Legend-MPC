#ifndef LIBERTY_MINI_LEGEND_BRIDGE_H
#define LIBERTY_MINI_LEGEND_BRIDGE_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct MLInstrument MLInstrument;
typedef struct { int32_t offset; uint8_t status, data1, data2, size; } MLMidi;
typedef struct { double bpm, ppq; int32_t tempoValid, ppqValid, playing, transportValid; } MLTransport;
/* Lifecycle, program and parameter metadata calls: outside the audio callback.
   Prepare, reset, destroy and program selection must not overlap rendering. */
MLInstrument* ml_create(void);
void ml_destroy(MLInstrument*);
int ml_prepare(MLInstrument*, double sampleRate, int maxFrames);
void ml_reset(MLInstrument*);
int ml_parameter_count(const MLInstrument*);
const char* ml_parameter_id(const MLInstrument*, int index);
const char* ml_parameter_name(const MLInstrument*, int index);
float ml_parameter_min(const MLInstrument*, int index);
float ml_parameter_max(const MLInstrument*, int index);
float ml_parameter_default(const MLInstrument*, int index);
int ml_parameter_automatable(const MLInstrument*, int index);
/* Sound and project settings, excluding meters, transient triggers and browser UI. */
int ml_parameter_persistent(const MLInstrument*, int index);
int ml_parameter_continuous(const MLInstrument*, int index);
/* Control/UI thread only. Formats the original SDK plain value and unit.
   Returns 1 on success, 0 on invalid input or insufficient capacity. */
int ml_parameter_display(const MLInstrument*, int index, float normalized, char* output, int capacity);
float ml_get_normalized(const MLInstrument*, int index);
int ml_set_normalized(MLInstrument*, int index, float value);
int ml_program_count(const MLInstrument*);
const char* ml_program_name(const MLInstrument*, int index);
int ml_select_program(MLInstrument*, int index);
/* Audio-thread-only program parameter update, without voice or FX reset. */
int ml_select_program_live(MLInstrument*, int index);
/* Render planar stereo. No allocation in bridge render; max 1024 sorted
   MIDI 1.0 channel messages per call. Returns 1 on success, 0 on invalid input.
   The caller must handle overflow/invalid input and silence on failure. */
int ml_render(MLInstrument*, float* left, float* right, int frames,
              const MLMidi* events, int count, const MLTransport* transport);
#ifdef __cplusplus
}
#endif
#endif
