# MASHINA USB backup preview

This is a branch-only experimental build, not the public installer.
Test on one backed-up FM1. Keep the normal complete JSON backup separately
and use a powered OTG adapter. The USB port is either host or device at a
given time; never connect a computer while the FM1 is in USB host mode.

## Preparation

1. In the matching Web Library, open BACKUP. Save a complete device backup,
   or select an existing complete JSON backup from the current 27-project / 11K firmware.
2. Select **Export USB Backup (.MFB)**. An existing backup can be converted offline.
3. Format a USB stick as FAT32 (512-byte sectors). Copy the .MFB file into
   a folder called `MASHINA` at the root. Multiple freely named .MFB files
   are supported. Short names and long names are recognized.
4. Stop playback, disconnect USB computer and release all keys. Connect the
   stick via compatible powered OTG. Open **GLO → SYSTEM → USB STORAGE**.
   Press OCT+ to browse, PRESET to select, OCT+ to load, then OCT+ to confirm.
   OCT− cancels.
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
short/long names and fragmentation. The branch preview workflow requires
the normal target linker/flash-headroom checks and does not publish Pages.
The flat firmware uses a 4 KiB application flash engineering reserve (as
previously approved for performance-v2). The physical app slot remains
584,336 bytes, and all linker, packager, RAM and storage bounds are unchanged.
The legacy comparison package retains its 16 KiB reserve.
Physical powered-OTG and Bluetooth behavior must still be tested.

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
each). Hardware confirmation of the full reported noise symptom is pending.
