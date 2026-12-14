#include "SDL2/SDL.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>

enum { RATE_MAX = 1000000 };

struct SDL_AudioStream {
    SDL_AudioCVT format;
    int16_t *samples;
    unsigned phase;
    size_t read, write, capacity;
};

static void copy_frame(int16_t *out, int dst_chans,
                       const int16_t *in, int src_chans)
{
    if (dst_chans == 1) {
        out[0] = src_chans == 1 ? in[0] : ((int)in[0] + in[1]) / 2;
    } else {
        out[1] = in[src_chans - 1];
        out[0] = in[0];
    }
}

int SDL_BuildAudioCVT(SDL_AudioCVT *conversion,
                      Uint16 src_format, Uint8 src_chans, int src_rate,
                      Uint16 dst_format, Uint8 dst_chans, int dst_rate)
{
    if (!conversion || src_format != AUDIO_S16LSB || dst_format != AUDIO_S16LSB ||
        src_chans < 1 || src_chans > 2 || dst_chans < 1 || dst_chans > 2 ||
        src_rate < 1 || src_rate > RATE_MAX || dst_rate < 1 || dst_rate > RATE_MAX)
        return -1;

    memset(conversion, 0, sizeof(*conversion));
    conversion->src_rate = src_rate;
    conversion->dst_rate = dst_rate;
    conversion->src_channels = src_chans;
    conversion->dst_channels = dst_chans;
    conversion->needed = src_rate != dst_rate || src_chans != dst_chans;
    int rate_multiplier = (dst_rate + src_rate - 1) / src_rate;
    int channel_multiplier = (dst_chans + src_chans - 1) / src_chans;
    conversion->len_mult = rate_multiplier * channel_multiplier;
    return conversion->needed;
}

int SDL_ConvertAudio(SDL_AudioCVT *conversion)
{
    if (!conversion || !conversion->buf || conversion->len < 0 ||
        conversion->src_channels < 1 || conversion->dst_channels < 1 ||
        conversion->src_rate < 1 || conversion->dst_rate < 1)
        return -1;

    const int src_bytes = conversion->src_channels * sizeof(int16_t);
    const int dst_bytes = conversion->dst_channels * sizeof(int16_t);
    if (conversion->len % src_bytes != 0)
        return -1;

    if (!conversion->needed || !conversion->len) {
        conversion->len_cvt = conversion->len;
        return 0;
    }

    int16_t *output = (int16_t *)conversion->buf;
    const size_t input_frames = conversion->len / src_bytes;
    const uint64_t output_frames = ((uint64_t)input_frames * conversion->dst_rate +
                                    conversion->src_rate - 1) / conversion->src_rate;
    if (output_frames > (unsigned)(INT_MAX / dst_bytes) ||
        output_frames * dst_bytes > (uint64_t)conversion->len * conversion->len_mult)
        return -1;

    if (conversion->src_rate == conversion->dst_rate) {
        if (conversion->src_channels == 1) {
            for (size_t i = input_frames; i > 0; i--)
                copy_frame(output + (i - 1) * 2, 2, output + i - 1, 1);
        } else {
            for (size_t i = 0; i < input_frames; i++)
                copy_frame(output + i, 1, output + i * 2, 2);
        }
    } else {
        int16_t *input = malloc((size_t)conversion->len);
        if (!input)
            return -1;
        memcpy(input, conversion->buf, (size_t)conversion->len);
        for (size_t i = 0; i < output_frames; i++) {
            size_t src = ((uint64_t)i * conversion->src_rate) / conversion->dst_rate;
            copy_frame(output + i * conversion->dst_channels, conversion->dst_channels,
                       input + src * conversion->src_channels, conversion->src_channels);
        }
        free(input);
    }
    conversion->len_cvt = (int)output_frames * dst_bytes;
    return 0;
}

SDL_AudioStream *SDL_NewAudioStream(Uint16 src_format, Uint8 src_channels, int src_rate,
                                    Uint16 dst_format, Uint8 dst_channels, int dst_rate)
{
    SDL_AudioStream *stream = calloc(1, sizeof(*stream));
    if (!stream)
        return NULL;
    if (SDL_BuildAudioCVT(&stream->format, src_format, src_channels, src_rate,
                          dst_format, dst_channels, dst_rate) < 0) {
        free(stream);
        return NULL;
    }
    return stream;
}

void SDL_FreeAudioStream(SDL_AudioStream *stream)
{
    if (stream) {
        free(stream->samples);
        free(stream);
    }
}

static int reserve(SDL_AudioStream *stream, size_t len)
{
    if (stream->capacity - stream->write >= len)
        return 0;
    size_t unread = stream->write - stream->read;
    if (stream->read && unread)
        memmove(stream->samples, stream->samples + stream->read,
                unread * sizeof(int16_t));
    stream->read = 0;
    stream->write = unread;
    if (stream->capacity - unread >= len)
        return 0;
    if (len > INT_MAX / sizeof(int16_t) - unread)
        return -1;
    size_t capacity = unread + len;
    int16_t *samples = realloc(stream->samples, capacity * sizeof(int16_t));
    if (!samples)
        return -1;
    stream->samples = samples;
    stream->capacity = capacity;
    return 0;
}

int SDL_AudioStreamPut(SDL_AudioStream *stream, const void *data, int bytes)
{
    if (!stream || !data || bytes < 0 ||
        bytes % ((int)sizeof(int16_t) * stream->format.src_channels) != 0)
        return -1;
    const int16_t *input = data;
    const int src_chans = stream->format.src_channels, dst_chans = stream->format.dst_channels;
    const unsigned src_rate = stream->format.src_rate, dst_rate = stream->format.dst_rate;
    const size_t input_frames = bytes / (src_chans * sizeof(int16_t));
    const uint64_t needed = (((uint64_t)input_frames * dst_rate + src_rate - 1) /
                             src_rate) * dst_chans;
    if (needed > INT_MAX / sizeof(int16_t) || reserve(stream, (size_t)needed) < 0)
        return -1;
    for (size_t i = 0; i < input_frames; i++) {
        while (stream->phase < dst_rate) {
            copy_frame(stream->samples + stream->write, dst_chans,
                       input + i * src_chans, src_chans);
            stream->write += dst_chans;
            stream->phase += src_rate;
        }
        stream->phase -= dst_rate;
    }
    return 0;
}

int SDL_AudioStreamAvailable(SDL_AudioStream *stream)
{
    return stream ? (int)((stream->write - stream->read) * sizeof(int16_t)) : 0;
}

int SDL_AudioStreamGet(SDL_AudioStream *stream, void *output, int bytes)
{
    if (!stream || !output || bytes < 0)
        return -1;
    int available = SDL_AudioStreamAvailable(stream);
    if (bytes > available)
        bytes = available;
    bytes -= bytes % (stream->format.dst_channels * (int)sizeof(int16_t));
    if (bytes) {
        memcpy(output, stream->samples + stream->read, bytes);
        stream->read += bytes / sizeof(int16_t);
    }
    if (stream->read == stream->write)
        stream->read = stream->write = 0;
    return bytes;
}

int SDL_AudioStreamFlush(SDL_AudioStream *stream)
{
    return stream ? 0 : -1;
}

void SDL_AudioStreamClear(SDL_AudioStream *stream)
{
    if (stream) {
        stream->read = stream->write = 0;
        stream->phase = 0;
    }
}
