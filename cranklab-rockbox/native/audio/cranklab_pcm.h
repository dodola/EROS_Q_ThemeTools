#ifndef CRANKLAB_PCM_DRIVER_H
#define CRANKLAB_PCM_DRIVER_H
#include <stddef.h>

typedef void (*CranklabPcmCallback)(const void **data, size_t *bytes);
/* Called on the foreground thread. Synchronize lock with the PCM callback. */
int cranklab_pcm_start(unsigned rate, CranklabPcmCallback callback,
                        const void *initial_data, size_t initial_bytes);
void cranklab_pcm_stop(void);
void cranklab_pcm_service(void);
void cranklab_pcm_lock(void);
void cranklab_pcm_unlock(void);

#endif
