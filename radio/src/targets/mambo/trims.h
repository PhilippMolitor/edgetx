/*
 * Copyright (C) EdgeTX
 *
 * Based on code named
 *   opentx - https://github.com/opentx/opentx
 *   FreedomTX (TBS) - https://github.com/tbs-fpv/freedomtx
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
 */

#pragma once

#include <stdint.h>

// Trim keys of the TBS Mambo: one resistor ladder on an ADC input, one key at
// a time reads 4095/2, 4095/3 ... 4095/9. Decoder from FreedomTX
// (targets/tbs/keys_driver.cpp), ported by Ilya (EdgeTX PR 7907).
constexpr uint32_t mamboDecodeTrims(uint16_t value)
{
  constexpr uint16_t levels[] = {4095 / 2, 4095 / 3, 4095 / 4, 4095 / 5,
                                 4095 / 6, 4095 / 7, 4095 / 8, 4095 / 9};
  for (unsigned i = 0; i < 8; ++i) {
    const uint16_t hi = ((i ? levels[i - 1] : 4095) + levels[i]) / 2;
    const uint16_t lo = (levels[i] + (i == 7 ? 0 : levels[i + 1])) / 2;
    if (value < hi && value > lo) {
      // steps 4 and 5 (right vertical) are wired the other way round
      const unsigned bit = i == 4 ? 5 : i == 5 ? 4 : i;
      return 1u << bit;
    }
  }
  return 0;
}

static_assert(mamboDecodeTrims(4095) == 0);
static_assert(mamboDecodeTrims(0) == 0);
static_assert(mamboDecodeTrims(4095 / 2) == 0x01);
static_assert(mamboDecodeTrims(4095 / 3) == 0x02);
static_assert(mamboDecodeTrims(4095 / 4) == 0x04);
static_assert(mamboDecodeTrims(4095 / 5) == 0x08);
static_assert(mamboDecodeTrims(4095 / 6) == 0x20);
static_assert(mamboDecodeTrims(4095 / 7) == 0x10);
static_assert(mamboDecodeTrims(4095 / 8) == 0x40);
static_assert(mamboDecodeTrims(4095 / 9) == 0x80);
