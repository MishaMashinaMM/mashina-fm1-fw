# MASHINA — FM1 Performance Firmware User Manual

MASHINA turns the M-VAVE FM1 into a **six-track sound module for external MIDI keyboards, pads and controllers**. This guide explains how to select sounds, route MIDI, build splits and layers, shape synthesizer sounds, and save your live setup.

## 1. Getting around the FM1

| Control | What it does |
| --- | --- |
| **HOME** | Return to the home/sound view. **Hold HOME** to open the settings menu. |
| **GLO** | Mixer, MIDI zones, tuning, sends, global EQ and system settings. |
| **EDIT** | Edit the selected track's sound engine. |
| **ENV** | Envelope and modulation destinations. |
| **LFO** | LFO, modulation and motion controls. |
| **FX** | Track effects and global effect buses. |
| **SCL / ARP** | Scale/chord and arpeggiator settings. |
| **SAVE** | Store sounds, presets and projects; manage the library. |
| SEQ | Not used for song sequencing or drum mapping. |
| PLAY | Hold to open the performance monitor. |
| **REC** | Live MIDI CC macros, up to 32 per project. |
| **ALGORITHM** | Select a track (except on pages where it has a dedicated action). |
| SELECT | Browse pages in the current section. |
| **K1–K4** | Edit the four corresponding controls, where available. |
| **PRESETS** | Browse sounds, except when a page gives it another role. |
| **OCT− / OCT+** | Change the FM1 keyboard's playing octave. Together they reset the octave offset. |

On most sections, **press a section button once** to open it, turn **SELECT** to browse pages, and turn the relevant **K** knob to edit a displayed value. The currently selected track is shown in the interface. Settings changed on a track normally take effect immediately; **save your project** to keep them.

### Settings menu

**Hold HOME**, then turn **SELECT** to navigate between groups. The menu pages are:

| Page | Controls |
| --- | --- |
| **SCREEN** | Scope, screen sleep, **AUDIO OUT (STEREO / MONO)**, scale LEDs |
| **AUDIO** | Speaker EQ, active tracks (4/6), load, **LEVELER** |
| **MIDI** | MIDI output, MIDI Learn, clear learned controls, **BPM LOCK** |
| **USB** | USB audio, USB level |
| **CONTROLS** | Hold time, knob speedup, FX latch, calibration |
| **RATE** (SYSTEM tab) | RATE FB (OFF / 22K / FULL) |
| **SYSTEM** | Restore last, CPU cores, CPU clock, ABOUT |

Panel buttons stay fully bright while active or held, and glow steadily at a lower level otherwise. Keyboard note, scale and map indications remain functional.

Use the displayed K knob to adjust a setting. HOME exits the menu. **LEARN CLEAR** removes MIDI mappings; confirm only if you intend to erase them.

**AUDIO OUT (K3 on SCREEN):** choose **STEREO** for the normal stereo output or **MONO** to hear the combined left and right signals on both analog channels. USB audio stays stereo when using its stereo mode. The choice is remembered. Active controls use a fixed bright LED indication; LED glow is no longer adjustable.

**LEVELER (K4 on AUDIO):** OFF disables automatic gain compensation, preserving natural note and chord dynamics. LITE applies gentle compensation (approximately −3 to +2 dB); FULL (default) retains the original behavior (approximately −9 to +6 dB). All modes retain peak limiting and soft clipping, so very loud chords may still be attenuated. The setting takes effect during playback. Exit with HOME to save it globally across restarts; it is not saved per project. **BPM LOCK** is now K4 on MIDI.

**RESTORE LAST (SYSTEM):** when enabled, FM1 remembers your latest eligible performance setup, including mixer, EQ, FX QUALITY, TRACKS (4/6), latched mutes, MIDI routing, per-track FULL/22K/11K modes and RATE FB, tuning, timing and macros, after you stop playing and leave it idle. Give it time to save before switching off; it does not save every adjustment immediately. Sound edits are included in the restored session. With RESTORE LAST OFF, project 01 is loaded at startup (factory startup sounds if empty). Save important projects explicitly. RESTORE LAST is not a substitute for a complete backup.


## 2. External MIDI and the six-track mixer

Connect a compatible USB or TRS MIDI source. Open **GLO → MIX → MIXER**.

| Control | Function |
| --- | --- |
| **K1** | Receive (RX) MIDI channel for the selected track, **1–16** |
| **K2** | Track volume |
| **K3** | Track pan |
| **K4** | Not assigned on MIXER |
| **PRESETS** | Master DJ Filter, on MIXER only |

Use **ALGORITHM** to select T1–T6. Tracks may share a MIDI channel: this is how you layer several instruments from one keyboard. You can set RX channels for T5/T6 even when only four tracks are active.

Select the active track count under **HOME (hold) → AUDIO → TRACKS**.

### MIDI routing modes

Open **GLO → SYSTEM → ROUTE**:

- **1-4** — route incoming MIDI to matching assigned channels on tracks 1–4.
- **1-6** — route to matching channels on tracks 1–6 (subject to active track count).
- **SEL** — play the currently selected track.

For example, set T1 and T2 both to **RX 1**, use **ROUTE = 1-6**, and send notes on MIDI channel 1. Both tracks respond, each with its own sound and pan. Save the project to retain assignments.

### Note and velocity zones

Open **GLO → MIX → ZONES**. For each selected track:

| Knob | Value | Range |
| --- | --- | --- |
| **K1** | MIN — lowest accepted MIDI note | 0–127 |
| **K2** | MAX — highest accepted MIDI note | 0–127 |
| **K3** | VMN — lowest accepted velocity | 1–127 |
| **K4** | VMX — highest accepted velocity | 1–127 |

Both endpoints are inclusive. **Non-overlapping note ranges** create keyboard splits. **Overlapping note ranges** make layers. Different velocity ranges create soft/hard playing layers.

Example: Give T1 the lower keyboard range and T2 the upper range, while both use RX 1. Or give both the same note range with T1 velocity 1–80 and T2 velocity 81–127.

**Important:** Zones filter incoming **external** MIDI; the FM1's built-in mini-keyboard still addresses only the selected track. Zones are evaluated before transposition.

### Per-track transpose, fine tuning and timing

Open **GLO → MIX → TUNING**:

- **K1 TRN:** −36 to +36 semitones (three octaves in either direction).
- **K2 FINE:** −50 to +50 cents (subtle detuning).
- **K3 DLY:** universal per-track note-onset delay, 0–50 ms, on every track.
- **K4 VEL:** OFF or fixed playing velocity 1–127.

**Fixed velocity:** on **GLO → MIX → TUNING**, select a track with ALGORITHM and turn K4. OFF preserves the original playing dynamics; 1–127 makes every accepted note play at that velocity. The ZONES VMN/VMX limits still use the incoming velocity, so velocity splits work as before. For example, set VMN to 100 and VEL to 80: only hard strikes (100–127) trigger the track, but each plays at 80. Works on all melodic engines, independently for all six tracks. The FM1 keybed also uses the selected fixed velocity. Save the project section to keep the setting; older projects open with VEL OFF. Use current MASHINA firmware when restoring projects or backups containing fixed velocity.

Use TRN to shift one layer up or down and FINE to thicken two sounds played in unison. A note already sounding keeps its current pitch when TRN changes; later notes use the new tuning. Note Off and sustain still release the correct voices.

### Bluetooth MIDI controllers

During power-on, **BLUETOOTH INIT** is normal. Wait until the main screen appears. Enable Bluetooth MIDI mode on your controller, then open **GLO → SYSTEM → BLUETOOTH**. Turn K1 right for RADIO ON, K2 right to scan, K3 to select a device and K4 right to connect. When LINKED appears, play normally. Repeat for a second controller. K2 left stops scanning; K4 left disconnects the selected device; K1 left switches Bluetooth off. The setting and paired devices are remembered, and devices reconnect automatically when RADIO is ON. Wired TRS MIDI can be used alongside Bluetooth. If RESTART FOR BT appears, restart FM1.


## 3. Sound engines and polyphony

Select the track, choose a sound/engine with the preset controls, then open **EDIT**. Turn **SELECT** to access the available EDIT pages; K1–K4 adjust the labels shown on each page. Use ENV, LFO, FX, SCL and ARP for further shaping.

### Melodic sound engines

These engines are available alongside MASHINA's additions. Each has its own factory presets and EDIT parameters.

| Engine | Sound and main controls |
| --- | --- |
| **ANALOG** | Classic subtractive sounds: warm basses, sharp leads, plucks and pads. Mix oscillators, detune them, then use drive and the filter for tone shaping. |
| **PHASE** | Phase-distortion synthesis for brassy stabs, glassy bells, resonant keys and growling bass. DCW and its envelope reshape the waveform while the note plays. |
| **LOFI** | Chip-style tones, wave-table sounds and bytebeat textures, from clean pulse leads to gritty game-console effects. Explore CHIP, WAVE, DUTY, sweep and bit reduction. |
| **VOICE** | Sung vowels, choirs, speech-like leads and robot-voice sounds. VOWEL, VOWEL2 and TALK move between formants; some presets articulate words. |
| **WHEEL** | Tonewheel-style additive organ with drawbar registrations, percussion, key click, drive and rotary-speaker color. Useful for organs, reedy bass and sustained chords. |
| **NOISE** | Filtered noise, crackles, wind, rain, metallic hits and retro shift-register effects. MODE chooses the noise character; COLOR, FREQ and PEAK shape the result. |
| **FM6** | Six-operator FM for electric pianos, bells, mallets, basses, complex pads and digital leads. Choose factory patches first; algorithms and operator envelopes provide deeper editing. |


### Additional MASHINA melodic engines

**ATMOS — moving pads and evolving textures.** Start with **KANT** for a subtle layered pad, **BURKE** for slow swells or **JEFFERSON** for a brighter texture. Its basic EDIT controls include **WAVE** (oscillator shape), **MORPH**, **DENSITY**, **DRIFT**, **CUT**, **RES**, **TEXTURE** and **SHIMMER**. The additional **BREATH** control adds volume movement, **MOTION** sets its pace, **FLOW** moves the tone over time and **SPREAD** separates the oscillators. Increase these gradually to keep stacked chords clear.

**BRASS — playable synthetic sax, horn and trumpet.** This engine is intentionally electronic rather than a realistic acoustic imitation. **TYPE** sweeps between sax-like (**0**) and trumpet-like (**127**) character, with hybrid sounds between them. **PRESS** changes playing intensity, **BUZZ** adds a reed/lip-like edge, **BREATH** adds air, and **BODY/FORMNT** control resonant color. Use **GROWL** for rougher tone and **ATTACK** for the start of a note. A third EDIT page provides **FAT**, **GRIND**, **METAL** and **CRUSH** for detuned or aggressive synthetic brass. Try **HUME**, **DIDEROT** or **HOLBACH** as starting points.

**INDUSTRIAL — powerful melodic basses and leads.** **WAVE** chooses the main oscillator; **FAT** thickens it, **GRIND/METAL/CRUSH** add increasingly hard-edged color, and **FEED** introduces additional grit. **CUT/RES** shape the filter. On the third EDIT page **WAVE2**, **MIX**, **SUB** and **MODE** combine a second oscillator and low-end weight. For tight bass begin with **PASCAL** or **NEWTON**; for sharp leads try **CAVENDISH** or **LOCKE**.

**Dynamic polyphony:** All tracks share the available voices. The number depends on sounds, layers, effects and releases. Even presets within the same engine can have different polyphony. POLY and UNISON also have different voice limits. Use the factory default of two cores at 320 MHz for dense layers; shorten releases or reduce layers if notes are cut off.

### Factory sounds in v1.0

The 96 factory LIBRARY sounds cover all ten melodic engines. Many presets are named after philosophers and thinkers.


## 4. Performance monitor and sound quality

Hold **PLAY** to open PERFORMANCE. All six tracks show their preset, engine, requested quality mode, held/active voices (H/V) and CPU load. T5 and T6 show OFF in four-track mode. Turn **ALGORITHM** to select an enabled track (the orange marker); this does not change the track you were editing. Release all notes and wait for their sound to fade, then turn **K1** to step through **FULL** (44.1 kHz), **22K** (22.05 kHz) and **11K** (11.025 kHz). Turn left for higher quality and right for lower rates. All ten melodic engines support these rates. The F/22/11 footer counts actual full-, half- and quarter-rate active voices. Tap PLAY or another section button to leave the monitor.

FULL preserves the original sound; 22K and 11K reduce engine work and can change the high-frequency detail, aliasing and tone. The DAC, control tick and shared FX sample rate stay unchanged. If notes are cut, reduce the rate on demanding tracks, and then the FX quality or EQ if necessary. The polyphony increase depends on the sounds, rates, effects and CPU load, not a fixed number.

**Rate fallback (RATE FB):** hold HOME, choose the SYSTEM tab's RATE page with SELECT, then use K1.

| Setting | Behavior |
| --- | --- |
| **OFF** (default) | Strict: every voice stays at its selected rate, even if high notes or rich harmonics introduce aliasing. |
| **22K** | An 11K voice may rise to 22K when its engine's pitch/spectral guard requires it. Never rises from 11K or 22K to FULL. |
| **FULL** | Guarded 11K voices may rise to 22K or FULL; guarded 22K voices may rise to FULL. |

A permitted promotion is conditional, not automatic: it depends on actual oscillator frequencies/engine-specific spectral guards, not CPU pressure. Several reduced-rate engines do not promote based on pitch. The monitor row still shows the requested rate; F/22/11 shows the actual rates after rendering. SAVE PROJECT and LOAD/LIVE RECALL retain all six selected rates and RATE FB with the project; RESTORE LAST remembers the unsaved settings after idle. Momentary SOLO is not saved.

MASHINA is a melodic synthesizer. For drum kits and finger drumming, use [MASHINA DRUMS](https://github.com/MishaMashinaMM/mashina-drums-fw).

## 5. MIDI CC macros and MIDI Learn

Press **REC** to open MASHINA's project-specific macro table. A project can store **32 mappings** from external MIDI CC/channel messages to track/engine parameters.

### Create a macro

1. Press **REC**, then **OCT+** to add a mapping.
2. Send a MIDI CC from your external controller. Its number and channel are captured.
3. Navigate to the destination track and editable sound parameter.
4. Turn the matching K knob once to select the destination.
5. Return to REC to edit endpoints and save the project.

| REC control | Action |
| --- | --- |
| SELECT | Browse pages in the current section. |
| **ALGORITHM** | Enable/disable selected mapping |
| **K1** | RNG (continuous range) or TGL (two-value toggle) |
| **K2/K3** | Set minimum/maximum or toggle A/B, 0–127 |
| **K4** | Reverse input mapping |
| **OCT−** | Delete prompt; **OCT+** confirms, OCT− cancels |

The table shows **Y** for enabled, **N** for disabled, and **S** when a mapping is temporarily suspended because its target engine is absent. Such a mapping resumes when the target engine is selected again.

The captured **CC, MIDI channel and destination** cannot be changed in place; delete and recreate that mapping. Several mappings may share the same CC and channel to control different parameters at once. **Save the project** to retain changes.

**MIDI Learn** is a separate global feature with 32 learned destinations. Enable it through **HOME (hold) → MIDI → LEARN**, choose a parameter and move a controller. Its assignments are separate from project-specific REC macros.

### Dedicated MIDI CC shortcuts

These commands operate independently of the REC macro table:

| Command | Action |
| --- | --- |
| **CC88** | Temporarily switch T1 receive channel |
| **CC89** | Temporarily switch T2 receive channel |
| **CC90** | Temporarily switch T3 receive channel |
| **CC85** | Lightly randomize melodic sound parameters |
| **CC86** | Strongly randomize melodic sound parameters |
| **CC87** | Restore the current sound as it was before CC85/86 |

**CC88–90:** send value **0–63 for RX channel 2**, or **64–127 for RX channel 1**, on any incoming MIDI channel. This changes the live RX override, not the underlying channel assignment. SAVE PROJECT remembers the current override; LOAD and LIVE RECALL restore the saved routing.

**CC85–87:** use incoming **channel 13 for T1, 14 for T2, 15 for T3**. Send **64–127** to trigger; send **0–63** to re-arm the command. CC85/86 vary the **currently loaded sound** on the addressed track: factory presets, user presets and sounds loaded from projects all work, without first saving them. The first randomization captures the current settings; later variations use the same starting point. CC87 restores that starting sound without interrupting playing notes. Loading another preset or changing a sound engine establishes a new starting point. All melodic engines, including ATMOS, BRASS, INDUSTRIAL and FM6, are supported. Waveform and patch selectors remain protected.

## 6. Global EQ, effects and project management

### Shared three-band EQ

Open **GLO → MIX → EQ**:

| Band | Frequency | Range |
| --- | --- | --- |
| LOW | 50 Hz | −15 to +15 dB |
| MID | 700 Hz | −15 to +15 dB |
| HIGH | 10 kHz | −15 to +15 dB |
| ON | EQ enable / bypass | — |

The three vertical gain bars adjust the **final mix including effects**. K1 LOW, K2 MID, K3 HIGH (±15 dB); K4 ON/OFF. Save the project to keep EQ settings.

### FX QUALITY

Open **GLO → MIX → FX QUALITY**. K1 DIST, K2 CHORUS, K3 DELAY, K4 REVERB each select **OFF / LITE / FULL**. OFF bypasses the effect globally, LITE uses a lighter sound, FULL gives the fullest effect. Track amounts remain adjustable on FX/SENDS; chorus, delay and reverb have mono returns, while track pan remains stereo. Changing quality can clear effect tails. Save the project to retain FX quality. For dense layers, try LITE on effects you use less.

### Saving and loading

Use **SAVE** for edited sounds, project slots and the library. Each project stores all six sounds with their edits, mixer and MIDI settings, zones, tuning, timing and macros, plus FX QUALITY, EQ, GLO → MAP settings and per-track FULL/22K/11K modes and RATE FB. If you load a different project without saving, unsaved adjustments may be lost.

**SAVE → LIBRARY → TOOLS** provides four actions:

| Control | Action |
| --- | --- |
| K1 | INIT SOUND |
| K2 | CLEAR SLOT — permanently erase the selected project slot after confirmation |
| K3 | NEW PROJECT |
| K4 | CPU TEST |

### Live Recall

**Long-press REC** to enable Live Recall. Then press one of the 27 physical keys to recall project **01–27**; empty slots do nothing. Long-press REC again to leave Live Recall mode. Previously sounding notes stop when you change projects.

### Panic mode

**Hold GLO and press OCT−** to immediately stop sounding tracks and effects and clear held-note and sustain state. The display shows PANIC MODE while GLO is held. This action does **not** erase the project.

### Backup and restore



## 7. Preset management and Web Library

### 128 fixed preset positions

| Bank | Positions | MIDI Program Change (0-based) | Storage |
| --- | --- | --- | --- |
| USER | 001–032 | 0–31 | Edit and save sounds on FM1; replace, move or export them in Web Library |
| LIBRARY | 033–128 | 32–127 | 96 permanent, read-only factory sounds |

Open **SAVE → PRESETS**. K4 selects **BANK: ALL / USER / LIB**; K1 and the PRESETS encoder navigate positions; K2 selects an engine; K3 marks or unmarks the current favorite. USER positions stay numbered even when empty. LIBRARY sounds are loaded and played like USER sounds, but saving a reusable edited sound requires a USER slot. Project SAVE stores the edited sound directly. The offline factory collection contains 96 melodic sounds, including FM6. Save to USER only if you want to create a reusable preset. A project can keep the edits without a separate USER save.

### Saving an edited preset on FM1

Select a track and edit its sound. Open **SAVE → USER** (SOUND group). K1 selects slot 001–032, K2 LOAD loads it, K3 ERASE clears it after confirmation, K4 SAVE stores the selected track's sound. Select the action with its knob and press OCT+ to execute; enter a name and confirm. Occupied slots require overwrite confirmation. Saving assigns the USER slot to the track.

### 27 independent projects (01–27)

Open **SAVE → PROJECT**, select 01–27 with K1, use K3 LOAD or K4 SAVE and confirm with OCT+. Enter a name when saving. Each project stores the actual six sounds, even edited factory sounds, with no need to save separate presets. An asterisk after a preset name indicates that the sound differs from its stored preset. Changes to USER slots never change a saved project.

The snapshot also saves levels and pan, TRACKS (4/6), latched mutes and MIDI routing (GLO → MAP, including CC88–90 live routing), note/velocity zones, fixed velocity, transpose, fine tuning, note delay, CC macros, FX QUALITY, EQ and FULL/22K/11K mode and RATE FB. Momentary SOLO is not saved. Hold REC to enter Live Recall, then press one of the 27 keys; hold REC again to return to playing.

### Web Library: manage sounds, projects and complete performances

Open [MASHINA Web Library](https://mishamashinamm.github.io/mashina-fm1-fw/web-library/) in Chrome or Edge. Connect by USB MIDI and stop playing. Click **Connect FM1** and wait for verified readings. The 27-project manager uses the following tabs:

- **USER:** import or capture sounds with Add factory sounds / Add device sounds, select a destination, queue changes and press Write USER changes. Save collection exports the offline collection. Factory LIBRARY slots are read-only.
- **PROJECTS:** import JSON or Add device projects; choose a project and a destination, queue changes, review them and press Write PROJECT changes. A project file contains the six sounds as well as settings. Save collection exports the offline collection.
- **BACKUP:** Save 27-project backup exports the whole project bank. Save complete device backup includes all 27 projects, all 32 USER slots, global settings and the unsaved performance. Choose complete device backup and Restore complete backup to restore it; stop playing and keep USB connected throughout. Restore writes individual objects, not one atomic transaction.

### Save a complete backup to USB

Connect a backed-up FAT32 USB stick containing a **MASHINA** folder at its root through powered USB OTG. Disconnect the computer, stop playing and release all keys.

1. Open **GLO → SYSTEM → USB STORAGE**, press OCT+, turn **PRESETS** to select **SAVE BACKUP** and press OCT+.
2. In NAME BACKUP the default is **BACK**. Enter up to eight uppercase letters, digits, hyphens or underscores with the keys or K1 (cursor) and K2 (character). OCT+ saves; OCT− cancels.
3. Wait for the filename followed by **SAVED**. The .MFB file is saved inside MASHINA. **An existing same-name .MFB is replaced without warning.** Other filenames remain intact.

All 27 projects, 32 USER slots, global settings and unsaved live edits are included, but not factory sounds or Bluetooth pairings. Keep power and the stick connected throughout. Use a FAT32 stick with contiguous free space for the complete new copy and a free directory entry for a new name. Web Library can open .MFB files and save them as JSON. Keep a separate backup.

### Restore a complete backup from USB

Already have a .MFB saved by FM1? Skip steps 1–2 if it is already in the MASHINA folder.

1. In **Web Library → BACKUP**, choose **Save complete device backup**, or import an existing complete JSON backup with **Choose complete device backup**. Then click **Export USB Backup (.MFB)**.
2. Format a USB stick as FAT32 and create a folder named **MASHINA** at its root. Copy the .MFB file there; you can keep several backups under different names.
3. Disconnect the computer, stop playing and release all keys. Connect the stick using a powered USB OTG adapter. Open **GLO → SYSTEM → USB STORAGE**.
4. Press **OCT+**, select **LOAD BACKUP** with PRESETS and confirm with OCT+ to browse backups. Turn **PRESETS** to select one, press **OCT+** to load, then **OCT+** again to confirm; **OCT−** cancels.
5. Wait for **BACKUP VERIFIED** before playing again. No reboot or separate SAVE is necessary. USB MIDI/audio is unavailable in host mode. To return to USB device mode, press OCT− on USB STORAGE, unplug the adapter when prompted, then press OCT− again.

PRESETS changes selection; the orange outline marks the currently selected option or file. The confirmation screen shows the chosen filename.

Restoring replaces **all 27 projects, all 32 USER slots (including empty slots), global settings and the unsaved live performance**. Factory sounds and Bluetooth pairings are not included. Stop playing and keep the FM1 powered and the stick connected until restoration completes. Keep the original complete JSON backup separately; a failed write may leave a partially restored set, so retry using the original backup. Bluetooth MIDI may reconnect; TRS MIDI can resume after the restore.

### First installation and updates

First installation from old MASHINA (8 × A–D) or other firmware clears incompatible USER presets, projects, global settings, Bluetooth pairings and unsaved performance. Before flashing, use the old firmware's [legacy Web Library](https://mishamashinamm.github.io/mashina-fm1-fw/web-library/legacy-library.html) to back up anything important. Old project and full-device backup files cannot be restored directly into the new layout. Keep the unit powered until initialization completes. Compatible flat-project updates retain data.

## 8. Example live configurations

**Two synths in unison:** T1 and T2 on RX 1, overlapping full-note zones; put a different engine on each. Adjust volume/pan on MIXER and use FINE to detune one layer.

**Split keyboard:** Set two tracks to RX 1, but put their ZONES note ranges on separate halves of the keyboard. The external keyboard then plays the appropriate instrument in each region.

**Velocity layers:** Use the same RX channel and note range on two tracks. Set T1 velocity 1–80 and T2 velocity 81–127 to swap timbres according to playing strength.

**One knob, several sounds:** Add two or more REC macros with the same incoming CC/channel but different track destinations. Change range/reverse independently for each row.


---

MASHINA v1.0 · M-VAVE FM1 · Usage reference
