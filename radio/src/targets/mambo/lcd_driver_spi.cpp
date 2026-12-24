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
 *
 * Panel sequence from FreedomTX, first ported to EdgeTX in PR 7907 by Ilya
 * (Auster on GitHub).
 */

#include "stm32_spi.h"

#include "board.h"
#include "debug.h"
#include "lcd.h"

#include "hal/gpio.h"
#include "timers_driver.h"
#include "stm32_gpio.h"

// TBS Mambo display: 128x64 monochrome LCD (ST7565 class) on SPI3. A frame is
// 1 KB, sent by polling: about 1 ms, the same time a DMA transfer would keep
// the menus task waiting, and it also works from the hard fault handler.

#define LCD_CONTRAST_OFFSET             127
#define RESET_WAIT_DELAY_MS             300  // after the reset, before the first command

bool lcdInitFinished = false;
static bool lcd_on = false;

static void spiSend(const uint8_t* data, unsigned len)
{
  gpio_clear(LCD_NCS_GPIO);
  while (len--) {
    while (!(LCD_SPI->SR & SPI_SR_TXE)) {}
    LCD_SPI->DR = *data++;
  }
  while (!(LCD_SPI->SR & SPI_SR_TXE)) {}
  while (LCD_SPI->SR & SPI_SR_BSY) {}
  gpio_set(LCD_NCS_GPIO);
}

static void lcdWriteCommand(uint8_t byte)
{
  gpio_clear(LCD_A0_GPIO);
  spiSend(&byte, 1);
}

static void lcdHardwareInit()
{
  stm32_spi_enable_clock(LCD_SPI);
  gpio_init_af(LCD_MOSI_GPIO, LCD_GPIO_AF, GPIO_PIN_SPEED_HIGH);
  gpio_init_af(LCD_CLK_GPIO, LCD_GPIO_AF, GPIO_PIN_SPEED_HIGH);

  // APB1 / 4 = 10.5 MHz
  LCD_SPI->CR1 = 0;
  LCD_SPI->CR1 = SPI_CR1_SSM | SPI_CR1_SSI | SPI_CR1_CPOL | SPI_CR1_CPHA |
                 SPI_CR1_BR_0;
  LCD_SPI->CR2 = 0;
  LCD_SPI->CR1 |= SPI_CR1_MSTR;
  LCD_SPI->CR1 |= SPI_CR1_SPE;

  gpio_set(LCD_NCS_GPIO);
  gpio_init(LCD_NCS_GPIO, GPIO_OUT, GPIO_PIN_SPEED_MEDIUM);
  gpio_init(LCD_RST_GPIO, GPIO_OUT, GPIO_PIN_SPEED_MEDIUM);
  gpio_init(LCD_A0_GPIO, GPIO_OUT, GPIO_PIN_SPEED_HIGH);
}

static void lcdPanelInit()
{
  static const uint8_t sequence[] = {
      0xAE,        // display off
      0xA2,        // bias 1/9
      0xA0,        // segment direction
      0xC8,        // common direction
      0x24,        // regulator resistor ratio
      0x81, 0x1F,  // contrast
      0x24,        // regulator resistor ratio
      0x2F,        // booster, regulator and follower on
      0xA6,        // not inverted
      0xA4,        // show the display RAM
      0x40,        // start line 0
  };
  for (uint8_t command : sequence) lcdWriteCommand(command);
}

void lcdInit()
{
  lcdHardwareInit();
  gpio_clear(LCD_RST_GPIO);
  delay_ms(150);
  gpio_set(LCD_RST_GPIO);
}

void lcdInitFinish()
{
  lcdInitFinished = true;
  delay_ms(RESET_WAIT_DELAY_MS);
  lcdPanelInit();
  lcdSetRefVolt(LCD_CONTRAST_DEFAULT);
}

void lcdRefresh(bool)
{
  if (!lcdInitFinished) lcdInitFinish();

  const uint8_t* p = displayBuf;
  for (uint8_t page = 0; page < LCD_H / 8; page++, p += LCD_W) {
    lcdWriteCommand(0x10);  // column 0
    lcdWriteCommand(0x00);
    lcdWriteCommand(0xB0 | page);
    gpio_set(LCD_A0_GPIO);
    spiSend(p, LCD_W);
  }

  // switched on after the first frame, the display RAM is random before it
  lcdOn();
}

void lcdOn()
{
  if (lcd_on) return;
  lcdWriteCommand(0xAF);
  lcd_on = true;
}

void lcdOff()
{
  if (!lcdInitFinished) return;
  lcdWriteCommand(0xAE);
  delay_ms(3);  // let the capacitors drain
  lcd_on = false;
}

void lcdSetRefVolt(uint8_t val)
{
  if (!lcdInitFinished) lcdInitFinish();

  // 6 bits of fine contrast, then the regulator resistor ratio
  const uint16_t volume = val + LCD_CONTRAST_OFFSET;
  lcdWriteCommand(0x81);
  lcdWriteCommand(volume & 0x3F);
  lcdWriteCommand(0x20 | (volume >> 6));
}

void lcdSetInvert(bool invert) { lcdWriteCommand(invert ? 0xA7 : 0xA6); }

// Hard fault handler: nothing is sent in the background here
void lcdFaultAbort() {}
void lcdFaultFlush() {}
