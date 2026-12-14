---
version: alpha
name: Classic Blue
description: An iPod classic–inspired theme for the EROS Q native Rockbox build.
colors:
  paper: '#F7FAFD'
  ink: '#172735'
  muted: '#506475'
  rule: '#ADBAC6'
  silver_top: '#F7FAFD'
  silver_bottom: '#C1CDDA'
  blue: '#1959AD'
  blue_top: '#2773CD'
  blue_bottom: '#154B9C'
  lock: '#80382B'
---

## Layout

Classic Blue uses a shallow silver status bar, a pale 320×240 surface and blue gradient selection. The playback view shows the cover on the left and the song, artist and album on the right. A wide bottom rail shows elapsed and remaining time. The remaining time briefly changes to the volume in dB after a volume key press.

## Typography and artwork

Use UnifontExMono with added line spacing to keep native lists readable and retain Chinese glyphs. Compact numeric readouts use the Latin portion of Terminus. Missing album artwork becomes an original blue record illustration. Align real covers and the fallback to the same frame.

## Interaction and runtime

Keep Rockbox's normal menus, scroll behavior, button mappings and softlock. A changing transport glyph distinguishes playing, paused and seeking. The native skins use built-in settings and tags. `build.py` reads the palette above and regenerates the CFG, WPS, SBS and bitmap assets.
