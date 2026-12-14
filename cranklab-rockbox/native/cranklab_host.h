#ifndef CRANKLAB_HOST_H
#define CRANKLAB_HOST_H

#include <stddef.h>
#include <stdint.h>

int cranklab_save_directory(char *path, size_t capacity, const char *identity);
const char *cranklab_corelibs_path(void);
int cranklab_display_inverted(void);
int cranklab_display_scale(void);
int cranklab_display_flip_x(void);
int cranklab_display_flip_y(void);
void cranklab_abandon_game(void);

#ifdef SIMULATOR
const char *cranklab_sim_root(void);
void cranklab_sim_make_directory(const char *path);
void cranklab_sim_frame(const uint8_t *frame, unsigned serial);
void cranklab_sim_status(const char *message);
#endif

#endif
