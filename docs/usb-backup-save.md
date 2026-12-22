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
   PRESET and press OCT+. Confirm with OCT+ or cancel with OCT−.
3. Keep power and the stick connected. The firmware captures all 27 project
   slots and 32 USER slots (including empty slots), current global settings
   and the unsaved live performance. It writes and checks the MFB1 file,
   then publishes its directory entry.
4. Wait for BACK0001.MFB SAVED (or the next unused number). Existing files
   are not overwritten. For ordinary computer access, exit host mode with
   OCT−, unplug the adapter and press OCT− again as prompted.
5. Test the file in the matching Web Library: BACKUP → Choose complete
   device backup accepts either MFB or JSON. Save selected backup as JSON
   converts it offline. Restore to a clean FM1 using LOAD BACKUP or Web
   Library after keeping a separate known-good backup.

The preview uses a contiguous free FAT32 cluster run and an unused directory
end entry. It does not create the MASHINA folder, grow a full directory,
reuse deleted directory slots, or allocate a fragmented file. A fresh stick
with an existing MASHINA folder is ideal. The stick must support SCSI cache
synchronization. A full directory or insufficient contiguous space prevents
saving. Normal restoration still reads fragmented files and long filenames.

The existing FAT32 writer is intentionally limited: no overwrite or deletion.
The data is streamed from the existing record scratch, flushed and CRC-checked
before FAT links and the new directory entry are published. A failure before
allocation leaves no new file. FAT32 metadata changes are **not atomic**:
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
