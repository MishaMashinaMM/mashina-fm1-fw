# MASHINA — FM1 Performance Firmware v1.0

**MASHINA** turns the **M-VAVE FM1** into a six-track synthesizer sound module for **external MIDI keyboards, pad controllers and live performance**. Layer sounds, split a keyboard into zones, shape sounds while performing and recall complete performance setups.

Developed by **Misha Mashina**, based on [JIANT by Juan Ignacio Antonucci (Juan Jiant)](https://github.com/juanjiant-bit/JIANT) and [Felucca](https://github.com/hugelton/Felucca). Free software under **GPL-3.0-only**.

![MASHINA v1.0 — sound engines, live controls and Web Library](docs/mashina-overview.svg?v=1.0-synth)

### MASHINA online

[Project homepage](https://mishamashinamm.github.io/mashina-fm1-fw/) · [Play in emulator](https://mishamashinamm.github.io/mashina-fm1-fw/emu/) · [FM1 web installer](https://mishamashinamm.github.io/mashina-fm1-fw/webapp/installer/) · [Web editor](https://mishamashinamm.github.io/mashina-fm1-fw/webapp/editor/) · [Web Library](https://mishamashinamm.github.io/mashina-fm1-fw/web-library/) · [User manual](https://mishamashinamm.github.io/mashina-fm1-fw/manual/)

## MASHINA offers:

| Feature | What's included |
| --- | --- |
| **10 melodic sound engines** | ANALOG, PHASE (phase distortion), LOFI, VOICE, WHEEL (tonewheel organ), NOISE, FM6 (six-operator FM), INDUSTRIAL, BRASS and ATMOS. |
| **Six-track MIDI performance** | Assign MIDI receive channels 1–16 independently; share channels to layer sounds. Choose four or six active tracks and route MIDI to tracks 1–4, 1–6 or the selected track. |
| **Dynamic polyphony** | Available voices adapt to the selected sounds, quality modes, layers, effects and processing load, making better use of lighter sounds in layered performances. Two cores at 320 MHz are the factory default. |
| **Bluetooth MIDI** | Connect up to two compatible controllers alongside wired TRS MIDI. Bluetooth prepares itself during startup; RADIO ON/OFF and SCAN are controlled in GLO → SYSTEM → BLUETOOTH. Remembered controllers reconnect automatically when RADIO is ON. |
| **Keyboard splits and velocity layers** | Independent note and velocity zones per track; fixed velocity OFF or 1–127, transpose ±36 semitones, fine tuning ±50 cents and note delay 0–50 ms. |
| **Sound shaping** | Engine-specific EDIT, envelopes, LFO, modulation, scales, chords and arpeggios. |
| **Effects and EQ** | Distortion, chorus, delay and reverb with independent global OFF / LITE / FULL quality settings and individual track sends. Three-band EQ shapes the complete mix, including effects; a master DJ Filter is available on MIXER. Track pan and stereo/mono analog output remain available. |
| **Performance monitor** | Hold PLAY to view all six tracks, voice activity and CPU load. Select a track with ALGORITHM; turn K1 left for FULL or right for 22K when the track is silent. Available for all ten engines, including VOICE with WORDS. Use FULL for the original sound or 22K for more playing headroom and a potentially different tonal character. SAVE PROJECT stores these choices alongside FX quality, EQ, track count, mutes, levels and MIDI routing for each A–D section. |
| **Master leveler** | Hold HOME → AUDIO → K4 LEVELER. OFF preserves natural playing dynamics, LITE gently balances loudness, FULL (default) retains the original automatic gain compensation. Peak protection remains active in all modes. |
| **Hands-on MIDI control** | 32 project-specific CC macros, MIDI Learn, sound variation/reset and live channel switching for T1–T3. |
| **128 replaceable presets** | 32 USER (001–032) and 96 LIBRARY (033–128), with a complete melodic factory bank. MIDI Program Change 0–127. |
| **8 projects × 4 sections (A–D)** | Each section references up to six preset slots and saves its own mixer, MIDI routing, zones, tuning, CC macros, FX QUALITY, EQ, TRACKS (4/6), latched mutes and per-track FULL/22K modes. Recall A–D with REC + FX / SEL / ENV / LFO. |
| **RESTORE LAST** | Resume your latest saved performance setup. Leave FM1 idle before powering off and save important sounds and projects explicitly. |
| **Web Library** | Drag, multi-select, swap, rename and replace sounds and projects. Save collections or complete performance backups and restore them when needed. |
| **Live interface** | High-contrast controls, bright active buttons and GLO + OCT− panic shortcut. USB MIDI identity: MASHINA. |

MASHINA focuses on melodic synthesis rather than drum kits or song sequencing. For dedicated finger drumming, use [MASHINA DRUMS](https://github.com/MishaMashinaMM/mashina-drums-fw).

## Shape your performance

Open **GLO → MIX → FX QUALITY** to set K1 DIST, K2 CHORUS, K3 DELAY and K4 REVERB to OFF, LITE or FULL. LITE is useful for dense layered sounds; OFF bypasses an effect globally. Individual track effect amounts remain adjustable. Chorus, delay and reverb use mono effect returns, while the dry tracks retain stereo pan.

Open **GLO → MIX → EQ** to adjust LOW (50 Hz), MID (700 Hz) and HIGH (10 kHz), each ±15 dB, using the vertical bars. K4 switches the EQ on or off. The EQ shapes the final mix, not each track separately. Save your project to retain its settings.

For consistent note dynamics when playing chords or layers, hold **HOME → AUDIO** and use **K4 LEVELER**: OFF disables automatic gain compensation, LITE applies gentler compensation (approximately −3 to +2 dB), and FULL retains the original behavior (approximately −9 to +6 dB). The peak limiter and soft clipper remain active. Exit with HOME to retain the global setting across restarts; loading a project does not change it. BPM LOCK is now on MIDI, K4.

## Presets and projects

The [Web Library](https://mishamashinamm.github.io/mashina-fm1-fw/web-library/) lets you arrange the 32 USER and 96 LIBRARY sounds, import and export JSON collections, and manage eight projects with A–D sections. Many factory sounds are named after philosophers and thinkers.

Each A–D section saves its own performance setup: preset references, track levels and pan, active track count (4/6), latched mutes and MIDI routing (GLO → MAP, including CC88–90 overrides), note/velocity zones, fixed velocity, transpose, fine tuning, note delay, CC macros, all four FX QUALITY settings (OFF / LITE / FULL), the three EQ gains and EQ ON/OFF, and each track's FULL/22K mode. LOAD and LIVE RECALL restore these settings together; momentary SOLO is not saved.

Projects reference numbered sound slots rather than embedding edited sounds. Save sound edits to USER before saving a project. Replacing a referenced slot changes the sound in every project that uses it.

## Install or try in a browser

Use the [FM1 web installer](https://mishamashinamm.github.io/mashina-fm1-fw/webapp/installer/), [emulator](https://mishamashinamm.github.io/mashina-fm1-fw/emu/) or [web editor](https://mishamashinamm.github.io/mashina-fm1-fw/webapp/editor/). Read the [User Manual](https://mishamashinamm.github.io/mashina-fm1-fw/manual/) in English, Serbian, Spanish, Russian, Japanese or Hindi.

**Back up before updating.** Installing from another firmware or an incompatible older version clears saved data. Compatible updates retain supported data, but old drum sounds are no longer playable, and projects referencing replaced factory positions may sound different. Do not blindly restore an older complete backup; restore compatible melodic sounds and check your projects. Keep FM1 powered until it finishes starting.

**Current version:** v1.0.

## Credits and licensing

**MASHINA:** Misha Mashina.

**Bluetooth MIDI:** based on [Melodee / Optimist](https://github.com/keremimo/melodee).

**JIANT:** Juan Ignacio Antonucci (Juan Jiant) — [source repository](https://github.com/juanjiant-bit/JIANT) and [project/manual](https://juanjiant-bit.github.io/JIANT/).

**Felucca:** Hügelton Instruments, including Leo Kuroshita and other contributors. Additional credits are preserved in source headers, firmware ABOUT information and bundled license notices.

Distributed under **[GPL-3.0-only](LICENSE)**. Original author credits and third-party licenses are retained.
