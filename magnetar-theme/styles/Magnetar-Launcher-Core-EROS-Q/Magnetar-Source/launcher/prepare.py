"""Install Magnetar's root list renderer in a private Rockbox 4.0 source copy."""

from pathlib import Path
import re
import shutil
import sys

from posters import write_header


HERE = Path(__file__).resolve().parent
source = Path(sys.argv[1]).resolve()
gui = source / "apps" / "gui"
list_file = gui / "list.c"
original = list_file.read_text(encoding="utf-8")


def replace_anchor(anchor, replacement):
    global original
    if original.count(anchor) != 1:
        raise ValueError(f"Rockbox list.c does not match the expected source around {anchor!r}")
    original = original.replace(anchor, replacement, 1)


def insert_after(anchor, body):
    replace_anchor(anchor, f"{anchor}\n#ifdef EROS_QN\n{body}\n#endif")


insert_after('#include "statusbar-skinned.h"', '#include "magnetar_pager.inc"')
insert_after('    gui_list->data = data;',
             '''    if (data == &root_menu_)
    {
        pager.selected = -1;
        pager.previous = -1;
        pager.offset = 0;
    }''')
draw_loop = '''    FOR_NB_SCREENS(i)
    {
        if (!skinlist_draw(&screens[i], gui_list))'''
replace_anchor(draw_loop, '''#ifdef EROS_QN
    if (pager_enabled(gui_list))
    {
        pager_draw(gui_list);
        return;
    }
#endif
''' + draw_loop)
insert_after('''    /* Disable the skin redraw callback */
    current_lists = NULL;''', '''    if (action == ACTION_NONE && pager_enabled(lists) && pager.offset)
        gui_synclist_draw(lists);''')
insert_after('    current_lists = lists;',
             '''    if (pager_in_motion(lists) && (timeout > PAGER_INTERVAL || timeout == TIMEOUT_BLOCK))
        timeout = PAGER_INTERVAL;''')

palette_text = (HERE.parent / "DESIGN.md").read_text(encoding="utf-8")
palette = dict(re.findall(r"^  (\w+): '#([0-9A-F]{6})'$", palette_text, re.M))
lines = []
for name, value in palette.items():
    rgb = ", ".join(f"0x{value[offset:offset+2]}" for offset in (0, 2, 4))
    lines.append(f"#define MAG_{name.upper()} LCD_RGBPACK({rgb})\n")
(gui / "magnetar_palette.h").write_text("".join(lines), encoding="ascii")
shutil.copyfile(HERE / "pager.inc", gui / "magnetar_pager.inc")
shutil.copyfile(HERE / "scenes.inc", gui / "magnetar_scenes.inc")
write_header(gui / "magnetar_posters.h")
list_file.write_text(original, encoding="utf-8")
