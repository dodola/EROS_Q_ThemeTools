"""Stage the existing CrankLab embedded runtime for a Rockbox plugin build."""

from argparse import ArgumentParser
from pathlib import Path
import shutil


def replace_once(path, old, new):
    text = path.read_text(encoding="utf-8")
    if text.count(old) != 1:
        raise SystemExit(f"Unexpected upstream source in {path}: {old}")
    path.write_text(text.replace(old, new), encoding="utf-8")


def copy_files(source, destination, names):
    destination.mkdir(parents=True, exist_ok=True)
    for name in names:
        shutil.copy2(source / name, destination / name)


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("cranklab", type=Path, help="CrankLab outputs/ue5-playdate directory")
    parser.add_argument("stage", type=Path, help="new staging directory on the build host")
    args = parser.parse_args()
    source, stage = args.cranklab.resolve(), args.stage.resolve()
    stage.mkdir()

    runtime = source / "runtime"
    core = stage / "runtime/src"
    sources = ("display", "file", "geometry", "graphics", "import", "input", "menu",
               "modules", "pdx", "sdkmenu", "sound", "sprite", "system", "audio_stream")
    copy_files(runtime / "src", core,
               [f"pd_{name}.c" for name in sources] +
               [f"pd_{name}.h" for name in ("audio_stream", "geometry", "pdx", "runtime", "sprite")])
    shutil.copytree(runtime / "vendor/lua", stage / "lua")
    zlib = runtime / "deps/zlib"
    zlib_names = ("adler32.c", "crc32.c", "crc32.h", "inflate.c", "inflate.h", "inftrees.c",
                  "inftrees.h", "inffast.c", "inffast.h", "inffixed.h", "uncompr.c", "zlib.h",
                  "zutil.c", "zutil.h", "gzguts.h", "LICENSE")
    copy_files(zlib, stage / "zlib", zlib_names)
    shutil.copy2(zlib / "zconf.h.in", stage / "zlib/zconf.h")

    embedded = source / "esp32"
    stage_src = stage / "esp32/src"
    copy_files(embedded / "src", stage_src, ("micro_runtime.c", "pdz_micro.c"))
    copy_files(embedded / "include", stage / "include", ("core_memory.h", "micro_runtime.h", "save_identity.h"))
    copy_files(embedded / "include/SDL2", stage / "include/SDL2", ("SDL.h",))
    sdl = stage / "include/SDL2/SDL.h"
    sdl.write_text('#ifdef CRANKLAB_SYSTEM_SDL\n#include_next <SDL2/SDL.h>\n#else\n'
                   + sdl.read_text(encoding="utf-8") + '\n#endif\n', encoding="utf-8")

    micro = stage_src / "micro_runtime.c"
    replace_once(micro, "#include <esp_heap_caps.h>",
                 '#include <malloc.h>\n#include "cranklab_host.h"')
    replace_once(micro, "heap_caps_get_allocated_size", "malloc_usable_size")
    replace_once(micro, "ESP32 currently supports Lua PDX; native ARM games need a larger platform.",
                 "This runtime requires a Lua PDX game")
    replace_once(micro, '    char save[512];snprintf(save,sizeof(save),"/littlefs/saves/%s",component);\n'
                 '    mkdir("/littlefs/saves",0755);',
                 '    char save[512];\n'
                 '    if (!cranklab_save_directory(save, sizeof(save), component)) {\n'
                 '        pd_host_fail("Save directory path is too long"); return 0;\n'
                 '    }')
    replace_once(micro, "    lua_gc(L,LUA_GCSTEP,8);", "    pd_sound_update(L);\n    lua_gc(L,LUA_GCSTEP,8);")
    replace_once(micro, "float micro_refresh_rate(void) { return g_pd.refresh_rate; }",
                 "float micro_refresh_rate(void) { return g_pd.refresh_rate; }\n"
                 "int cranklab_display_inverted(void) { return g_pd.inverted; }\n"
                 "int cranklab_display_scale(void) { return g_pd.display_scale; }\n"
                 "int cranklab_display_flip_x(void) { return g_pd.display_flip_x; }\n"
                 "int cranklab_display_flip_y(void) { return g_pd.display_flip_y; }\n"
                 "void cranklab_abandon_game(void) { g_pd.running = 0; micro_stop(); }")
    pdz = stage_src / "pdz_micro.c"
    replace_once(pdz, '#include "../../runtime/src/pd_pdx.c"',
                 '#include "../../runtime/src/pd_pdx.c"\n#include "cranklab_host.h"')
    replace_once(pdz, '    if(!shared_corelibs) shared_corelibs=pdz_load("/littlefs/CoreLibs.pdz");',
                 '    const char *path = cranklab_corelibs_path();\n'
                 '    if (!shared_corelibs && path) shared_corelibs = pdz_load(path);')

    replace_once(core / "pd_file.c", "    if (!found) { lua_pushnil(L); return 1; }\n    return 1;",
                 "    if (!found) { lua_pushnil(L); return 1; }\n"
                 "    /* FAT directory enumeration order varies with the order files were copied. */\n"
                 "    lua_getglobal(L, \"table\");\n"
                 "    lua_getfield(L, -1, \"sort\");\n"
                 "    lua_remove(L, -2);\n"
                 "    lua_pushvalue(L, result);\n"
                 "    lua_call(L, 1, 0);\n"
                 "    return 1;")


if __name__ == "__main__":
    main()
