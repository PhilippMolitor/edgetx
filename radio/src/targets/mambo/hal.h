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
 * TBS Mambo wiring, from EdgeTX PR 7907 by Ilya (Auster on GitHub) and
 * checked against FreedomTX (radio/src/targets/tbs/hal.h, RADIO_MAMBO).
 */

// Included by targets/tango2/hal.h, after hal_settings.h.
//
// The closed Tracer firmware runs on the same MCU as a task (see
// targets/tango2/crossfire_driver.cpp). It owns SPI2, I2C1, UART4, TIM5,
// TIM13, DMA1 stream 2 and the EXTI lines 10 to 15: nothing below may use them.

#pragma once

// ADC: the Hall sticks are read by the Tracer firmware, the rest is in
// hw_defs/mambo.json
#define ADC_VREF_PREC2                  300

// Stick calibration used until the radio is calibrated. The Hall values are
// 16384 +-3900 (see crossfireInjectSticks()), stored halved: LeoH2K's Mambo
// port reports calibrated spans between 3323 and 4524. The simulators feed
// 12-bit values and keep the stock defaults.
#if !defined(SIMU)
  #define STICK_CALIB_DEFAULT_MID       8192
  #define STICK_CALIB_DEFAULT_SPAN      1950
#endif

// Power
#define PWR_SWITCH_GPIO                 GPIO_PIN(GPIOB, 14) // PB.14
#define PWR_SWITCH_PIN_ACTIVE_HIGH
#define PWR_ON_GPIO                     GPIO_PIN(GPIOB, 12) // PB.12

// Charger state, low while charging. There is no fault line.
#define USB_CHARGER_GPIO                GPIO_PIN(GPIOD, 11) // PD.11

// Internal module: the Tracer firmware, reached through shared memory
#define INTMODULE_VIRTUAL_SERIAL
#define INTMODULE_PWR_GPIO              GPIO_PIN(GPIOC, 0)  // PC.00 RF state
#define INTMODULE_BOOTCMD_GPIO          GPIO_PIN(GPIOC, 0)
#define INTMODULE_BOOTCMD_DEFAULT       0

// External module
#define EXTMODULE_PWR_GPIO              GPIO_PIN(GPIOE, 2)  // PE.02
#define EXTERNAL_MODULE_PWR_ON()        gpio_set(EXTMODULE_PWR_GPIO)
#define EXTERNAL_MODULE_PWR_OFF()       gpio_clear(EXTMODULE_PWR_GPIO)
#define IS_EXTERNAL_MODULE_ON()         gpio_read(EXTMODULE_PWR_GPIO)
#define EXTMODULE_TX_GPIO               GPIO_PIN(GPIOC, 6)  // PC.06
#define EXTMODULE_RX_GPIO               GPIO_PIN(GPIOC, 7)  // PC.07
#define EXTMODULE_TIMER                 TIM8
#define EXTMODULE_TIMER_Channel         LL_TIM_CHANNEL_CH1
#define EXTMODULE_TIMER_FREQ            (PERI2_FREQUENCY * TIMER_MULT_APB2)
#define EXTMODULE_TIMER_IRQn            TIM8_UP_TIM13_IRQn
// The vector is shared with TIM13, which belongs to the Tracer firmware:
// crossfire_driver.cpp owns it and calls this handler
#define EXTMODULE_TIMER_IRQHandler      _tango2_extmodule_tim8_update_isr
#define EXTMODULE_TIMER_IRQ_SHARED
#define EXTMODULE_TIMER_TX_GPIO_AF      LL_GPIO_AF_3        // TIM8_CH1
#define EXTMODULE_TIMER_DMA_CHANNEL     LL_DMA_CHANNEL_7
#define EXTMODULE_TIMER_DMA             DMA2
#define EXTMODULE_TIMER_DMA_STREAM      LL_DMA_STREAM_1
#define EXTMODULE_TIMER_DMA_STREAM_IRQn DMA2_Stream1_IRQn
#define EXTMODULE_TIMER_DMA_IRQHandler  DMA2_Stream1_IRQHandler
#define EXTMODULE_USART                 USART6
#define EXTMODULE_USART_IRQn            USART6_IRQn
#define EXTMODULE_USART_IRQHandler      USART6_IRQHandler
#define EXTMODULE_USART_TX_DMA          DMA2
#define EXTMODULE_USART_TX_DMA_CHANNEL  LL_DMA_CHANNEL_5
#define EXTMODULE_USART_TX_DMA_STREAM   LL_DMA_STREAM_6
#define EXTMODULE_USART_RX_DMA_CHANNEL  LL_DMA_CHANNEL_5
#define EXTMODULE_USART_RX_DMA_STREAM   LL_DMA_STREAM_1

// Telemetry (S.PORT pin of the module bay)
#define TELEMETRY_DIR_GPIO              GPIO_PIN(GPIOB, 13) // PB.13
#define TELEMETRY_SET_INPUT             0
// Polarity of the S.PORT pin. FreedomTX drives both high for every protocol,
// and LeoH2K's port reports an ELRS module working that way. PR 7907 needed
// both low for CRSF on another radio: first thing to try if a module stays
// silent.
#define TELEMETRY_TX_REV_GPIO           GPIO_PIN(GPIOB, 2)  // PB.02
#define TELEMETRY_RX_REV_GPIO           GPIO_PIN(GPIOB, 11) // PB.11
#define TELEMETRY_TX_GPIO               GPIO_PIN(GPIOD, 5)  // PD.05
#define TELEMETRY_RX_GPIO               GPIO_PIN(GPIOD, 6)  // PD.06
#define TELEMETRY_USART                 USART2
#define TELEMETRY_USART_IRQn            USART2_IRQn
#define TELEMETRY_USART_IRQHandler      USART2_IRQHandler
#define TELEMETRY_DMA                   DMA1
#define TELEMETRY_DMA_Stream_TX         LL_DMA_STREAM_6
#define TELEMETRY_DMA_Channel_TX        LL_DMA_CHANNEL_4
#define TELEMETRY_DMA_TX_Stream_IRQ     DMA1_Stream6_IRQn
#define TELEMETRY_DMA_TX_IRQHandler     DMA1_Stream6_IRQHandler
#define TELEMETRY_DMA_TX_FLAG_TC        DMA_IT_TCIF6
#define TELEMETRY_EXTI_PRIO             0 // required for soft serial
#undef EXTI9_5_IRQ_Priority
#define EXTI9_5_IRQ_Priority            TELEMETRY_EXTI_PRIO
#define TELEMETRY_EXTI_PORT             LL_SYSCFG_EXTI_PORTD
#define TELEMETRY_EXTI_SYS_LINE         LL_SYSCFG_EXTI_LINE6
#define TELEMETRY_EXTI_LINE             LL_EXTI_LINE_6
#define TELEMETRY_EXTI_TRIGGER          LL_EXTI_TRIGGER_RISING
#define TELEMETRY_TIMER                 TIM11
#define TELEMETRY_TIMER_IRQn            TIM1_TRG_COM_TIM11_IRQn
#define TELEMETRY_TIMER_IRQHandler      TIM1_TRG_COM_TIM11_IRQHandler

// Software IRQ (Prio 5 -> FreeRTOS compatible)
#define TELEMETRY_RX_FRAME_EXTI_LINE    LL_EXTI_LINE_4
#define USE_EXTI4_IRQ
#define EXTI4_IRQ_Priority              5

// Backlight
#define BACKLIGHT_GPIO                  GPIO_PIN(GPIOD, 15) // PD.15
#define BACKLIGHT_GPIO_AF               GPIO_AF2
#define BACKLIGHT_TIMER                 TIM4
#define BACKLIGHT_TIMER_FREQ            (PERI1_FREQUENCY * TIMER_MULT_APB1)
#define BACKLIGHT_COUNTER_REGISTER      BACKLIGHT_TIMER->CCR4
#define BACKLIGHT_CCMR2                 (TIM_CCMR2_OC4M_1 | TIM_CCMR2_OC4M_2)
#define BACKLIGHT_CCER                  TIM_CCER_CC4E

// LCD
#define LCD_MOSI_GPIO                   GPIO_PIN(GPIOB, 5)  // PB.05
#define LCD_CLK_GPIO                    GPIO_PIN(GPIOB, 3)  // PB.03
#define LCD_A0_GPIO                     GPIO_PIN(GPIOD, 0)  // PD.00
#define LCD_NCS_GPIO                    GPIO_PIN(GPIOD, 1)  // PD.01
#define LCD_RST_GPIO                    GPIO_PIN(GPIOD, 3)  // PD.03
#define LCD_SPI                         SPI3
#define LCD_GPIO_AF                     LL_GPIO_AF_6

// SD card: SDIO on its fixed pins (PC.08 to PC.12, PD.02). The card detect
// line (PC.05) is left out as on the Tango 2, FreedomTX ignores it too.
#define SD_SDIO_DMA                     DMA2
#define SD_SDIO_DMA_STREAM              DMA2_Stream3
#define SD_SDIO_DMA_CHANNEL             LL_DMA_CHANNEL_4
#define SD_SDIO_DMA_IRQn                DMA2_Stream3_IRQn
#define SD_SDIO_DMA_IRQHANDLER          DMA2_Stream3_IRQHandler
#define SD_SDIO_CLK_DIV(fq)             ((48000000 / (fq)) - 2)
#define SD_SDIO_INIT_CLK_DIV            SD_SDIO_CLK_DIV(400000)
#define SD_SDIO_TRANSFER_CLK_DIV        SD_SDIO_CLK_DIV(24000000)

// Audio
#define AUDIO_OUTPUT_GPIO               GPIO_PIN(GPIOA, 4)  // PA.04
#define AUDIO_MUTE_GPIO                 GPIO_PIN(GPIOE, 0)  // PE.00
#define AUDIO_DMA                       DMA1
#define AUDIO_DMA_Stream                DMA1_Stream5
#define AUDIO_DMA_Stream_IRQn           DMA1_Stream5_IRQn
#define AUDIO_DMA_Stream_IRQHandler     DMA1_Stream5_IRQHandler
#define AUDIO_TIMER                     TIM6
