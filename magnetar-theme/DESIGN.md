---
version: alpha
name: Magnetar
description: A compact observatory-style music interface for the EROS Q.
colors:
  background: '#0B1121'
  panel: '#121C32'
  grid: '#243351'
  text: '#F0F4FF'
  muted: '#ACBAD8'
  signal: '#78F5E0'
  orbit: '#A89AFF'
  alert: '#FFC39F'
  flow_bg: '#050608'
  flow_ink: '#F0F3F8'
  flow_accent: '#84DFFF'
  flow_dim: '#364255'
  grid_bg: '#E4EBF2'
  grid_ink: '#192434'
  grid_accent: '#235DBB'
  grid_dim: '#95A3B5'
  deck_bg: '#141C21'
  deck_ink: '#F5F1E7'
  deck_accent: '#F9BD72'
  deck_dim: '#40515A'
  deck_secondary: '#B5C2C7'
  deck_focus: '#283943'
---

## Overview

Magnetar treats the 320×240 screen as a small instrument panel. The playback page gives equal weight to artwork and track information. Its fallback artwork uses luminous magnetic-field curves around a single pulse. The playhead advances along a ruled timeline. The same header and illuminated rules frame Rockbox's native menus.

## Typography

Use the 16-pixel Unifont family for menu items, track titles and metadata so that Chinese library entries remain readable. Use 14-pixel Terminus for numeric readouts. The small Magnetar wordmark is rendered into the backdrops with spaced bold letters.

## Layout

Use 16-pixel side margins. Reserve a fixed 104×104 cover area. Keep the playback timeline, timestamps and transport status in fixed slots. The menu reserves distinct header, list and footer areas so long entries and scrolling stay within the list.

On the pager build, the native root menu uses a 220×98 card centered in the list viewport. The sides reveal the neighboring cards. A line glyph and localized label identify each destination. The page ticks and current position remain underneath the card, clear of the footer. Child screens keep Rockbox's list layout.

Flow uses a near-black stage with square artwork, angled side covers and short reflections. Grid puts each shortcut in a pale 4×2 album wall with an animated blue selection. Deck shows the artwork beside a darker vertical list with a warm selection rail. Use the same artwork and real localized Rockbox labels in all three. Each skin extends its foreground and background colors into the native child menus.

## Interaction

Rockbox owns navigation, screen locking and playback. Keep its list scrollbar visible and pair color with text or shape for playback state, battery and lock indications. Accent colors identify active signals and the current selection. Missing album art gets the magnetic-field illustration, and missing track tags fall back to the filename or album information.

Pager animation lasts about 200 milliseconds and eases out as the selection settles. Keep processing wheel and confirmation events while it runs. Magnetar Calm keeps the original pager layout and jumps straight to the selected card.

## Runtime mapping

`build.py` owns theme generation. Its palette produces RGB565-friendly BMP backdrops, WPS and SBS foreground values, and menu color settings in the theme CFG. The generated Rockbox skin files define viewports and preserve the normal firmware keymap.

`launcher/prepare.py` derives the firmware palette from the same values. `launcher/pager.inc` replaces root-menu painting for the Magnetar skins. Rockbox's native menu handlers still own ordering, selection, playback, context actions and softlock.
