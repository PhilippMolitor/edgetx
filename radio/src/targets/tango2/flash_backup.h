/*
 * Copyright (C) EdgeTX
 *
 * License GPLv2: http://www.gnu.org/licenses/gpl-2.0.html
 *
 * Read-only backup of the Tango 2's internal flash to the SD card, see
 * flash_backup.cpp.
 */

#pragma once

#include <stdint.h>

struct Tango2FlashBackup {
  char name[16];     // file name in /BACKUP, e.g. "flash-001.bin"
  uint8_t rdpLevel;  // read protection: 0, 1 or 2
};

// Save the whole internal flash (bootloader, EdgeTX, Crossfire firmware) to
// /BACKUP/flash-NNN.bin, compare the file with the flash and describe it in
// /BACKUP/flash-NNN.txt. Existing backups are never overwritten. Returns
// nullptr when the backup is complete and verified, an error text otherwise.
// Menus task only: it blocks for the duration of the copy.
const char* tango2BackupFlash(Tango2FlashBackup& result,
                              void (*progress)(const char* title,
                                               const char* message, int num,
                                               int den));
