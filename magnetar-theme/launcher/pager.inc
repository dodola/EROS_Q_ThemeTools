/* Magnetar root-menu renderer for Rockbox 4.0. GPL-2.0-or-later.
 * Included by apps/gui/list.c on the EROS Q Native target. */

#include "root_menu.h"
#include "magnetar_palette.h"

#define PAGER_DURATION (HZ * 21 / 100)
#define PAGER_INTERVAL MAX(1, HZ * 3 / 100)
#define PHASE 256
#define CARD_WIDTH 220
#define CARD_HEIGHT 98
#define CARD_STEP 235

static struct {
    int selected;
    int previous;
    int offset;
    long started;
} pager;

enum pager_layout { PAGER_LIST, PAGER_LEGACY, PAGER_FLOW, PAGER_GRID, PAGER_DECK };

static enum pager_layout pager_layout(const struct gui_synclist *list)
{
    if (list->data != &root_menu_ || list->nb_items <= 0 ||
        list->parent[SCREEN_MAIN]->width != 292)
        return PAGER_LIST;

    const char *skin = global_settings.sbs_file;
    int height = list->parent[SCREEN_MAIN]->height;
    if (height == 134 && (!strcmp(skin, "Magnetar") || !strcmp(skin, "MagnetarCalm")))
        return PAGER_LEGACY;
    if (height == 166)
    {
        if (!strcmp(skin, "MagnetarFlow")) return PAGER_FLOW;
        if (!strcmp(skin, "MagnetarGrid")) return PAGER_GRID;
        if (!strcmp(skin, "MagnetarDeck")) return PAGER_DECK;
    }
    return PAGER_LIST;
}

static bool pager_enabled(const struct gui_synclist *list)
{
    return pager_layout(list) != PAGER_LIST;
}

static int pager_wrap(int item, int count)
{
    return (item % count + count) % count;
}

static int pager_offset_at(long tick)
{
    if (!pager.offset || TIME_AFTER(tick, pager.started + PAGER_DURATION - 1))
        return 0;
    int remaining = PAGER_DURATION - (tick - pager.started);
    return pager.offset * remaining * remaining / (PAGER_DURATION * PAGER_DURATION);
}

static bool pager_in_motion(const struct gui_synclist *list)
{
    return pager.offset && pager_enabled(list);
}

#include "magnetar_scenes.inc"

static void pager_glyph(enum themable_icons icon, int x, int y)
{
    switch (icon)
    {
        case Icon_file_view_menu:
            lcd_drawrect(x, y + 7, 24, 15);
            lcd_drawline(x, y + 7, x, y + 3);
            lcd_hline(x, x + 9, y + 3);
            lcd_drawline(x + 9, y + 3, x + 14, y + 7);
            break;
        case Icon_Audio:
            for (int row = 0; row < 3; ++row)
            {
                lcd_drawrect(x + 2, y + 2 + row * 8, 20, 6);
                lcd_drawpixel(x + 5, y + 4 + row * 8);
            }
            break;
        case Icon_Playback_menu:
            for (int col = 0; col < 18; ++col)
            {
                int half_height = 11 - 11 * col / 17;
                lcd_vline(x + 5 + col, y + 12 - half_height, y + 12 + half_height);
            }
            break;
        case Icon_Submenu_Entered:
            for (int row = 0; row < 3; ++row)
            {
                int knob = (row == 1) ? 15 : 7;
                lcd_hline(x + 1, x + 22, y + 4 + row * 8);
                lcd_fillrect(x + knob, y + 2 + row * 8, 3, 5);
            }
            break;
        case Icon_Playlist:
            lcd_hline(x + 2, x + 22, y + 4);
            lcd_hline(x + 2, x + 16, y + 12);
            lcd_hline(x + 2, x + 10, y + 20);
            break;
        case Icon_Plugin:
            lcd_drawrect(x + 5, y + 7, 14, 10);
            lcd_vline(x + 9, y + 2, y + 7);
            lcd_vline(x + 14, y + 2, y + 7);
            lcd_vline(x + 11, y + 17, y + 23);
            break;
        case Icon_System_menu:
            lcd_drawrect(x + 4, y + 4, 16, 16);
            lcd_drawrect(x + 8, y + 8, 8, 8);
            for (int pin = 7; pin <= 17; pin += 5)
            {
                lcd_vline(x + pin, y + 1, y + 3);
                lcd_vline(x + pin, y + 20, y + 22);
                lcd_hline(x + 1, x + 3, y + pin);
                lcd_hline(x + 20, x + 22, y + pin);
            }
            break;
        case Icon_Bookmark:
            lcd_drawline(x + 13, y + 1, x + 5, y + 13);
            lcd_hline(x + 5, x + 13, y + 13);
            lcd_drawline(x + 13, y + 13, x + 9, y + 23);
            lcd_drawline(x + 9, y + 23, x + 22, y + 9);
            lcd_hline(x + 13, x + 22, y + 9);
            lcd_vline(x + 13, y + 1, y + 9);
            break;
        default:
            lcd_drawrect(x + 3, y + 3, 18, 18);
            lcd_drawrect(x + 8, y + 8, 8, 8);
            break;
    }
}

static void pager_card(struct gui_synclist *list, int x, int item, bool active)
{
    if (x + CARD_WIDTH <= 0 || x >= list->parent[SCREEN_MAIN]->width)
        return;

    int midpoint = x + CARD_WIDTH / 2;
    int style = active ? MAG_SIGNAL : MAG_ORBIT;
    lcd_set_foreground(MAG_PANEL);
    lcd_fillrect(x, 5, CARD_WIDTH, CARD_HEIGHT);
    lcd_set_foreground(MAG_GRID);
    lcd_drawrect(x, 5, CARD_WIDTH, CARD_HEIGHT);
    lcd_hline(x + 12, x + CARD_WIDTH - 13, 65);
    lcd_set_foreground(style);
    lcd_hline(x, x + 21, 5);
    lcd_hline(x + CARD_WIDTH - 22, x + CARD_WIDTH - 1, CARD_HEIGHT + 4);
    lcd_drawrect(midpoint - 21, 15, 42, 42);
    lcd_drawpixel(midpoint - 26, 36);
    lcd_drawpixel(midpoint + 25, 36);

    enum themable_icons icon = Icon_NOICON;
    if (list->callback_get_item_icon)
        icon = list->callback_get_item_icon(item, list->data);
    pager_glyph(icon, midpoint - 12, 24);

    char scratch[128];
    const char *title = list->callback_get_item_name(item, list->data, scratch, sizeof(scratch));
    title = P2STR((const unsigned char *)title);
    int label_width;
    lcd_getstringsize(title, &label_width, NULL);
    lcd_set_foreground(active ? MAG_TEXT : MAG_MUTED);
    lcd_putsxy(midpoint - MIN(label_width, CARD_WIDTH - 20) / 2, 76, title);
}

static void draw_legacy(struct gui_synclist *list, int offset, int width)
{
    int item = list->selected_item;
    int count = list->nb_items;
    lcd_set_foreground(MAG_BACKGROUND);
    lcd_fill_viewport();

    int center = (width - CARD_WIDTH) / 2 + offset * CARD_STEP / PHASE;
    int extent = count > 1 ? (offset ? 2 : 1) : 0;
    for (int slot = -extent; slot <= extent; ++slot)
    {
        int x = center + slot * CARD_STEP;
        pager_card(list, x, pager_wrap(item + slot, count), slot == 0);
    }

    int ticks_x = (width - count * 10) / 2;
    for (int page = 0; page < count; ++page)
    {
        lcd_set_foreground(page == item ? MAG_SIGNAL : MAG_GRID);
        lcd_fillrect(ticks_x + page * 10 + 2, 119, 6, page == item ? 3 : 2);
    }
    lcd_set_foreground(MAG_MUTED);
    lcd_putsxyf(7, 112, "%02d", item + 1);
    char total[12];
    int total_width;
    snprintf(total, sizeof(total), "%02d", count);
    lcd_getstringsize(total, &total_width, NULL);
    lcd_putsxy(width - 7 - total_width, 112, total);
}

static void pager_draw(struct gui_synclist *list)
{
    long now = current_tick;
    int item = list->selected_item, count = list->nb_items;
    if (item != pager.selected)
    {
        int distance = item - pager.selected;
        if (distance > count / 2)
            distance -= count;
        if (distance < -(count / 2))
            distance += count;
        int offset = pager_offset_at(now);
        pager.offset = 0;
        if (pager.selected >= 0 && strcmp(global_settings.sbs_file, "MagnetarCalm"))
            pager.offset = MIN(PHASE, MAX(-PHASE, offset + distance * PHASE));
        pager.started = now;
        pager.previous = pager.selected;
        pager.selected = item;
    }
    int offset = pager_offset_at(now);
    if (!offset)
        pager.offset = 0;

    struct viewport pane = *list->parent[SCREEN_MAIN];
    struct viewport *old = lcd_set_viewport(&pane);
    lcd_set_drawmode(DRMODE_FG);
    enum pager_layout layout = pager_layout(list);
    if (layout == PAGER_LEGACY)
        draw_legacy(list, offset, pane.width);
    else
    {
        fb_data color = layout == PAGER_FLOW ? MAG_FLOW_BG :
                        layout == PAGER_GRID ? MAG_GRID_BG : MAG_DECK_BG;
        lcd_set_foreground(color);
        lcd_fillrect(0, SCENE_HEIGHT, pane.width, pane.height - SCENE_HEIGHT);
        if (layout == PAGER_FLOW)
            draw_flow(list, offset);
        else if (layout == PAGER_GRID)
            draw_grid(list, offset);
        else
            draw_deck(list, offset);
    }
    lcd_update_viewport();
    lcd_set_viewport(old);
    sb_set_title_text(list->title, list->title_icon, SCREEN_MAIN);
    sb_skin_update(SCREEN_MAIN, false);
}
