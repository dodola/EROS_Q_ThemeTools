#include "cranklab_host.h"

#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>

const char *cranklab_sim_root(void)
{
    const char *root = getenv("CRANKLAB_SIM_ROOT");
    struct stat info;
    if (!root || stat(root, &info) != 0 || !S_ISDIR(info.st_mode)) return NULL;
    return root;
}

void cranklab_sim_make_directory(const char *path)
{
    mkdir(path, 0755);
}

void cranklab_sim_frame(const uint8_t *frame, unsigned serial)
{
    const char *directory = getenv("CRANKLAB_PROBE_DIR");
    if (!directory || (serial != 0 && serial != 20 && serial % 30 != 0)) return;
    char path[512];
    int length = snprintf(path, sizeof(path), "%s/frame-%04u.raw", directory, serial);
    if (length < 0 || (size_t)length >= sizeof(path)) return;
    FILE *file = fopen(path, "wb");
    if (file) {
        fwrite(frame, 1, 12000, file);
        fclose(file);
    }
}

void cranklab_sim_status(const char *message)
{
    fprintf(stderr, "CrankLab: %s\n", message);
}

void pd_host_audio(const int16_t *samples, int count)
{
    (void)samples;
    (void)count;
}
