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
| **SYSTEM** | Restore last, CPU cores, CPU clock, ABOUT |

Panel buttons stay fully bright while active or held, and glow steadily at a lower level otherwise. Keyboard note, scale and map indications remain functional.

Use the displayed K knob to adjust a setting. HOME exits the menu. **LEARN CLEAR** removes MIDI mappings; confirm only if you intend to erase them.

**AUDIO OUT (K3 on SCREEN):** choose **STEREO** for the normal stereo output or **MONO** to hear the combined left and right signals on both analog channels. USB audio stays stereo when using its stereo mode. The choice is remembered. Active controls use a fixed bright LED indication; LED glow is no longer adjustable.

**LEVELER (K4 on AUDIO):** OFF disables automatic gain compensation, preserving natural note and chord dynamics. LITE applies gentle compensation (approximately −3 to +2 dB); FULL (default) retains the original behavior (approximately −9 to +6 dB). All modes retain peak limiting and soft clipping, so very loud chords may still be attenuated. The setting takes effect during playback. Exit with HOME to save it globally across restarts; it is not saved per project. **BPM LOCK** is now K4 on MIDI.

**RESTORE LAST (SYSTEM):** when enabled, FM1 remembers your latest eligible performance setup, including mixer, EQ, FX QUALITY, TRACKS (4/6), latched mutes, MIDI routing, per-track FULL/22K modes, tuning, timing and macros, after you stop playing and leave it idle. Give it time to save before switching off; it does not save every adjustment immediately. Save edited sounds to USER and save important projects explicitly. RESTORE LAST is not a substitute for a complete backup.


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

Hold **PLAY** to open the performance monitor. All six tracks are visible, with their preset, engine, quality mode, held/active voices (H/V) and CPU load. Tracks 5 and 6 show OFF when only four tracks are enabled. Turn **ALGORITHM** to select an enabled track; the orange marker identifies your selection. This selection does not change the track you were editing before opening the monitor. Turn **K1** left for **FULL**, right for **22K**. All ten engines support both modes, including VOICE with WORDS. FULL preserves the original sound. Some sounds or notes may automatically use FULL when necessary. Release all notes and wait for their sound to fade before changing mode. 22K can make dense layers easier to play, with less high-frequency detail or a different tonal character. If notes are being cut, try 22K on the more demanding tracks, then reduce FX quality in GLO > FX QUALITY or turn off unused effects and EQ. Available polyphony depends on the sounds and settings; it is not a fixed number. The setting is independent for each track. SAVE PROJECT stores all six quality modes together with FX QUALITY, EQ, TRACKS (4/6), track mutes, levels, pan and MIDI routing (including CC88–90 live routing) for the selected A–D section. LOAD and LIVE RECALL restore these settings together. RESTORE LAST also remembers them. Older sections without saved modes load in FULL and keep the current track count. Momentary SOLO is not saved. Tap PLAY or another section button to leave the monitor.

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

Use **SAVE** for edited sounds, project slots and the library. Each A–D section stores preset references, mixer and MIDI settings, zones, tuning, timing and macros, plus FX QUALITY, EQ, GLO → MAP settings and per-track FULL/22K modes. If you load a different project without saving, unsaved adjustments may be lost.

**SAVE → LIBRARY → TOOLS** provides four actions:

| Control | Action |
| --- | --- |
| K1 | INIT SOUND |
| K2 | CLEAR SLOT — permanently erase the selected project slot after confirmation |
| K3 | NEW PROJECT |
| K4 | CPU TEST |

### Live Recall

**Long-press REC** to enable Live Recall. Then tap **FX**, **SEL**, **ENV**, or **LFO** to recall saved project slots **A**, **B**, **C**, or **D**. Long-press REC again to leave Live Recall mode. Previously sounding notes stop when you change sections.

### Panic mode

**Hold GLO and press OCT−** to immediately stop sounding tracks and effects and clear held-note and sustain state. The display shows PANIC MODE while GLO is held. This action does **not** erase the project.

### Backup and restore



## 7. Preset management and Web Library

### 128 fixed preset positions

| Bank | Positions | MIDI Program Change (0-based) | Storage |
| --- | --- | --- | --- |
| USER | 001–032 | 0–31 | Edit and save sounds on FM1; replace, move or export them in Web Library |
| LIBRARY | 033–128 | 32–127 | 96 factory-backed sounds; replace or revert to factory presets in Web Library |

Open **SAVE → PRESETS**. K4 selects **BANK: ALL / USER / LIB**; K1 and the PRESETS encoder navigate positions; K2 selects an engine; K3 marks or unmarks the current favorite. USER positions stay numbered even when empty. LIBRARY sounds are loaded and played like USER sounds, but saving an edited sound requires a USER slot. The offline factory collection contains 96 melodic sounds, including FM6. To keep edits to a sound, save the sound to USER first.

### Saving an edited preset on FM1

Select a track and edit its sound. Open **SAVE → USER** (SOUND group). K1 selects slot 001–032, K2 LOAD loads it, K3 ERASE clears it after confirmation, K4 SAVE stores the selected track's sound. Select the action with its knob and press OCT+ to execute; enter a name and confirm. Occupied slots require overwrite confirmation. Saving assigns the USER slot to the track. **T1: ASSIGN PRESET** means load a numbered preset; **T1: SAVE PRESET** means save the modified sound first. The number identifies the affected track.

### Eight projects, four sections each (A–D)

When saving a project, Tn: SAVE SOUND! means track n has unsaved sound edits. Save the sound first; SAVE TO USER SLOT means the edited LIBRARY sound must be saved to a USER slot. To use different sounds in different projects, use different preset slots. Mixer, routing and other project settings can be saved directly.


Projects store references to the numbered presets rather than copies of sounds. Each of the eight projects has four sections, A–D, with up to six track references and independent performance settings: track levels and pan, TRACKS (4/6), latched mutes and MIDI routing (GLO → MAP, including CC88–90 live routing), note/velocity zones, fixed velocity, transpose, fine tuning, note delay, CC macros, the four FX QUALITY settings (OFF / LITE / FULL), all three EQ gains and EQ ON/OFF, and FULL/22K mode for each track. LOAD and LIVE RECALL restore these settings together. Momentary SOLO is not saved. Replacing a sound in a numbered position changes it wherever that position is referenced. Save an edited sound to USER before saving a project; unsaved sound edits are not embedded in the project. If you need two versions of a sound, save them to two distinct USER slots. **REC (hold) + FX / SEL / ENV / LFO** recalls A / B / C / D of the selected project. Clearing a referenced USER slot in Web Library is blocked if it would leave a missing sound.

### Web Library: manage sounds, projects and complete performances

Open the [MASHINA Web Library](https://mishamashinamm.github.io/mashina-fm1-fw/web-library/) in desktop Chrome or Edge; connect via USB MIDI and stop playing during transfers. The left side contains device positions; the right side is an independent offline collection.

1. Click **Connect FM1** in BACKUP. The progress dialog shows automatic reading and verification; wait until complete. No files are downloaded unless you choose **Save complete backup**. Successful writes update the displayed device data automatically. Use **Refresh device data** if you change the device outside the browser.

   Use **Add factory sounds** or **Add device sounds** to populate Available presets. **Import JSON** merges sounds; **Open collection** replaces the list. Remove with × or **Remove selected**. **Save collection** asks for a filename and saves the entire remaining list. A sound collection can be used in either USER or LIBRARY. Double-click a preset or project name to edit it inline; Enter or clicking outside saves, Escape cancels. Names use 1–12 printable ASCII characters. Device edits are staged until **Write USER changes**, **Write LIBRARY changes** or **Write PROJECT changes**; offline edits are immediate. Rename a project label to rename all occupied A–D sections.
2. In **USER** or **LIBRARY**, import JSON, search and filter the source list, or choose factory/device sounds. Drag onto a numbered destination to replace it; drag between device slots to move or swap. LIBRARY overrides may be reset to their factory sound. The queue lists changes and affected project references. Applying changes to currently loaded sounds reloads the current performance. Stop playing before applying.
3. Click one row, Ctrl-click to toggle individual items, Shift-click to select a range, Ctrl+A to select all matching source items (even on other pages) or occupied device positions, Escape to clear. Drag any selected item to place a group in consecutive destinations. If it cannot fit, nothing is staged. Device groups swap displaced items into vacated positions. Drag selected device rows into the collection and **Save collection** to keep them in JSON. Collections may contain thousands of sounds or projects, independent of the FM1 capacity.
4. In **PROJECTS**, drag complete A–D projects or individual A–D chips into the destination project. References are numerical: ensure the corresponding sounds are installed. The saved project collection does not embed those sounds.
5. In **BACKUP**, **Save complete performance** includes USER, LIBRARY overrides, all eight projects, current performance and settings, including staged edits. Open a complete file offline to arrange it without FM1; later use **Write complete backup** to restore it. Only explicit Write actions write to the device.

See the [Web Library guide](https://mishamashinamm.github.io/mashina-fm1-fw/web-library/guide.html) for backup/restore details. A preset or project collection is not a full device backup. The USB device now appears as **MASHINA**; reselect MIDI ports in your DAW if necessary.

### First installation and updates

Use the [installer](https://mishamashinamm.github.io/mashina-fm1-fw/webapp/installer/) and leave FM1 powered until it starts. Installing v1.0 over another firmware or an incompatible older MASHINA version (including v0.14) automatically clears presets, projects and settings. Save anything you want to keep beforehand. Compatible updates retain data. No separate initialization is necessary.

Back up before updating. Old drum sounds cannot be played in this firmware; projects referencing replaced LIBRARY sounds may sound different. Restore compatible melodic sounds individually and check your projects.

## 8. Example live configurations

**Two synths in unison:** T1 and T2 on RX 1, overlapping full-note zones; put a different engine on each. Adjust volume/pan on MIXER and use FINE to detune one layer.

**Split keyboard:** Set two tracks to RX 1, but put their ZONES note ranges on separate halves of the keyboard. The external keyboard then plays the appropriate instrument in each region.

**Velocity layers:** Use the same RX channel and note range on two tracks. Set T1 velocity 1–80 and T2 velocity 81–127 to swap timbres according to playing strength.

**One knob, several sounds:** Add two or more REC macros with the same incoming CC/channel but different track destinations. Change range/reverse independently for each row.


---

MASHINA v1.0 · M-VAVE FM1 · Usage reference
