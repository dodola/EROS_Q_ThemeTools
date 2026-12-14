#ifndef CRANKLAB_ROCKBOX_MIXER_H
#define CRANKLAB_ROCKBOX_MIXER_H
#include "SDL.h"

#define MIX_DEFAULT_FORMAT AUDIO_S16LSB
#define MIX_MAX_VOLUME 128
#define SDL_MIXER_VERSION_ATLEAST(major, minor, patch) ((major) == 2 && (minor) <= 6)

typedef struct {
    int allocated;
    Uint8 *abuf;
    Uint32 alen;
    Uint8 volume;
} Mix_Chunk;
typedef struct Mix_Music Mix_Music;
typedef void (*CranklabPostMix)(void *, Uint8 *, int);

int Mix_OpenAudio(int, Uint16, int, int);
void Mix_CloseAudio(void);
void Mix_PauseAudio(int);
void Mix_LockAudio(void);
void Mix_UnlockAudio(void);
const char *Mix_GetError(void);
int Mix_QuerySpec(int *, Uint16 *, int *);
int Mix_AllocateChannels(int);
void Mix_SetPostMix(CranklabPostMix, void *);
Mix_Chunk *Mix_QuickLoad_RAW(Uint8 *, Uint32);
Mix_Chunk *Mix_LoadWAV(const char *);
void Mix_FreeChunk(Mix_Chunk *);
Mix_Chunk *Mix_GetChunk(int);
int Mix_PlayChannel(int, Mix_Chunk *, int);
int Mix_Playing(int);
int Mix_HaltChannel(int);
void Mix_Pause(int);
void Mix_Resume(int);
int Mix_Volume(int, int);
int Mix_SetPanning(int, Uint8, Uint8);
Mix_Music *Mix_LoadMUS(const char *);
void Mix_FreeMusic(Mix_Music *);
int Mix_PlayMusic(Mix_Music *, int);
int Mix_PlayingMusic(void);
int Mix_HaltMusic(void);
void Mix_PauseMusic(void);
int Mix_VolumeMusic(int);
#endif
