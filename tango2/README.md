# EdgeTX for the TBS Tango 2 and Mambo

Unofficial port of [EdgeTX](https://github.com/EdgeTX/edgetx) to the **TBS Tango 2** and **TBS Mambo** RC transmitters.
It is based on the [Tango 2 port by Sergio de Falco](https://github.com/SGr33n/tango2-edgetx), see `NOTICE`.

---

## Hardware

| Component | Details |
|-----------|---------|
| MCU | STM32F407xG — 168 MHz, 1MB flash, 192KB RAM, 64KB of it CCM |
| Display | 128×96 4-bit OLED via SPI3 (EdgeTX GUI draws natively at 128×96, 4 bit per pixel) |
| RF co-processor | TBS Crossfire blob in upper 256KB of flash (0x080C0000) |
| Sticks | Hall-effect sensors — read by crossfire co-processor, not ADC |
| Storage | MicroSD via SDIO |
| Battery | 1S LiPo with USB charging |
| LED | 1× WS2812 RGB |
| Haptic | Motor driver via TIM3 PWM |

---

## Project Structure

This repository is the EdgeTX fork itself: upstream EdgeTX plus the Tango 2
target, with the porting project in `tango2/`.

```
<repo root>/
├── radio/  cmake/  companion/ ...   EdgeTX tree (Tango 2 target included)
└── tango2/
    ├── README.md  NOTICE
    └── tools/    SD-card builder and the bw128x96 SD overlay
```

```bash
git clone --recurse-submodules https://github.com/SGr33n/tango2-edgetx.git
```

The FreedomTX reference tree is not versioned here — clone it inside the repo
when needed (it is excluded from git):

```bash
git clone --branch 2.3-freedomtx https://github.com/tbs-fpv/freedomtx.git
```

SD card contents and build output are likewise local only: reproducible
from the official EdgeTX package (`tango2/tools/make-sdcard.sh`).

### New files in the EdgeTX tree

```
radio/src/targets/tango2/
├── CMakeLists.txt           # Build configuration
├── hal.h                    # All GPIO/peripheral pin assignments
├── board.h                  # Board constants (battery, flash layout)
├── board.cpp                # boardInit(), boardOff()
├── crossfire_driver.h       # Crossfire co-processor public API
├── crossfire_driver.cpp     # Full crossfire driver
├── crossfire_shared_mem.h   # Shared memory interface with crossfire blob
├── backlight_driver.cpp
├── haptic_driver.cpp
├── lcd_driver_spi.cpp
├── crossfire_sd.h/.cpp      # SD file service for the blob (CRSF 0x3A, only under /CROSSFIRE/)
├── agent_usb.h/.cpp         # USB «TBS Agent» mode: bridge between TBS Agent (WebHID) and the blob
├── usbd_hid_agent.h/.c      # vendor HID class 04D8:F94C used by the Agent mode
├── tango2_log.h/.cpp        # optional event log (-DTANGO2_LOG=ON), one file per boot
├── flash_backup.h/.cpp      # read-only backup of the whole internal flash to the SD card
├── usb_charger_driver.cpp
└── usb_descriptor.h

radio/src/targets/mambo/     # what differs on the Mambo: pins, LCD driver, trim keys

radio/src/boards/generic_stm32/linker/stm32f40x_tango2/
├── layout.ld                # Memory map (768K flash, CCM at +1KB offset)
└── extra_sections.ld        # Includes generic + adds safety ASSERT

radio/src/boards/hw_defs/tango2.json   # ADC/switch hardware definitions
radio/src/boards/hw_defs/mambo.json    # the same for the Mambo
```

---

## Build

**Prerequisites**: `arm-none-eabi-gcc`, `cmake`, Python 3.

```bash
cd edgetx

# Configure
cmake -B build/tango2/arm-none-eabi \
  -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain/arm-none-eabi.cmake \
  -DPCB=TANGO2 \
  -DTRANSLATIONS=EN

# Build firmware
cmake --build build/tango2/arm-none-eabi --target firmware

# Outputs (nested one level down): build/tango2/arm-none-eabi/arm-none-eabi/
#   firmware.bin        <- the file to flash with the TBS-bootloader flashers
#                          (for example the one on the website); starts at 0x0800C000,
#                          never use it with DFU/Buddy stock
#   radio/src/firmware.map
```
---

## TBS Mambo

The Mambo has the same processor, memory map, TBS bootloader and closed RF firmware interface, so `-DPCB=MAMBO` builds
it from the same target. Shared code is guarded by `RADIO_FAMILY_TBS`, real differences by `RADIO_MAMBO`:

| | Tango 2 | Mambo |
|---|---|---|
| Display | 128×96 4-bit OLED | 128×64 monochrome LCD with backlight |
| Internal module | Crossfire | Tracer |
| Pots | none | 2 |
| Trims | by the roller | keys on a resistor ladder |
| Switches | SA-SF | SA-SF, SA-SD with 3 positions |
| RGB LED | yes | no |

It has not been run on a Mambo yet. `tools/mambo-flash/README.txt` describes its uploader, which speaks the USB protocol
of the TBS bootloader. Holding PAGE while plugging in the USB cable starts that bootloader.

---

## Flash Layout

```
0x08000000  48KB   TBS bootloader (BOOTLOADER_SIZE=0xC000) — do NOT overwrite
0x0800C000 720KB   EdgeTX firmware  ← our firmware lives here
0x080C0000 256KB   TBS Crossfire co-processor blob — do NOT overwrite
```

**Before flashing, read the instructions on https://wingman.sergiodefalco.com (including the page called "SD").** In short: flash the raw
`firmware.bin` through the TBS bootloader (radio in the bootloader: key E held while plugging the USB cable) with
the flasher on the website; it writes only the app area `0x0800C000-0x080BFFFF`. Recovery: the original firmware
can be restored with TBS Agent. Never EdgeTX's `flash*` targets, never raw `firmware.bin` via DFU, never
`bootloader.bin`.

### Backing up the flash

Radio Setup, last page (Version), **Save flash to SD** copies the whole 1 MB of internal flash (TBS bootloader, EdgeTX,
Crossfire firmware) to `/BACKUP/flash-NNN.bin`. It only reads the flash and never overwrites an earlier backup. The
file is read back and compared with the flash, and gets its `.bin` name only when every byte matches.

`/BACKUP/flash-NNN.txt` next to it holds the size (1048576 bytes), the CRC32 checksums and the chip's read protection
level (RDP, also shown on the radio). After copying the files to a computer, compare the CRC32 there:

```bash
python3 -c "import zlib,sys; print('%08x' % zlib.crc32(open(sys.argv[1],'rb').read()))" flash-001.bin
```

The backup holds TBS software and data of that one radio (its hardware ID and serial number): keep it private, do not
publish it or add it to this repository. It does not contain FreedomTX, which EdgeTX has replaced by then.

The crossfire blob is a standalone STM32 application. EdgeTX runs it as a FreeRTOS task
and communicates via a shared struct at CCM base (0x10000000).

**Flash address: `0x0800C000`** (verified from firmware.elf `.isr_vector` VMA).

---

## Current Status

### Seen working on a Tango 2 by the author of the port, with builds before the merge with the Mambo work

- Display 128×96 4 bit, rotary encoder and keys, SD card, audio, haptic, status LED, battery voltage
- Hall sticks (through the blob) with a 9-point calibration page, rotary trims
- Crossfire co-processor: bind, telemetry, link statistics, shutdown with the configuration saved
  (`/CROSSFIRE/EEPROM.bin`), receiver update; external module
- USB Storage, USB Serial menu entry, and the USB «TBS Agent» mode: TBS Agent M updates the Crossfire
  (blob) and writes the receiver packs to `/CROSSFIRE/OTA/`
- Charging LED, RTC (set by hand in Radio Setup)

### Compiled and tested on a computer only

- The TBS Mambo
- On the Tango 2: the later changes to the module bay, the internal RF at start-up, the flash backup, and the blob's
  interrupt and SysTick handling

### Out of scope

- Updating the radio's own firmware from TBS Agent, the ESP32 WiFi module (runs by itself, own web page), the EdgeTX
  bootloader (would overwrite the TBS one).

---

## Key Architecture Notes

### Why a custom linker script?

EdgeTX's generic STM32F4 linker puts `.data` at CCM origin `0x10000000` — the same
address where the crossfire blob expects to find `CrossfireSharedData`. This would
silently corrupt the IPC struct at boot.

The fix: `stm32f40x_tango2/layout.ld` starts CCM at `0x10000400`, reserving the first
1KB for the crossfire struct. A linker ASSERT verifies this at every build.

### Why does the mixer not `mixerSchedulerISRTrigger()` from crossfire?

The crossfire blob sets `mixer_schedule = 1` in shared memory to request a mixer run
(FreedomTX pattern). In EdgeTX, the mixer scheduler already runs on its own timer
(TIM12; 4 ms by default, or the internal CRSF module period / blob timing sync).
Calling `mixerSchedulerISRTrigger()` from `crossfireServiceLoop()` would double-trigger
the mixer at random times. The flag is simply cleared.

### TIM8 + TIM13 composite handler

TIM8 (external module) and TIM13 (crossfire notification timer) share `TIM8_UP_TIM13_IRQn`.
`module_ports.cpp` normally defines `TIM8_UP_TIM13_IRQHandler` via the
`EXTMODULE_TIMER_IRQHandler` macro. For Tango 2, that macro is renamed to
`_tango2_extmodule_tim8_update_isr` in `hal.h`, allowing `crossfire_driver.cpp` to own
the real vector and dispatch to both TIM8 and TIM13 handlers.

The TIM8 part only runs when TIM8 itself asked for the interrupt (update interrupt enabled and
pending): its handler stops the pulse train, and a TIM13 interrupt in the middle of a frame would
otherwise cut what is being sent to the external module. Stopping the external module leaves the
shared vector enabled (`EXTMODULE_TIMER_IRQ_SHARED`), or the blob would lose its timer.

### Module bay wiring (from FreedomTX, not yet confirmed on a radio)

- **PC.06** is the bay's PPM / serial output. FreedomTX flips its polarity for the Tango 2 only
  (`tbs/extmodule_driver.cpp`), so the board inverts it compared with other radios:
  `EXTMODULE_TIMER_OUTPUT_INVERTED` flips every timer-driven protocol (PPM, Multi, SBUS, DSM2).
- **PC.07** is not a receive line: it switches the polarity of the S.PORT receive path and FreedomTX
  always holds it high. `boardInitModulePorts()` does the same (`TELEMETRY_RX_POLARITY_GPIO`).
- **USART3 (PD.08/PD.09, direction PE.04)** is the half-duplex S.PORT line: CRSF / ELRS, Ghost and
  the telemetry of the other modules.
- Protocols that need a real two-wire UART on the bay (AFHDS3, PXX2) cannot work: there is no
  receive pin and the transmit pin is inverted.
- The first mainboard (V1) has no module bay: the external module is disabled there, as in FreedomTX.

### Internal RF at start-up

The blob starts with `CRSF_FLAG_RF_OFF` set and EdgeTX clears it when it starts the internal module
(`pulsesStart()`), so nothing is transmitted during the start-up checks, when the channels in shared
memory are still all zero.

### "Subsystems" firmware (not needed)

The TBS OTA update process also flashes "Subsystems" firmware. This is the ESP32
WiFi/agent UI firmware on a completely separate chip. EdgeTX does not use the ESP32;
it does not need to be flashed or interacted with.

---

## Reference

- **FreedomTX** (TBS's EdgeTX fork, source of truth for hardware config): `freedomtx/`
- **EdgeTX upstream**: https://github.com/EdgeTX/edgetx
- **TBS Crossfire protocol**: documented in FreedomTX `radio/src/io/crsf/`
- **STM32F407 reference manual**: RM0090
