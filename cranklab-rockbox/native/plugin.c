#include "plugin.h"
#include "cranklab_host.h"
#include "micro_runtime.h"
#ifdef CRANKLAB_ROCKBOX_PCM
#include "audio/cranklab_pcm.h"
#endif
#ifdef CRANKLAB_AUDIO_DIAG
#include "audio/cranklab_audio_diag.h"
#endif

enum { PD_WIDTH = 400, PD_HEIGHT = 240, PD_ROW = PD_WIDTH / 8 };
enum { VIEW_HEIGHT = LCD_WIDTH * PD_HEIGHT / PD_WIDTH };

static fb_data lcd_frame[LCD_WIDTH * VIEW_HEIGHT];
static char saves[384];
static char corelibs[384];
static unsigned long tick_origin;

#ifndef SIMULATOR
#include "libc/crank_rb_libc.h"
static unsigned char session_stack[96 * 1024] __attribute__((aligned(16)));
static enum plugin_status session_result;
static bool session_returned;
#endif

int cranklab_save_directory(char *path, size_t capacity, const char *identity)
{
    int length = rb->snprintf(path, capacity, "%s/%s", saves, identity);
    return length >= 0 && (size_t)length < capacity;
}

const char *cranklab_corelibs_path(void)
{
    return corelibs;
}

uint64_t micro_board_millis(void)
{
    unsigned long elapsed = (unsigned long)*rb->current_tick - tick_origin;
    return (uint64_t)elapsed * 1000 / HZ;
}

static void present(const uint8_t *source)
{
    const fb_data colors[] = { FB_SCALARPACK(LCD_WHITE), FB_SCALARPACK(LCD_BLACK) };
    int scale = cranklab_display_scale();
    int inverted = cranklab_display_inverted() != 0;
    bool flip_x = cranklab_display_flip_x() != 0;
    bool flip_y = cranklab_display_flip_y() != 0;
    if (scale < 1) scale = 1;

    unsigned short columns[LCD_WIDTH];
    for (int x = 0; x < LCD_WIDTH; ++x) {
        int sx = x * PD_WIDTH / LCD_WIDTH;
        columns[x] = (flip_x ? PD_WIDTH - 1 - sx : sx) / scale;
    }
    for (int y = 0; y < VIEW_HEIGHT; ++y) {
        int sy = y * PD_HEIGHT / VIEW_HEIGHT;
        if (flip_y) sy = PD_HEIGHT - 1 - sy;
        const uint8_t *row = source + sy / scale * PD_ROW;
        for (int x = 0; x < LCD_WIDTH; ++x) {
            unsigned sx = columns[x];
            unsigned bit = (row[sx / 8] >> (7 - sx % 8)) & 1;
            lcd_frame[y * LCD_WIDTH + x] = colors[bit ^ inverted];
        }
    }

    rb->lcd_bitmap(lcd_frame, 0, (LCD_HEIGHT - VIEW_HEIGHT) / 2, LCD_WIDTH, VIEW_HEIGHT);
    rb->lcd_update();
}

static uint32_t buttons_to_playdate(int buttons)
{
    uint32_t result = 0;
    if (buttons & BUTTON_PREV) result |= 1;
    if (buttons & BUTTON_NEXT) result |= 2;
    if (buttons & BUTTON_VOL_UP) result |= 4;
    if (buttons & BUTTON_VOL_DOWN) result |= 8;
    if (buttons & BUTTON_BACK) result |= 16;
    if (buttons & BUTTON_PLAY) result |= 32;
    return result;
}

static enum plugin_status show_error(const char *message)
{
#ifdef SIMULATOR
    cranklab_sim_status(message);
#endif
    rb->splash(5 * HZ, message);
    return PLUGIN_ERROR;
}

static void stop_game(void *context)
{
    bool *stopped = context;
    if (!*stopped) {
        *stopped = true;
        micro_stop();
    }
}

static enum plugin_status run_session(void)
{
    const char *root = "/CrankLab";
#ifdef SIMULATOR
    root = cranklab_sim_root();
    if (!root) return show_error("Set CRANKLAB_SIM_ROOT for the simulator");
#endif

    char game[384];
    if (rb->snprintf(game, sizeof(game), "%s/games/music_box_1.1.4.pdx", root) >= (int)sizeof(game) ||
        rb->snprintf(saves, sizeof(saves), "%s/saves", root) >= (int)sizeof(saves) ||
        rb->snprintf(corelibs, sizeof(corelibs), "%s/CoreLibs.pdz", root) >= (int)sizeof(corelibs)) {
        return show_error("CrankLab path is too long");
    }
#ifdef SIMULATOR
    cranklab_sim_make_directory(saves);
#else
    rb->mkdir(saves);
#endif
    rb->lcd_set_background(LCD_BLACK);
    rb->lcd_clear_display();
    tick_origin = *rb->current_tick;
#ifdef CRANKLAB_AUDIO_DIAG
    cranklab_audio_diag_begin();
#endif

    if (!micro_start(game)) {
#ifdef CRANKLAB_AUDIO_DIAG
        cranklab_audio_diag_write();
#endif
        micro_stop();
        return show_error(micro_error());
    }
#ifdef CRANKLAB_AUDIO_DIAG
    cranklab_audio_diag_tone();
#endif

    bool finished = false;
    bool connected = false;
    bool stopped = false;
    unsigned serial = 0;
    unsigned frame_remainder = 0, previous_rate = 0;
    while (!finished && !connected) {
        int crank = 0;
        uint32_t keys = 0;
        unsigned long frame_start = *rb->current_tick;
        for (int count = 0; count < 32; ++count) {
            long event = rb->button_get(false);
            if (event == BUTTON_NONE) break;
            if (event == BUTTON_POWER) {
                finished = true;
                break;
            }
            if (rb->default_event_handler_ex(event, stop_game, &stopped) == SYS_USB_CONNECTED) {
                connected = true;
                break;
            }
            if (!(event & BUTTON_REL)) {
#ifdef CRANKLAB_AUDIO_DIAG
                if (event == BUTTON_MENU)
                    cranklab_audio_diag_tone();
#endif
                if (event & BUTTON_SCROLL_FWD) crank += 12;
                if (event & BUTTON_SCROLL_BACK) crank -= 12;
                keys |= buttons_to_playdate(event);
            }
        }
        if (finished || connected) break;
        keys |= buttons_to_playdate(rb->button_status());
#ifdef CRANKLAB_AUDIO_DIAG
        cranklab_audio_diag_input(crank, keys);
#endif
        if (!micro_step(keys, crank, 0)) break;
#ifdef CRANKLAB_ROCKBOX_PCM
        cranklab_pcm_service();
#endif
        const uint8_t *frame = micro_frame();
        present(frame);
#ifdef SIMULATOR
        cranklab_sim_frame(frame, serial);
#endif
        ++serial;

        float refresh = micro_refresh_rate();
        unsigned rate = refresh >= 1 && refresh <= HZ ? (unsigned)(refresh * 1000) : 30000;
        if (rate != previous_rate) frame_remainder = 0;
        unsigned ticks = HZ * 1000 + frame_remainder;
        unsigned long duration = ticks / rate;
        frame_remainder = ticks % rate;
        previous_rate = rate;
        unsigned long elapsed = (unsigned long)*rb->current_tick - frame_start;
        if (elapsed < duration) rb->sleep(duration - elapsed);
        else rb->yield();
    }

#ifdef CRANKLAB_AUDIO_DIAG
    if (!connected)
        cranklab_audio_diag_write();
#endif
    stop_game(&stopped);
    if (connected) return PLUGIN_USB_CONNECTED;
    if (micro_error()[0]) return show_error(micro_error());
#ifdef SIMULATOR
    cranklab_sim_status("CrankLab returned to Rockbox");
#endif
    return PLUGIN_OK;
}

#ifndef SIMULATOR
static int protected_session(void *unused)
{
    (void)unused;
    int status = run_session();
    session_returned = true;
    return status;
}

static int protected_cleanup(void *unused)
{
    (void)unused;
    cranklab_abandon_game();
    return 0;
}

static void session_thread(void)
{
    if (rb_crank_libc_init() != 0) {
        session_result = show_error("Not enough memory for CrankLab");
        return;
    }
    session_returned = false;
    int status = rb_crank_libc_run(protected_session, NULL);
    if (!session_returned) {
        cranklab_pcm_stop();
        rb_crank_libc_run(protected_cleanup, NULL);
    }
    session_result = status == PLUGIN_OK || status == PLUGIN_USB_CONNECTED ? status : PLUGIN_ERROR;
    rb_crank_libc_close();
}
#endif

enum plugin_status plugin_start(const void *parameter)
{
    (void)parameter;
#ifdef SIMULATOR
    return run_session();
#else
    unsigned worker = rb->create_thread(session_thread, session_stack, sizeof(session_stack),
                                        0, "CrankLab" IF_PRIO(, PRIORITY_USER_INTERFACE) IF_COP(, CPU));
    if (!worker) return show_error("Could not start the CrankLab worker");
    rb->thread_wait(worker);
    return session_result;
#endif
}
