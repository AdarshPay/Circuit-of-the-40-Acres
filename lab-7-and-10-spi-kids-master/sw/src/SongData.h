#ifndef SONGDATA_H
#define SONGDATA_H

#include <stdint.h>

typedef struct {
  uint16_t freq;
  uint16_t duration;
} MidiNote_t;

extern const MidiNote_t Song[];
extern const uint32_t SongLength;

#endif
