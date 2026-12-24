/*
 * Copyright (C) EdgeTX
 *
 * License GPLv2: http://www.gnu.org/licenses/gpl-2.0.html
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * Read-only backup of the Tango 2's internal flash to the SD card.
 *
 * The TBS bootloader and the Crossfire firmware exist only in the radio's
 * flash, so the owner should be able to keep a copy. This file must stay
 * read-only towards the chip: it reads the flash through a const pointer and
 * one flash register (FLASH_OPTCR), and never calls the flash driver, the HAL
 * flash functions or the option byte ones.
 *
 * The copy is written as flash-NNN.tmp, read back from the card and compared
 * with the flash byte for byte. It is renamed to flash-NNN.bin only when it
 * matches, so a .bin file is always a complete backup.
 */

#if !defined(BOOT) && !defined(SIMU)

#include "flash_backup.h"

#include <stdio.h>
#include <string.h>

#include "board.h"
#include "sdcard.h"
#include "stm32_cmsis.h"

static constexpr uint32_t FLASH_TOTAL_SIZE =
    0x100000;  // STM32F407xG: 1 MB, FLASHSIZE leaves out the blob
static constexpr uint32_t CROSSFIRE_OFFSET =
    FLASHSIZE;  // the Crossfire firmware follows the EdgeTX region
static constexpr uint32_t WRITE_CHUNK = 4096;
static constexpr uint32_t VERIFY_CHUNK = 512;
static constexpr uint32_t PROGRESS_STEP = 32 * 1024;
static constexpr unsigned MAX_BACKUPS = 999;

static_assert(FLASH_TOTAL_SIZE % WRITE_CHUNK == 0 &&
              FLASH_TOTAL_SIZE % VERIFY_CHUNK == 0);
static_assert(BOOTLOADER_SIZE % VERIFY_CHUNK == 0 &&
              CROSSFIRE_OFFSET % VERIFY_CHUNK == 0);

static const uint8_t* const flashStart = (const uint8_t*)FIRMWARE_ADDRESS;

struct Checksums {
  uint32_t all;
  uint32_t bootloader;
  uint32_t crossfire;
};

// Standard CRC-32 (zip, `crc32` command), so that the file can be checked on a
// computer. Start with 0.
static uint32_t crc32Update(uint32_t crc, const uint8_t* data, uint32_t len)
{
  static const uint32_t table[16] = {
      0x00000000, 0x1DB71064, 0x3B6E20C8, 0x26D930AC, 0x76DC4190, 0x6B6B51F4,
      0x4DB26158, 0x5005713C, 0xEDB88320, 0xF00F9344, 0xD6D6A3E8, 0xCB61B38C,
      0x9B64C2B0, 0x86D3D2D4, 0xA00AE278, 0xBDBDF21C,
  };
  crc = ~crc;
  while (len--) {
    crc ^= *data++;
    crc = (crc >> 4) ^ table[crc & 0xF];
    crc = (crc >> 4) ^ table[crc & 0xF];
  }
  return ~crc;
}

static uint8_t rdpLevel(uint32_t optcr)
{
  uint8_t rdp = (optcr & FLASH_OPTCR_RDP_Msk) >> FLASH_OPTCR_RDP_Pos;
  return rdp == 0xAA ? 0 : rdp == 0xCC ? 2 : 1;
}

static const char* copyFlash(const char* path,
                             void (*progress)(const char*, const char*, int,
                                              int))
{
  FIL file;
  FRESULT fr = f_open(&file, path, FA_CREATE_ALWAYS | FA_WRITE);
  if (fr != FR_OK) return SDCARD_ERROR(fr);

  const char* error = nullptr;
  for (uint32_t offset = 0; offset < FLASH_TOTAL_SIZE && !error;
       offset += WRITE_CHUNK) {
    if (offset % PROGRESS_STEP == 0)
      progress("Flash backup", "Saving", offset, FLASH_TOTAL_SIZE);
    UINT written = 0;
    fr = f_write(&file, flashStart + offset, WRITE_CHUNK, &written);
    if (fr != FR_OK)
      error = SDCARD_ERROR(fr);
    else if (written != WRITE_CHUNK)
      error = "SD card full";
  }

  fr = f_close(&file);
  if (!error && fr != FR_OK) error = SDCARD_ERROR(fr);
  return error;
}

// Compare the file with the flash. The checksums are those of the bytes read
// back from the card.
static const char* verifyFile(const char* path, Checksums& crc,
                              void (*progress)(const char*, const char*, int,
                                               int))
{
  FIL file;
  FRESULT fr = f_open(&file, path, FA_OPEN_EXISTING | FA_READ);
  if (fr != FR_OK) return SDCARD_ERROR(fr);

  crc = {};
  const char* error =
      f_size(&file) == FLASH_TOTAL_SIZE ? nullptr : "Wrong file size";
  uint8_t buffer[VERIFY_CHUNK];
  for (uint32_t offset = 0; offset < FLASH_TOTAL_SIZE && !error;
       offset += VERIFY_CHUNK) {
    if (offset % PROGRESS_STEP == 0)
      progress("Flash backup", "Verifying", offset, FLASH_TOTAL_SIZE);
    UINT got = 0;
    fr = f_read(&file, buffer, VERIFY_CHUNK, &got);
    if (fr != FR_OK) {
      error = SDCARD_ERROR(fr);
    } else if (got != VERIFY_CHUNK ||
               memcmp(buffer, flashStart + offset, VERIFY_CHUNK) != 0) {
      error = "Verify failed";
    } else {
      crc.all = crc32Update(crc.all, buffer, VERIFY_CHUNK);
      if (offset < BOOTLOADER_SIZE)
        crc.bootloader = crc32Update(crc.bootloader, buffer, VERIFY_CHUNK);
      if (offset >= CROSSFIRE_OFFSET)
        crc.crossfire = crc32Update(crc.crossfire, buffer, VERIFY_CHUNK);
    }
  }

  f_close(&file);
  return error;
}

static const char* writeInfo(const char* path, const char* name, uint32_t optcr,
                             const Checksums& crc)
{
  static const char* const levels[] = {"none",
                                       "debugger and DFU cannot read the flash",
                                       "permanent, no debugger or DFU"};
  char text[512];
  const uint8_t level = rdpLevel(optcr);
  const int len = snprintf(
      text, sizeof(text),
      "TBS " TBS_RADIO_NAME
      " internal flash backup, compared with the flash after writing\r\n"
      "File: %s\r\n"
      "Address: 0x%08lX\r\n"
      "Size: %lu bytes\r\n"
      "CRC32: %08lx\r\n"
      "CRC32 bootloader (first %lu bytes): %08lx\r\n"
      "CRC32 Crossfire (last %lu bytes): %08lx\r\n"
      "FLASH_OPTCR: 0x%08lX\r\n"
      "Read protection: level %u (%s)\r\n",
      name, (unsigned long)FIRMWARE_ADDRESS, (unsigned long)FLASH_TOTAL_SIZE,
      (unsigned long)crc.all, (unsigned long)BOOTLOADER_SIZE,
      (unsigned long)crc.bootloader,
      (unsigned long)(FLASH_TOTAL_SIZE - CROSSFIRE_OFFSET),
      (unsigned long)crc.crossfire, (unsigned long)optcr, level, levels[level]);
  if (len < 0 || len >= (int)sizeof(text)) return "Info file failed";

  FIL file;
  FRESULT fr = f_open(&file, path, FA_CREATE_NEW | FA_WRITE);
  if (fr != FR_OK) return SDCARD_ERROR(fr);
  UINT written = 0;
  fr = f_write(&file, text, len, &written);
  FRESULT closed = f_close(&file);
  if (fr == FR_OK) fr = closed;
  if (fr != FR_OK) return SDCARD_ERROR(fr);
  return written == (UINT)len ? nullptr : "SD card full";
}

const char* tango2BackupFlash(Tango2FlashBackup& result,
                              void (*progress)(const char* title,
                                               const char* message, int num,
                                               int den))
{
  if (!sdMounted()) return "No SD card";

  FRESULT fr = f_mkdir(BACKUP_PATH);
  if (fr != FR_OK && fr != FR_EXIST) return SDCARD_ERROR(fr);

  char bin[32], txt[32], tmp[32];
  unsigned number = 1;
  for (;; number++) {
    if (number > MAX_BACKUPS) return "Too many backups";
    snprintf(bin, sizeof(bin), BACKUP_PATH "/flash-%03u.bin", number);
    snprintf(txt, sizeof(txt), BACKUP_PATH "/flash-%03u.txt", number);
    if (f_stat(bin, nullptr) == FR_NO_FILE &&
        f_stat(txt, nullptr) == FR_NO_FILE)
      break;
  }
  snprintf(tmp, sizeof(tmp), BACKUP_PATH "/flash-%03u.tmp", number);
  snprintf(result.name, sizeof(result.name), "flash-%03u.bin", number);

  const uint32_t optcr = FLASH->OPTCR;
  result.rdpLevel = rdpLevel(optcr);

  Checksums crc;
  const char* error = copyFlash(tmp, progress);
  if (!error) error = verifyFile(tmp, crc, progress);
  if (!error) {
    fr = f_rename(tmp, bin);
    if (fr != FR_OK) error = SDCARD_ERROR(fr);
  }
  if (error) {
    f_unlink(tmp);
    return error;
  }
  return writeInfo(txt, result.name, optcr, crc);
}

#endif
