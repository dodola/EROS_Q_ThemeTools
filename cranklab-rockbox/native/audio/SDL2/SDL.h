#ifndef CRANKLAB_ROCKBOX_SDL_H
#define CRANKLAB_ROCKBOX_SDL_H

#include <stddef.h>
#include <stdint.h>
#include <strings.h>

typedef uint8_t Uint8;
typedef uint16_t Uint16;
typedef uint32_t Uint32;
typedef uint64_t Uint64;
typedef struct SDL_Texture SDL_Texture;
typedef struct SDL_Renderer SDL_Renderer;
typedef struct SDL_Window SDL_Window;

#define SDL_VERSION_ATLEAST(major, minor, patch) 1
#define SDL_PIXELFORMAT_ARGB8888 0
#define SDL_TEXTUREACCESS_STREAMING 0
#define AUDIO_S16LSB 0x8010
#define SDL_AUDIO_BITSIZE(format) ((format) & 0xff)
#define SDL_strcasecmp strcasecmp

static inline void SDL_DestroyTexture(SDL_Texture *texture) { (void)texture; }
static inline SDL_Texture *SDL_CreateTexture(SDL_Renderer *renderer, Uint32 format,
                                             int access, int width, int height) {
    (void)renderer; (void)format; (void)access; (void)width; (void)height;
    return NULL;
}
static inline int SDL_LockTexture(SDL_Texture *texture, const void *rect,
                                  void **pixels, int *pitch) {
    (void)texture; (void)rect; (void)pixels; (void)pitch;
    return -1;
}
static inline void SDL_UnlockTexture(SDL_Texture *texture) { (void)texture; }
static inline int SDL_RenderCopy(SDL_Renderer *renderer, SDL_Texture *texture,
                                 const void *source, const void *destination) {
    (void)renderer; (void)texture; (void)source; (void)destination;
    return -1;
}
static inline void SDL_RenderPresent(SDL_Renderer *renderer) { (void)renderer; }

typedef struct { int value; } SDL_atomic_t;
static inline int SDL_AtomicGet(SDL_atomic_t *value) {
    return __atomic_load_n(&value->value, __ATOMIC_ACQUIRE);
}
static inline int SDL_AtomicSet(SDL_atomic_t *value, int next) {
    return __atomic_exchange_n(&value->value, next, __ATOMIC_ACQ_REL);
}
static inline int SDL_AtomicAdd(SDL_atomic_t *value, int increment) {
    return __atomic_fetch_add(&value->value, increment, __ATOMIC_ACQ_REL);
}

typedef struct {
    Uint8 *buf;
    int len, len_cvt, len_mult, needed;
    int src_rate, dst_rate, src_channels, dst_channels;
} SDL_AudioCVT;

int SDL_BuildAudioCVT(SDL_AudioCVT *, Uint16, Uint8, int, Uint16, Uint8, int);
int SDL_ConvertAudio(SDL_AudioCVT *);

typedef struct SDL_AudioStream SDL_AudioStream;
SDL_AudioStream *SDL_NewAudioStream(Uint16, Uint8, int, Uint16, Uint8, int);
void SDL_FreeAudioStream(SDL_AudioStream *);
int SDL_AudioStreamPut(SDL_AudioStream *, const void *, int);
int SDL_AudioStreamGet(SDL_AudioStream *, void *, int);
int SDL_AudioStreamAvailable(SDL_AudioStream *);
int SDL_AudioStreamFlush(SDL_AudioStream *);
void SDL_AudioStreamClear(SDL_AudioStream *);
void SDL_LockAudio(void);
void SDL_UnlockAudio(void);
void SDL_PauseAudio(int);
#endif
