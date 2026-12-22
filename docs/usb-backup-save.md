# MASHINA USB backup SAVE — device test preview

This isolated build is based on the working 27-project / 11K firmware. It does
not change the MFB1 format or the synth engines. Back up your FM1 in the
matching Web Library before destructive flashing. Keep the original backup
on a computer, separate from the stick used for testing.

## Save

1. Use a healthy, backed-up FAT32 USB stick (512-byte sectors) and create
   a MASHINA folder at its root. Connect via powered USB OTG. Disconnect
   the computer, stop playing and release the keys.
2. Open GLO → SYSTEM → USB STORAGE. Press OCT+, choose SAVE BACKUP with
   PRESETS and press OCT+. The NAME BACKUP screen starts at BACK. Use the
   familiar naming keyboard or K1 (cursor) and K2 (character). Use 1–8
   uppercase letters, digits, hyphens or underscores; an empty name becomes
   BACK. Confirm with OCT+ or cancel with OCT−. The .MFB extension is automatic.
3. Keep power and the stick connected. The firmware captures all 27 project
   slots and 32 USER slots (including empty slots), current global settings
   and the unsaved live performance. It writes and checks the MFB1 file,
   then publishes its directory entry.
4. Wait for BACK.MFB SAVED (or the chosen filename). **If a file with the
   same name exists, it is replaced without a confirmation prompt.** Other
   filenames are preserved. Choose a different name to keep multiple versions.
   For ordinary computer access, exit host mode with
   OCT−, unplug the adapter and press OCT− again as prompted.
5. Test the file in the matching Web Library: BACKUP → Choose complete
   device backup accepts either MFB or JSON. Save selected backup as JSON
   converts it offline. Restore to a clean FM1 using LOAD BACKUP or Web
   Library after keeping a separate known-good backup.

The preview uses a contiguous free FAT32 cluster run and, for a new name, an unused directory
end entry. It does not create the MASHINA folder, grow a full directory,
reuse deleted directory slots, or allocate a fragmented file. A fresh stick
with an existing MASHINA folder is ideal. The stick must support SCSI cache
synchronization. A full directory prevents new names, but not replacing an existing name.
Free space for a whole new copy is required even when replacing a file. Normal restoration still reads fragmented files and long filenames.

The FAT32 writer replaces a same-name writable regular file only. It refuses
directories, protected files, ambiguous aliases and malformed allocation chains.
The data is streamed from the existing record scratch, flushed and CRC-checked
before FAT links and the directory entry are published. Replacement uses
copy-on-write: the previous file's clusters are released only after the directory
entry has been flushed and read back. A failure before publication preserves the
previous backup (if any). FAT32 metadata changes are **not atomic**:
unplugging or losing power during publication, or a failing stick, could leave
orphan clusters or inconsistent FAT copies. If SAVE FAILED / CHECK USB appears,
stop using that stick in the FM1 and check its filesystem on a computer.
Do not treat a failed save as a valid backup. Use a disposable backed-up
stick for initial hardware testing.

No reduction of the existing 4 KiB app engineering reserve; the physical
flash slot and other bounds remain unchanged. CI must pass and device testing
is required before merging. Do not assume the USB transport is tested on
hardware just because simulated FAT32 and MFB1 tests pass.

See [restore details](usb-backup-restore.md) for format and restore semantics.

## Hardware stability retest

Initial device testing succeeded at saving and restoring multiple backups but
reported intermittent resets, including WDFF with project stage 0x47. This
revision suspends normal synthesis, bus processing and core-1 audio jobs during
the modal rather than simply muting rendered output. Panic and DMA silence
remain active, and the UI, timers and USB transport continue running. It also
avoids the redundant audio guard when validating pure project scratch while
the modal owns storage. No file-format change, altered flash boundary, or
disabled watchdog. Hardware retesting of that correction was reported successful. The subsequent
USB UI revision adds framed choices, the PRESETS selection hint, and bottom
action labels without changing USB storage or audio processing.

If another reset occurs, photograph the grey crash screen if available and
ABOUT / LAST CRASH. New stages: 60 action menu, 61 name confirmation, 62
capture, 63 write, 64 verify, 65 filesystem publication, 66 restore validation,
67 restore application, 68 exit, 69 mount, 6A audio quiet. Project sub-stages
44 decode, 47 commit, 4B guard, 4C compare existing record; low-level flash
stages 21–2A remain unchanged.
