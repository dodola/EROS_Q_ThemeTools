/* Three launcher presentations using the same Rockbox selection and artwork.
 * Included by pager.inc. GPL-2.0-or-later. */

#include "magnetar_posters.h"

#define SCENE_WIDTH 292
#define SCENE_HEIGHT 129
#define PAGE_ITEMS 8

static fb_data scene[SCENE_HEIGHT][SCENE_WIDTH];

static const fb_data *poster_for(const struct gui_synclist *list, int item)
{
    enum themable_icons icon = Icon_NOICON;
    if (list->callback_get_item_icon)
        icon = list->callback_get_item_icon(item, list->data);

    switch (icon)
    {
        case Icon_file_view_menu: return poster_art[0];
        case Icon_Audio: return poster_art[1];
        case Icon_Playback_menu: return poster_art[2];
        case Icon_Submenu_Entered: return poster_art[3];
        case Icon_Playlist: return poster_art[4];
        case Icon_Plugin: return poster_art[5];
        case Icon_System_menu: return poster_art[6];
        case Icon_Bookmark: return poster_art[7];
        default: return poster_art[6];
    }
}

static fb_data dim_pixel(fb_data color, unsigned gain)
{
    unsigned red = (color >> 11) * gain >> 8;
    unsigned green = ((color >> 5) & 63) * gain >> 8;
    unsigned blue = (color & 31) * gain >> 8;
    return (red << 11) | (green << 5) | blue;
}

static void scene_background(fb_data color)
{
    for (int y = 0; y < SCENE_HEIGHT; ++y)
        for (int x = 0; x < SCENE_WIDTH; ++x)
            scene[y][x] = color;
}

static void square_poster(const fb_data *art, int x, int y, int side)
{
    int left = MAX(0, x), right = MIN(SCENE_WIDTH, x + side);
    int top = MAX(0, y), bottom = MIN(SCENE_HEIGHT, y + side);
    for (int row = top; row < bottom; ++row)
    {
        const fb_data *source = art + ((row - y) * POSTER_SIZE / side) * POSTER_SIZE;
        for (int col = left; col < right; ++col)
            scene[row][col] = source[(col - x) * POSTER_SIZE / side];
    }
}

static void caption(const struct gui_synclist *list, int item, int x, int y, int width, bool centered)
{
    char scratch[128], label[128];
    const char *raw = list->callback_get_item_name(item, list->data, scratch, sizeof(scratch));
    const char *text = P2STR((const unsigned char *)raw);
    int pixels;
    lcd_getstringsize(text, &pixels, NULL);
    if (pixels > width)
    {
        snprintf(label, sizeof(label), "%s", text);
        size_t length = strlen(label);
        while (length > 0)
        {
            do { --length; } while (length > 0 && (label[length] & 0xc0) == 0x80);
            if (length + 4 > sizeof(label))
                continue;
            memcpy(label + length, "...", 4);
            lcd_getstringsize(label, &pixels, NULL);
            if (pixels <= width)
                break;
        }
        text = label;
    }
    lcd_putsxy(centered ? x + (width - pixels) / 2 : x, y, text);
}

static void page_markers(int count, int selected, int center, int y, fb_data ink, fb_data muted)
{
    int start = center - (count * 9 - 4) / 2;
    for (int page = 0; page < count; ++page)
    {
        lcd_set_foreground(page == selected ? ink : muted);
        lcd_fillrect(start + page * 9, y, 5, page == selected ? 3 : 2);
    }
}

static void flow_poster(const fb_data *art, int phase)
{
    int distance = abs(phase);
    int turn = MIN(distance, PHASE);
    int position = distance <= PHASE ? 85 * distance / PHASE
                                     : 85 + 35 * (distance - PHASE) / PHASE;
    int center = SCENE_WIDTH / 2 + (phase < 0 ? -position : position);
    int width = 108 - 56 * turn / PHASE;
    int start = center - width / 2;
    int skew = 23 * turn / PHASE;
    int gain = 256 - 84 * turn / PHASE - 47 * MAX(0, distance - PHASE) / PHASE;

    for (int x = MAX(0, start); x < MIN(SCENE_WIDTH, start + width); ++x)
    {
        int col = x - start;
        int taper = (phase < 0 ? width - col - 1 : col) * skew / width;
        int top = 8 + 13 * turn / PHASE + taper;
        int bottom = 115 - 3 * turn / PHASE - taper / 2;
        int source_x = col * POSTER_SIZE / width;
        int step = (POSTER_SIZE << 12) / (bottom - top);
        int source_y = 0;
        for (int row = top; row < bottom; ++row, source_y += step)
        {
            fb_data pixel = art[(source_y >> 12) * POSTER_SIZE + source_x];
            scene[row][x] = dim_pixel(pixel, gain);
        }
        int gloss = MIN(15, SCENE_HEIGHT - bottom - 1);
        for (int row = 0; row < gloss; ++row)
        {
            int texture = POSTER_SIZE - 1 - row * 2;
            int reflection = (gloss - row) * gain / gloss / 4;
            scene[bottom + 1 + row][x] = dim_pixel(art[texture * POSTER_SIZE + source_x], reflection);
        }
    }
}

static void draw_flow(const struct gui_synclist *list, int offset)
{
    scene_background(MAG_FLOW_BG);
    int count = list->nb_items;
    int order[] = {-2, -1, 0, 1, 2};
    int slots = (int)ARRAYLEN(order);
    int size = MIN(slots, count);
    int first = (slots - size + 1) / 2;
    for (int i = first + 1; i < first + size; ++i)
    {
        /* Composite the outer covers first and the frontmost cover last. */
        int slot = order[i];
        int j = i;
        while (j > first && abs(order[j-1] * PHASE + offset) < abs(slot * PHASE + offset))
        {
            order[j] = order[j-1];
            --j;
        }
        order[j] = slot;
    }
    for (int i = first; i < first + size; ++i)
    {
        int slot = order[i];
        int index = pager_wrap(list->selected_item + slot, count);
        flow_poster(poster_for(list, index), slot * PHASE + offset);
    }

    lcd_bitmap(scene[0], 0, 0, SCENE_WIDTH, SCENE_HEIGHT);
    lcd_set_foreground(MAG_FLOW_INK);
    caption(list, list->selected_item, 4, 133, SCENE_WIDTH - 8, true);
    page_markers(count, list->selected_item, SCENE_WIDTH / 2, 156, MAG_FLOW_ACCENT, MAG_FLOW_DIM);
}

static void grid_page(const struct gui_synclist *list, int page, int dx, bool labels)
{
    for (int slot = 0; slot < PAGE_ITEMS && page * PAGE_ITEMS + slot < list->nb_items; ++slot)
    {
        int x = 2 + (slot % 4) * 73 + dx;
        int y = 8 + (slot / 4) * 70;
        int index = page * PAGE_ITEMS + slot;
        if (labels)
            caption(list, index, x + 2, y + 46, 65, true);
        else
            square_poster(poster_for(list, index), x + 13, y, 44);
    }
}

static void draw_grid(const struct gui_synclist *list, int offset)
{
    int item = list->selected_item;
    int page = item / PAGE_ITEMS;
    int before = pager.previous < 0 ? item : pager.previous;
    int old_page = before / PAGE_ITEMS;
    int dx = (page == old_page) ? 0 : offset * SCENE_WIDTH / PHASE;
    int old_dx = dx + (dx > 0 ? -SCENE_WIDTH : SCENE_WIDTH);
    scene_background(MAG_GRID_BG);
    grid_page(list, page, dx, false);
    if (dx)
        grid_page(list, old_page, old_dx, false);
    lcd_bitmap(scene[0], 0, 0, SCENE_WIDTH, SCENE_HEIGHT);

    int slot = item % PAGE_ITEMS;
    int highlight_x = 12 + (slot % 4) * 73 + dx;
    int highlight_y = 5 + (slot / 4) * 70;
    if (offset && page == old_page)
    {
        int previous_slot = before % PAGE_ITEMS;
        highlight_x += ((previous_slot % 4) - (slot % 4)) * 73 * abs(offset) / PHASE;
        highlight_y += ((previous_slot / 4) - (slot / 4)) * 70 * abs(offset) / PHASE;
    }
    lcd_set_foreground(MAG_GRID_ACCENT);
    lcd_drawrect(highlight_x, highlight_y, 50, 50);
    lcd_set_foreground(MAG_GRID_INK);
    grid_page(list, page, dx, true);
    if (dx)
        grid_page(list, old_page, old_dx, true);

    int pages = (list->nb_items + PAGE_ITEMS - 1) / PAGE_ITEMS;
    if (pages > 1)
        page_markers(pages, page, SCENE_WIDTH / 2, 155, MAG_GRID_ACCENT, MAG_GRID_DIM);
}

static void draw_deck(const struct gui_synclist *list, int offset)
{
    int selected = list->selected_item;
    scene_background(MAG_DECK_BG);
    const int side = 107;
    const fb_data *front = poster_for(list, selected);
    if (!offset || pager.previous < 0 || pager.previous >= list->nb_items)
        square_poster(front, 8, 17, side);
    else
    {
        const fb_data *back = poster_for(list, pager.previous);
        int shift = offset * side / PHASE;
        for (int y = 0; y < side; ++y)
        {
            int row = y * POSTER_SIZE / side * POSTER_SIZE;
            for (int x = 0; x < side; ++x)
            {
                int column = x - shift;
                const fb_data *art = front;
                if (column < 0 || column >= side)
                {
                    column += column < 0 ? side : -side;
                    art = back;
                }
                scene[17 + y][8 + x] = art[row + column * POSTER_SIZE / side];
            }
        }
    }
    lcd_bitmap(scene[0], 0, 0, SCENE_WIDTH, SCENE_HEIGHT);
    lcd_set_foreground(MAG_DECK_DIM);
    lcd_vline(131, 10, 147);

    const int stride = 25;
    int count = list->nb_items;
    int y = 65 + offset * stride / PHASE;
    int visible = (count > 4) ? 2 : (count - 1) / 2;
    for (int step = -visible; step <= visible; ++step)
    {
        int top = y + stride * step;
        int index = pager_wrap(selected + step, count);
        if (step == 0)
        {
            lcd_set_foreground(MAG_DECK_FOCUS);
            lcd_fillrect(144, top - 3, 148, 22);
            lcd_set_foreground(MAG_DECK_ACCENT);
            lcd_fillrect(144, top - 3, 2, 22);
        }
        lcd_set_foreground(step == 0 ? MAG_DECK_INK : MAG_DECK_SECONDARY);
        caption(list, index, 153, top, 134, false);
    }

    page_markers(count, selected, 61, 141, MAG_DECK_ACCENT, MAG_DECK_DIM);
}
