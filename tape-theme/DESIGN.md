---
version: alpha
name: Night Tape
description: A graphite cassette-deck skin for the Rockbox EROS Q.
colors:
  background: '#121319'
  header: '#1D1E27'
  shell_top: '#3D3F4C'
  shell_bottom: '#252731'
  tape_window: '#101019'
  edge: '#545563'
  text: '#F3EDE5'
  muted: '#AFADBB'
  signal: '#FFC48B'
  warning: '#F4A9A2'
  highlight: '#D8CCD9'
---

## Display

The two spools dominate the playback page. A graphite housing, dark tape window and small amber transport indicator evoke a cassette deck. Keep titles and progress on a separate, flat surface. Menu colors carry over the same amber indicator and remain readable with the native Rockbox list renderer.

## Motion

Use one 24-position WPS subline cycle for both spools. During pause the cycle has no eligible next frame, so the current frame holds on screen. Forward and reverse seek advance through larger angular steps in the appropriate direction using Rockbox's normal seek redraws. Pre-rendered BMP strips keep all artwork self-contained in the theme.

## Typography

Use the UnifontExMono bitmap font for interface labels and multilingual metadata. Use 14-pixel Terminus for numeric readouts and short transport states. Use color, motion and a text status together to distinguish transport states.
