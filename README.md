# MASHINA — FM1 Performance Firmware v1.1

**MASHINA** turns the **M-VAVE FM1** into a six-track synthesizer sound module for **external MIDI keyboards, pad controllers and live performance**. Layer sounds, split a keyboard into zones, shape sounds while performing and recall complete performance setups.

Developed by **Misha Mashina**, based on [JIANT by Juan Ignacio Antonucci (Juan Jiant)](https://github.com/juanjiant-bit/JIANT) and [Felucca](https://github.com/hugelton/Felucca). Free software under **GPL-3.0-only**.

![MASHINA v1.1 — sound engines, live controls and Web Library](docs/mashina-overview.svg?v=1.1-synth)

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
| **Performance monitor** | Hold PLAY to view all six tracks, voice activity and CPU load. Choose an enabled track with ALGORITHM and turn K1 through FULL (44.1 kHz), 22K (22.05 kHz) and 11K (11.025 kHz) once notes have stopped. The F/22/11 footer shows the actual rates of active voices. Reduced rates trade high-frequency detail for playing headroom; the DAC and shared effects remain at their existing rates. |
| **Rate fallback** | Hold HOME → SYSTEM → RATE, K1 (RATE FB). OFF (default) strictly preserves each selected rate; 22K permits 11K voices to step up to 22K only; FULL permits guarded promotion up to FULL. The policy and six requested rates are saved in each project and RESTORE LAST. |
| **Master leveler** | Hold HOME → AUDIO → K4 LEVELER. OFF preserves natural playing dynamics, LITE gently balances loudness, FULL (default) retains the original automatic gain compensation. Peak protection remains active in all modes. |
| **Hands-on MIDI control** | 32 project-specific CC macros, MIDI Learn, sound variation/reset and live channel switching for T1–T3. |
| **128 preset positions** | 32 writable USER (001–032) and 96 read-only factory LIBRARY (033–128). MIDI Program Change 0–127. |
| **27 independent projects** | Each includes all six sound snapshots and its own mixer, MIDI routing, zones, tuning, CC macros, FX QUALITY, EQ, TRACKS (4/6), latched mutes and per-track FULL/22K/11K modes, and RATE FB. Hold REC to enter Live Recall, then press one of the 27 keys. |
| **RESTORE LAST** | ON resumes the last performance, including unsaved sound edits after idle; OFF starts at project 01 (factory startup if empty). Leave FM1 idle before powering off and save important projects explicitly. |
| **Web Library** | Manage USER presets and 27 independent projects; browse factory sounds, stage changes, and export or restore collections and complete device backups. |
| **USB full backup** | Save and restore named complete .MFB backups directly on a powered FAT32 USB stick from GLO → SYSTEM → USB STORAGE; import/export the same files in Web Library. |
| **Live interface** | High-contrast controls, bright active buttons and GLO + OCT− panic shortcut. USB MIDI identity: MASHINA. |

MASHINA focuses on melodic synthesis rather than drum kits or song sequencing. For dedicated finger drumming, use [MASHINA DRUMS](https://github.com/MishaMashinaMM/mashina-drums-fw).

## Shape your performance

Open **GLO → MIX → FX QUALITY** to set K1 DIST, K2 CHORUS, K3 DELAY and K4 REVERB to OFF, LITE or FULL. LITE is useful for dense layered sounds; OFF bypasses an effect globally. Individual track effect amounts remain adjustable. Chorus, delay and reverb use mono effect returns, while the dry tracks retain stereo pan.

Open **GLO → MIX → EQ** to adjust LOW (50 Hz), MID (700 Hz) and HIGH (10 kHz), each ±15 dB, using the vertical bars. K4 switches the EQ on or off. The EQ shapes the final mix, not each track separately. Save your project to retain its settings.

For consistent note dynamics when playing chords or layers, hold **HOME → AUDIO** and use **K4 LEVELER**: OFF disables automatic gain compensation, LITE applies gentler compensation (approximately −3 to +2 dB), and FULL retains the original behavior (approximately −9 to +6 dB). The peak limiter and soft clipper remain active. Exit with HOME to retain the global setting across restarts; loading a project does not change it. BPM LOCK is now on MIDI, K4.

For dense layers, choose 22K or 11K on the tracks where a reduced-rate tonal character is acceptable. RATE FB controls pitch/spectral guards, not a CPU-load-driven quality change. A higher permitted rate is used only when a guard requires it; higher rates may reduce available polyphony. Actual voice cost and effects determine capacity, so no fixed polyphony increase is guaranteed.

## Presets and projects

The [Web Library](https://mishamashinamm.github.io/mashina-fm1-fw/web-library/) manages 32 editable USER presets, 96 read-only factory sounds and 27 independent projects. Many factory sounds are named after philosophers and thinkers.

Each project stores all six sounds, including edits, plus mixer, MIDI routing (including CC88–90 overrides), TRACKS (4/6), latched mutes, zones, velocity, tuning, delay, CC macros, FX QUALITY, EQ and per-track FULL/22K/11K modes, and RATE FB. Momentary SOLO is not saved.

Saving a project never requires saving sound edits as a USER preset first. Changes to a preset do not alter a saved project; an asterisk identifies a sound differing from its source preset.

### Complete backups over USB

Save or load directly on FM1 without a computer or reboot. Use a backed-up FAT32 stick with a **MASHINA** folder at its root, connected via powered USB OTG. Disconnect the computer, stop playing and release the keys.

**Save on FM1**

1. Open **GLO → SYSTEM → USB STORAGE**, press OCT+, select **SAVE BACKUP** with PRESETS and press OCT+.
2. Set the name in NAME BACKUP (default **BACK**, up to eight uppercase letters, digits, hyphens or underscores). Use the keys or K1 (cursor) and K2 (character). Press OCT+ to save; OCT− cancels.
3. Wait for **BACK.MFB SAVED** (or the chosen filename). The file is saved in MASHINA. **An existing same-name .MFB is replaced without warning.** Other names remain intact.

The stick needs contiguous free space for a complete new copy and a free directory entry for a new name. Keep power connected until saving is complete. [USB backup save guide](docs/usb-backup-save.md).

**Load on FM1**

1. Use a .MFB saved by the FM1, or create one in [Web Library](https://mishamashinamm.github.io/mashina-fm1-fw/web-library/): in BACKUP, save or choose a complete backup and select **Export USB Backup (.MFB)**. Copy it to the MASHINA folder.
2. On USB STORAGE, press OCT+, select **LOAD BACKUP** with PRESETS and press OCT+. Turn PRESETS to select a file (orange outline), then OCT+ to load and OCT+ again to confirm. OCT− cancels.
3. Wait for **BACKUP VERIFIED**. To return to USB computer/MIDI device mode, press OCT− on USB STORAGE, unplug the adapter when prompted, then press OCT− again.

Both methods cover all 27 projects, all 32 USER slots (including empty slots), global settings and the unsaved live performance. Factory sounds and Bluetooth pairings are not in the backup. Web Library can open .MFB files and save them as JSON. Keep a separate known-good backup; never interrupt a save or restore. [USB backup restore guide](docs/usb-backup-restore.md).

### Latest v1.1 update

Fixed reduced-rate FM6 noise and unexpected attenuation, BRASS resonator overflow, VOICE/WORDS formant interpolation and NOISE colour-filter overflow. All ten melodic engines are now tested across 89 factory sounds and all three rates in 1,068 automated audio cases. Physical testing confirmed 22K factory presets, stable 11K playback and USB restoration into clean project slots. The latest update adds direct USB backup saving, verified writes, the eight-character backup name editor and a responsive framed save/load interface. Save/load and the partial-redraw navigation were tested successfully on FM1.

## Install or try in a browser

Use the [FM1 web installer](https://mishamashinamm.github.io/mashina-fm1-fw/webapp/installer/), [emulator](https://mishamashinamm.github.io/mashina-fm1-fw/emu/) or [web editor](https://mishamashinamm.github.io/mashina-fm1-fw/webapp/editor/). Read the [User Manual](https://mishamashinamm.github.io/mashina-fm1-fw/manual/) in English, Serbian, Spanish, Russian, Japanese or Hindi.

**Back up before updating.** First installation of the 27-project layout from the old A–D layout or another firmware clears incompatible USER presets, projects, settings, Bluetooth pairings and the unsaved session. Use the [legacy Web Library](https://mishamashinamm.github.io/mashina-fm1-fw/web-library/legacy-library.html) with the old firmware before flashing. Old full-device and project backups are not compatible; keep the old backup separately. Compatible flat-project updates retain data. Keep the FM1 powered until initialization finishes.

**Current version:** v1.1. [Release notes and downloadable firmware](https://github.com/MishaMashinaMM/mashina-fm1-fw/releases/tag/v1.1).

## Credits and licensing

**MASHINA:** Misha Mashina.

**Bluetooth MIDI:** based on [Melodee / Optimist](https://github.com/keremimo/melodee).

**JIANT:** Juan Ignacio Antonucci (Juan Jiant) — [source repository](https://github.com/juanjiant-bit/JIANT) and [project/manual](https://juanjiant-bit.github.io/JIANT/).

**Felucca:** Hügelton Instruments, including Leo Kuroshita and other contributors. Additional credits are preserved in source headers, firmware ABOUT information and bundled license notices.

Distributed under **[GPL-3.0-only](LICENSE)**. Original author credits and third-party licenses are retained.
