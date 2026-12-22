# MASHINA USB backup restoration

Available in the current v1.0 27-project firmware and matching Web Library.
Keep the normal complete JSON backup separately and use a powered OTG adapter. The USB port is either host or device at a
given time; never connect a computer while the FM1 is in USB host mode.

## Preparation

If the backup was [saved directly on the FM1](usb-backup-save.md) and is
already in the MASHINA folder, skip steps 1–3.

1. In the matching Web Library, open BACKUP. Save a complete device backup,
   or select an existing complete JSON backup from the current 27-project / 11K firmware.
2. Select **Export USB Backup (.MFB)**. An existing backup can be converted offline.
3. Format a USB stick as FAT32 (512-byte sectors). Copy the .MFB file into
   a folder called `MASHINA` at the root. Multiple freely named .MFB files
   are supported. Short names and long names are recognized.
4. Stop playback, disconnect USB computer and release all keys. Connect the
   stick via compatible powered OTG. Open **GLO → SYSTEM → USB STORAGE**.
   Press OCT+, select LOAD BACKUP with PRESETS and confirm with OCT+. Select the file with PRESETS, OCT+ to load, then OCT+ to confirm.
   OCT− cancels. The orange outline marks the selected file; the confirmation
   screen shows its name.
5. Wait for **BACKUP VERIFIED**. Resume playing without reboot or a separate SAVE.
   The USB port remains in host mode for other backups; OCT− on USB STORAGE
   exits host mode. Unplug the adapter and press OCT− again to return to
   device mode. USB audio/MIDI cannot be used while host mode owns the port.
   TRS and Bluetooth can resume after loading; Bluetooth may reconnect.

The restore replaces all 27 project positions and all 32 USER positions,
including empty slots, plus global settings and the unsaved live performance.
Factory LIBRARY sounds and Bluetooth pairings are not part of the backup.
Project-owned rate/fallback, all six sound snapshots, routing, tuning, macros
and effects are retained. CPU or other boot-only settings may take effect at
the next ordinary power-on. RESTORE LAST continues to govern future startup.

The firmware validates the entire file before touching persistent objects,
then checks every record again and uses the normal checked storage writers.
Keep power and USB connected until completion. If a read or flash error occurs
after writes begin, some records may already have been replaced; retry using
the original known-good backup. This is not one atomic whole-device transaction.

## Format and tests

MFB1 is distinct from the SAMPLER MSB1 and other legacy formats; no migrations
or raw NOR addresses are accepted. Header is 508 bytes: ASCII MFB1; version 1;
total length; record count 61; 61 little-endian length/CRC32 pairs; header CRC32.
Records follow in order: 32 USER, 27 projects, PER6 settings, FPC1 live state
(with optional detached marker). Empty slots have zero length and CRC.
Files are bounded to about 116 KB and streamed through existing 3840-byte
wire scratch. Sampler USB host/FAT code is adapted for the MASHINA folder
and .MFB extension. No sample or factory bank payload is included.

The new host tests exercise corrupt and CRC-valid malformed inputs, read
errors, actual simulated NOR restore and separate unsaved live state, FAT32
short/long names and fragmentation. The public release workflow requires
the normal target linker/flash-headroom checks before publishing Pages.
The flat firmware uses a 4 KiB application flash engineering reserve (as
previously approved for performance-v2). The physical app slot remains
584,336 bytes, and all linker, packager, RAM and storage bounds are unchanged.
The legacy comparison package retains its 16 KiB reserve.
Physical testing on the FM1 confirmed successful backup export and USB restoration into clean project slots. Bluetooth reconnection during restore was not separately confirmed.

## FM6 reduced-rate audio regression

Hardware testing reported white noise at 22K and reduced level even after
switching to FULL. The existing FM6 reduced-rate operator gain interpolation
used an unsigned rounding term, causing falling gain ramps to become huge
positive steps. Both the feedback and ordinary operator paths now use a
signed rounding term. Switching rate on a silent FM6 track also clears the
previous rate's peak trim; the new rate recalculates attenuation normally.
No automatic rate promotion or changes to project formats. The native
regression reproduces the bad ramp before the fix and checks rising/falling
ramps at both reduced rates against FULL. In a separate native factory-patch
probe, eight of ten FM6 patches previously reached the 30 dB trim limit at
reduced rates; none reached it after the fix (three pitches, 4096 blocks
each). Hardware testing of all factory presets at 22K after the fixes found no recurrence; subsequent 11K playback was also reported stable.

## All melodic engines: arithmetic audit

The native factory sweep uses the actual UI preset loader and isolates every
case: 89 factory patches, four MIDI notes (36/60/84/108), all three rates,
2048 control blocks including release/retrigger, and fallback OFF. All
1,068 cases completed without excessive output spikes, unexpected rate
promotion on rendered voices, or signed-integer-overflow reports after these
fixes. MARSILIO (WHEEL) is silent at every rate because its imported
registration has all drawbars, percussion and click off; the preset is not
changed. Expected timbre and level differences at reduced sample rates,
especially for very high notes, are not normalized away.

- BRASS: use the existing reduced-rate Q29 resonator coefficients in both
  22K and 11K. A bright 11K formant can require an input coefficient greater
  than 2.0, beyond signed Q30 range. FULL retains its Q30 coefficients.
- VOICE/WORDS: widen the consonant/frication ratio interpolation before
  shifting so large positive SHIFT does not wrap the F4 ratio.
- NOISE: give FULL the same bounded colour-pole states as reduced-rate
  rendering, and use overflow-safe, equivalent Q15 colour interpolation.
- FM6: make the FULL phase modulation addition explicitly modulo 2^32,
  matching the existing reduced-rate implementation.

The targeted native regressions check the bright BRASS resonator, WORDS
interpolation and extreme NOISE colour states. The full factory sweep also
runs as a signed-overflow sanitizer gate. Historical render equivalence
applies the intentional FULL-rate fixes as a small reviewed patch to the
original optimization baseline, then still requires identical PCM/state
digests. Serial/split equivalence remains exact at all three rates.
No presets, project storage, fallback policies or polyphony limits were
changed. The user subsequently tested the 22K factory presets, reported stable 11K playback and successfully restored a backup over powered USB. These checks do not establish a fixed hardware polyphony or CPU-headroom benchmark.

## Serving a downloaded installer bundle locally

For the published Web Library, use the normal HTTPS site. For an extracted
offline bundle on Windows, run this in the bundle directory if Python's
default HTTP server serves JavaScript modules as text/plain:

```powershell
python -c "from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer; SimpleHTTPRequestHandler.extensions_map.update({'.mjs':'text/javascript','.js':'text/javascript','.wasm':'application/wasm'}); ThreadingHTTPServer(('127.0.0.1',8001),SimpleHTTPRequestHandler).serve_forever()"
```

Open http://127.0.0.1:8001/web-library/ in Chrome or Edge. Keep the complete
directory structure intact.
