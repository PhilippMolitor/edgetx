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

#include "trims.h"

#include "hal/adc_driver.h"
#include "hal/key_driver.h"

uint32_t readTrims()
{
  // the ladder (RAW1) comes right after the pots in hw_defs/mambo.json
  return mamboDecodeTrims(getAnalogValue(adcGetInputOffset(ADC_INPUT_FLEX) +
                                         adcGetMaxInputs(ADC_INPUT_FLEX)));
}
