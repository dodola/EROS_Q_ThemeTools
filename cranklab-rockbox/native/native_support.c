#include <stdint.h>

void pd_host_audio(const int16_t *samples, int count)
{
    /* The native mixer submits this buffer to Rockbox PCM after the hook. */
    (void)samples;
    (void)count;
}
