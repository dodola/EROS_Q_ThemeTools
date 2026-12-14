#include "plugin.h"
#include "cranklab_pcm.h"

#ifdef CRANKLAB_AUDIO_DIAG
#include "cranklab_audio_diag.h"

enum { TONE_FRAMES = SAMPR_44 / 3, TONE_PERIOD = 100, TONE_RAMP = 128 };
static struct {
    unsigned frames, forward_steps, back_steps, select_frames;
    unsigned chunks, play_calls, voices, pcm_starts, restarts;
    unsigned game_peak, wheel_game_peak, game_buffers_nonzero;
    unsigned tone_requests, tone_frames_left, tone_frames_sent;
    unsigned initial_rate;
    bool cranked;
} diag;

void cranklab_audio_diag_begin(void)
{
    rb->memset(&diag, 0, sizeof(diag));
}

void cranklab_audio_diag_tone(void)
{
    rb->pcm_play_lock();
    ++diag.tone_requests;
    diag.tone_frames_left = TONE_FRAMES;
    rb->pcm_play_unlock();
}

void cranklab_audio_diag_input(int crank, unsigned keys)
{
    ++diag.frames;
    diag.select_frames += (keys & 32) != 0;
    if (crank) {
        if (crank > 0)
            diag.forward_steps += crank / 12;
        else
            diag.back_steps += -crank / 12;
        __atomic_store_n(&diag.cranked, true, __ATOMIC_RELAXED);
    }
}

void cranklab_audio_diag_chunk(void)
{
    ++diag.chunks;
}

void cranklab_audio_diag_play(int slot)
{
    ++diag.play_calls;
    diag.voices += slot >= 0;
}

static void probe_buffer(int16_t *samples, size_t count)
{
    unsigned peak = 0;
    for (size_t i = 0; i < count; ++i) {
        int magnitude = samples[i];
        if (magnitude < 0)
            magnitude = -magnitude;
        if ((unsigned)magnitude > peak)
            peak = magnitude;
    }
    diag.game_buffers_nonzero += peak != 0;
    if (peak > diag.game_peak)
        diag.game_peak = peak;
    if (__atomic_load_n(&diag.cranked, __ATOMIC_RELAXED) && peak > diag.wheel_game_peak)
        diag.wheel_game_peak = peak;

    for (size_t i = 0; i + 1 < count && diag.tone_frames_left; i += 2) {
        unsigned elapsed = TONE_FRAMES - diag.tone_frames_left;
        int phase = elapsed % TONE_PERIOD;
        int triangle = (phase < 50 ? phase : 100 - phase) * 160 - 4000;
        unsigned ramp = MIN(TONE_RAMP, MIN(elapsed, diag.tone_frames_left));
        samples[i] = samples[i + 1] = triangle * (int)ramp / TONE_RAMP;
        --diag.tone_frames_left;
        ++diag.tone_frames_sent;
    }
}
#endif

static unsigned previous_rate;
static CranklabPcmCallback next_buffer;
static unsigned callback_count;
static unsigned last_callback_count;
static unsigned long last_progress;

static void get_more(const void **data, size_t *bytes)
{
    next_buffer(data, bytes);
#ifdef CRANKLAB_AUDIO_DIAG
    /* CrankLab owns these writable stereo buffers. Measure the game before
     * inserting the test signal, so the reported peak excludes the tone. */
    probe_buffer((int16_t *)*data, *bytes / sizeof(int16_t));
#endif
    __atomic_add_fetch(&callback_count, 1, __ATOMIC_RELAXED);
}

#ifdef CRANKLAB_AUDIO_DIAG
void cranklab_audio_diag_write(void)
{
    int fd = rb->open("/CrankLab/audio-diagnostic.txt", O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd < 0)
        return;

    rb->pcm_play_lock();
    typeof(diag) snapshot = diag;
    unsigned callbacks = __atomic_load_n(&callback_count, __ATOMIC_RELAXED);
    bool pcm_playing = rb->pcm_is_playing();
    int channel = rb->mixer_channel_status(PCM_MIXER_CHAN_PLAYBACK);
    rb->pcm_play_unlock();
    rb->fdprintf(fd, "CrankLab Music Box 1.1.4 audio diagnostic 1\n");
    rb->fdprintf(fd, "frames=%u wheel_forward=%u wheel_back=%u select_frames=%u\n",
                 snapshot.frames, snapshot.forward_steps, snapshot.back_steps,
                 snapshot.select_frames);
    rb->fdprintf(fd, "decoded_chunks=%u sample_play_calls=%u started_voices=%u\n",
                 snapshot.chunks, snapshot.play_calls, snapshot.voices);
    rb->fdprintf(fd, "game_peak=%u game_peak_after_wheel=%u nonzero_game_buffers=%u\n",
                 snapshot.game_peak, snapshot.wheel_game_peak, snapshot.game_buffers_nonzero);
    rb->fdprintf(fd, "tone_requests=%u tone_frames_sent=%u\n",
                 snapshot.tone_requests, snapshot.tone_frames_sent);
    rb->fdprintf(fd, "pcm_starts=%u callbacks=%u recovery_restarts=%u playing=%d channel=%d\n",
                 snapshot.pcm_starts, callbacks, snapshot.restarts, (int)pcm_playing, channel);
    rb->fdprintf(fd, "previous_rate=%u mixer_rate=%u rockbox_volume=%d\n",
                 snapshot.initial_rate, rb->mixer_get_frequency(), rb->global_status->volume);
    rb->close(fd);
}
#endif

int cranklab_pcm_start(unsigned rate, CranklabPcmCallback callback,
                        const void *initial_data, size_t initial_bytes)
{
    if (rate != SAMPR_44)
        return -1;

    rb->audio_stop();
#if INPUT_SRC_CAPS != 0
    rb->audio_set_input_source(AUDIO_SRC_PLAYBACK, SRCF_PLAYBACK);
    rb->audio_set_output_source(AUDIO_SRC_PLAYBACK);
#endif
    previous_rate = rb->mixer_get_frequency();
#ifdef CRANKLAB_AUDIO_DIAG
    diag.initial_rate = previous_rate;
    ++diag.pcm_starts;
#endif
    next_buffer = callback;
    __atomic_store_n(&callback_count, 0, __ATOMIC_RELAXED);
    last_callback_count = 0;
    last_progress = *rb->current_tick;
    rb->mixer_set_frequency(rate);
    rb->pcmbuf_fade(false, true);
    rb->mixer_channel_play_data(PCM_MIXER_CHAN_PLAYBACK, get_more,
                                initial_data, initial_bytes);
    return 0;
}

void cranklab_pcm_stop(void)
{
    if (!next_buffer)
        return;

    rb->pcmbuf_fade(false, false);
    rb->mixer_channel_stop(PCM_MIXER_CHAN_PLAYBACK);
    next_buffer = NULL;
    rb->mixer_set_frequency(previous_rate);
}

void cranklab_pcm_service(void)
{
    if (!next_buffer)
        return;

    unsigned progress = __atomic_load_n(&callback_count, __ATOMIC_RELAXED);
    unsigned long now = *rb->current_tick;
    if (progress != last_callback_count) {
        last_callback_count = progress;
        last_progress = now;
    } else if (now - last_progress >= HZ) {
        /* A stalled DMA can leave pcm_is_playing() true. Restart from a
         * fresh buffer on the game thread once callbacks stop advancing. */
        rb->pcm_play_lock();
        if (__atomic_load_n(&callback_count, __ATOMIC_RELAXED) == progress) {
#ifdef CRANKLAB_AUDIO_DIAG
            ++diag.restarts;
#endif
            rb->mixer_channel_stop(PCM_MIXER_CHAN_PLAYBACK);
            rb->pcm_play_stop();
            rb->mixer_set_frequency(SAMPR_44);
            rb->mixer_channel_play_data(PCM_MIXER_CHAN_PLAYBACK, get_more, NULL, 0);
        }
        rb->pcm_play_unlock();
        last_progress = now;
    }
}

void cranklab_pcm_lock(void)
{
    rb->pcm_play_lock();
}

void cranklab_pcm_unlock(void)
{
    rb->pcm_play_unlock();
}
