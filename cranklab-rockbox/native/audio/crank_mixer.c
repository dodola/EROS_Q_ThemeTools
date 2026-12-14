#include "SDL2/SDL_mixer.h"
#include "cranklab_pcm.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#ifdef CRANKLAB_AUDIO_DIAG
#include "cranklab_audio_diag.h"
#endif

enum { CHANNEL_LIMIT = 32, MUSIC_SLOT = CHANNEL_LIMIT, PCM_RATE = 44100,
       PCM_FRAMES = 1024, VOLUME_SCALE = MIX_MAX_VOLUME * MIX_MAX_VOLUME };

struct Mix_Music { Mix_Chunk *chunk; };

struct Channel {
    Mix_Chunk *chunk;
    uint32_t frame, count;
    int volume, loops;
    Uint8 left, right;
    bool paused;
};

static struct Channel channels[CHANNEL_LIMIT + 1];
static int16_t buffers[2][PCM_FRAMES * 2] __attribute__((aligned(32)));
static unsigned fill_buffer, lock_depth;
static int channel_count, buffer_frames;
static bool active, suspended;
static CranklabPostMix postmix;
static void *postmix_context;

void Mix_LockAudio(void)
{
    if (lock_depth++ == 0)
        cranklab_pcm_lock();
}

void Mix_UnlockAudio(void)
{
    if (lock_depth && --lock_depth == 0)
        cranklab_pcm_unlock();
}

void SDL_LockAudio(void) { Mix_LockAudio(); }
void SDL_UnlockAudio(void) { Mix_UnlockAudio(); }
void SDL_PauseAudio(int paused) { Mix_PauseAudio(paused); }

static int16_t clamp_pcm(int value)
{
    return (int16_t)(value > INT16_MAX ? INT16_MAX :
                     value < INT16_MIN ? INT16_MIN : value);
}

static void render_pcm(int16_t *output, int frames)
{
    for (int i = 0; i < frames; i++) {
        int left = 0, right = 0;
        for (int c = 0; c <= CHANNEL_LIMIT; c++) {
            struct Channel *channel = &channels[c];
            if (!channel->chunk || channel->paused)
                continue;
            const int16_t *pcm = (const int16_t *)channel->chunk->abuf;
            const int gain = channel->volume * channel->chunk->volume;
            left += (pcm[channel->frame * 2] * gain / VOLUME_SCALE) * channel->left / 255;
            right += (pcm[channel->frame * 2 + 1] * gain / VOLUME_SCALE) * channel->right / 255;
            if (++channel->frame == channel->count) {
                if (!channel->loops)
                    channel->chunk = NULL;
                else {
                    if (channel->loops > 0)
                        channel->loops--;
                    channel->frame = 0;
                }
            }
        }
        output[i * 2] = clamp_pcm(left);
        output[i * 2 + 1] = clamp_pcm(right);
    }
}

static void pcm_more(const void **data, size_t *bytes)
{
    int16_t *output = buffers[fill_buffer];
    fill_buffer ^= 1;
    *data = output;
    *bytes = buffer_frames * sizeof(*output) * 2;
    if (suspended) {
        memset(output, 0, *bytes);
    } else {
        render_pcm(output, buffer_frames);
        if (postmix)
            postmix(postmix_context, (Uint8 *)output, (int)*bytes);
    }
}

int Mix_OpenAudio(int frequency, Uint16 format, int channel_n, int frames)
{
    if (active)
        return 0;
    if (frequency != PCM_RATE || format != AUDIO_S16LSB || channel_n != 2 ||
        frames <= 0 || frames > PCM_FRAMES)
        return -1;

    memset(channels, 0, sizeof(channels));
    for (size_t i = 0; i < sizeof(channels) / sizeof(channels[0]); i++) {
        channels[i].volume = MIX_MAX_VOLUME;
        channels[i].left = channels[i].right = 255;
    }
    memset(buffers, 0, sizeof(buffers));
    fill_buffer = 1;
    channel_count = 8;
    buffer_frames = frames;
    suspended = false;
    postmix = NULL;
    postmix_context = NULL;
    if (cranklab_pcm_start(frequency, pcm_more, buffers[0],
                           frames * sizeof(int16_t) * 2) != 0)
        return -1;
    active = true;
    return 0;
}

void Mix_CloseAudio(void)
{
    if (!active)
        return;
    cranklab_pcm_stop();
    active = false;
    postmix = NULL;
}

void Mix_PauseAudio(int paused)
{
    Mix_LockAudio();
    suspended = paused != 0;
    Mix_UnlockAudio();
}

const char *Mix_GetError(void)
{
    return "Rockbox uses 44.1 kHz stereo PCM16. Other formats need conversion.";
}

int Mix_QuerySpec(int *frequency, Uint16 *format, int *channel_n)
{
    if (!active)
        return 0;
    if (frequency) *frequency = PCM_RATE;
    if (format) *format = AUDIO_S16LSB;
    if (channel_n) *channel_n = 2;
    return 1;
}

int Mix_AllocateChannels(int requested)
{
    if (requested < 0)
        return channel_count;
    if (requested > CHANNEL_LIMIT)
        requested = CHANNEL_LIMIT;
    Mix_LockAudio();
    for (int i = requested; i < channel_count; i++)
        channels[i].chunk = NULL;
    channel_count = requested;
    Mix_UnlockAudio();
    return requested;
}

void Mix_SetPostMix(CranklabPostMix effect, void *context)
{
    Mix_LockAudio();
    postmix_context = context;
    postmix = effect;
    Mix_UnlockAudio();
}

Mix_Chunk *Mix_QuickLoad_RAW(Uint8 *buffer, Uint32 bytes)
{
    if (!buffer || !bytes || bytes % 4)
        return NULL;
    Mix_Chunk *chunk = malloc(sizeof(*chunk));
    if (chunk) {
        *chunk = (Mix_Chunk){ 0, buffer, bytes, MIX_MAX_VOLUME };
#ifdef CRANKLAB_AUDIO_DIAG
        cranklab_audio_diag_chunk();
#endif
    }
    return chunk;
}

void Mix_FreeChunk(Mix_Chunk *chunk)
{
    if (!chunk)
        return;
    Mix_LockAudio();
    for (int i = 0; i <= CHANNEL_LIMIT; i++) {
        if (channels[i].chunk == chunk)
            channels[i].chunk = NULL;
    }
    Mix_UnlockAudio();
    if (chunk->allocated)
        free(chunk->abuf);
    free(chunk);
}

static void play_slot(int slot, Mix_Chunk *chunk, int loops)
{
    channels[slot].chunk = chunk;
    channels[slot].count = chunk->alen / 4;
    channels[slot].frame = 0;
    channels[slot].loops = loops;
    channels[slot].paused = false;
}

int Mix_PlayChannel(int slot, Mix_Chunk *chunk, int loops)
{
    if (!active || !chunk || !chunk->alen || slot < -1 || slot >= channel_count) {
#ifdef CRANKLAB_AUDIO_DIAG
        cranklab_audio_diag_play(-1);
#endif
        return -1;
    }
    Mix_LockAudio();
    if (slot == -1) {
        for (int i = 0; i < channel_count; i++) {
            if (!channels[i].chunk) {
                slot = i;
                break;
            }
        }
    }
    if (slot >= 0)
        play_slot(slot, chunk, loops);
    Mix_UnlockAudio();
#ifdef CRANKLAB_AUDIO_DIAG
    cranklab_audio_diag_play(slot);
#endif
    return slot;
}

Mix_Chunk *Mix_GetChunk(int slot)
{
    if (slot < 0 || slot >= channel_count)
        return NULL;
    Mix_LockAudio();
    Mix_Chunk *chunk = channels[slot].chunk;
    Mix_UnlockAudio();
    return chunk;
}

int Mix_Playing(int slot)
{
    if (slot >= 0)
        return Mix_GetChunk(slot) != NULL;
    int count = 0;
    Mix_LockAudio();
    for (int i = 0; i < channel_count; i++)
        count += channels[i].chunk != NULL;
    Mix_UnlockAudio();
    return count;
}

int Mix_HaltChannel(int slot)
{
    if (slot < -1 || slot >= channel_count)
        return -1;
    Mix_LockAudio();
    for (int i = slot == -1 ? 0 : slot;
         i < (slot == -1 ? channel_count : slot + 1); i++)
        channels[i].chunk = NULL;
    Mix_UnlockAudio();
    return 0;
}

static void set_channel_pause(int slot, bool paused)
{
    if (slot < -1 || slot >= channel_count)
        return;
    Mix_LockAudio();
    for (int i = slot == -1 ? 0 : slot;
         i < (slot == -1 ? channel_count : slot + 1); i++)
        channels[i].paused = paused;
    Mix_UnlockAudio();
}

void Mix_Pause(int slot) { set_channel_pause(slot, true); }
void Mix_Resume(int slot) { set_channel_pause(slot, false); }

static int channel_volume(int slot, int volume)
{
    int old = channels[slot].volume;
    if (volume >= 0)
        channels[slot].volume = volume > MIX_MAX_VOLUME ? MIX_MAX_VOLUME : volume;
    return old;
}

int Mix_Volume(int slot, int volume)
{
    if (slot < -1 || slot >= channel_count)
        return -1;
    int result = 0;
    Mix_LockAudio();
    for (int i = slot == -1 ? 0 : slot;
         i < (slot == -1 ? channel_count : slot + 1); i++)
        result += channel_volume(i, volume);
    Mix_UnlockAudio();
    return slot == -1 && channel_count ? result / channel_count : result;
}

int Mix_SetPanning(int slot, Uint8 left, Uint8 right)
{
    if (slot < -1 || slot >= channel_count)
        return 0;
    Mix_LockAudio();
    for (int i = slot == -1 ? 0 : slot;
         i < (slot == -1 ? channel_count : slot + 1); i++) {
        channels[i].left = left;
        channels[i].right = right;
    }
    Mix_UnlockAudio();
    return 1;
}

static uint32_t read_u32(const Uint8 *raw)
{
    return (uint32_t)raw[0] | (uint32_t)raw[1] << 8 |
           (uint32_t)raw[2] << 16 | (uint32_t)raw[3] << 24;
}

Mix_Chunk *Mix_LoadWAV(const char *path)
{
    FILE *file = fopen(path, "rb");
    if (!file)
        return NULL;

    Mix_Chunk *chunk = NULL;
    SDL_AudioCVT convert;
    bool format_found = false;
    Uint8 header[16];
    if (fread(header, 1, 12, file) != 12 || memcmp(header, "RIFF", 4) ||
        memcmp(header + 8, "WAVE", 4))
        goto close;

    while (fread(header, 1, 8, file) == 8) {
        uint32_t length = read_u32(header + 4);
        if (length >= INT_MAX)
            break;
        if (!memcmp(header, "fmt ", 4) && length >= 16) {
            if (fread(header, 1, 16, file) != 16 || header[0] != 1 ||
                header[1] || header[3] || header[14] != 16 || header[15] ||
                SDL_BuildAudioCVT(&convert, AUDIO_S16LSB, header[2],
                                  (int)read_u32(header + 4), AUDIO_S16LSB,
                                  2, PCM_RATE) < 0)
                break;
            format_found = true;
            length -= 16;
        } else if (!memcmp(header, "data", 4) && format_found) {
            if (!length || (size_t)length > SIZE_MAX / (unsigned)convert.len_mult)
                break;
            convert.buf = malloc((size_t)length * convert.len_mult);
            if (!convert.buf)
                break;
            convert.len = (int)length;
            if (fread(convert.buf, 1, length, file) == length &&
                SDL_ConvertAudio(&convert) == 0) {
                chunk = Mix_QuickLoad_RAW(convert.buf, (Uint32)convert.len_cvt);
                if (chunk)
                    chunk->allocated = 1;
            }
            if (!chunk)
                free(convert.buf);
            break;
        }
        if (fseek(file, (long)(length + (length & 1u)), SEEK_CUR) != 0)
            break;
    }
close:
    fclose(file);
    return chunk;
}

Mix_Music *Mix_LoadMUS(const char *path)
{
    Mix_Chunk *chunk = Mix_LoadWAV(path);
    if (!chunk)
        return NULL;
    Mix_Music *music = malloc(sizeof(*music));
    if (!music) {
        Mix_FreeChunk(chunk);
        return NULL;
    }
    music->chunk = chunk;
    return music;
}

void Mix_FreeMusic(Mix_Music *music)
{
    if (music) {
        Mix_FreeChunk(music->chunk);
        free(music);
    }
}

int Mix_PlayMusic(Mix_Music *music, int loops)
{
    if (!active || !music)
        return -1;
    Mix_LockAudio();
    play_slot(MUSIC_SLOT, music->chunk, loops);
    Mix_UnlockAudio();
    return 0;
}

int Mix_PlayingMusic(void)
{
    Mix_LockAudio();
    int result = channels[MUSIC_SLOT].chunk != NULL;
    Mix_UnlockAudio();
    return result;
}

int Mix_HaltMusic(void)
{
    Mix_LockAudio();
    channels[MUSIC_SLOT].chunk = NULL;
    Mix_UnlockAudio();
    return 0;
}

void Mix_PauseMusic(void)
{
    Mix_LockAudio();
    channels[MUSIC_SLOT].paused = true;
    Mix_UnlockAudio();
}

int Mix_VolumeMusic(int volume)
{
    Mix_LockAudio();
    int result = channel_volume(MUSIC_SLOT, volume);
    Mix_UnlockAudio();
    return result;
}
