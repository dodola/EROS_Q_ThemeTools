#ifndef CRANKLAB_AUDIO_DIAG_H
#define CRANKLAB_AUDIO_DIAG_H

#include <stdbool.h>

void cranklab_audio_diag_begin(void);
void cranklab_audio_diag_tone(void);
void cranklab_audio_diag_input(int crank, unsigned keys);
void cranklab_audio_diag_chunk(void);
void cranklab_audio_diag_play(int slot);
void cranklab_audio_diag_write(void);

#endif
