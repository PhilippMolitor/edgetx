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
 */

#include "firmwares/boards.h"
#include "firmwares/eeprominterface.h"
#include "firmwares/generalsettings.h"
#include "firmwares/moduledata.h"
#include "gtests.h"

// The Tango 2 combines properties no other radio has together: a 128x96 4-bit
// OLED, the 128x64 name lengths, a 10..30 contrast range and an internal
// Crossfire module only.
class Tango2 : public ::testing::Test
{
 protected:
  void SetUp() override
  {
    previous = Firmware::getCurrentVariant();
    fw = Firmware::getFirmwareForFlavour("tango2");
    ASSERT_NE(fw, nullptr);
    ASSERT_EQ(fw->getBoard(), Board::BOARD_TBS_TANGO2);
    Firmware::setCurrentVariant(fw);
  }

  void TearDown() override { Firmware::setCurrentVariant(previous); }

  const Board::Type board = Board::BOARD_TBS_TANGO2;
  Firmware *fw = nullptr;
  Firmware *previous = nullptr;
};

TEST_F(Tango2, HardwareDefinition)
{
  EXPECT_EQ(Boards::getManufacturer(board), QString("TBS"));
  EXPECT_EQ(Boards::getCapability(board, Board::LcdWidth), 128);
  EXPECT_EQ(Boards::getCapability(board, Board::LcdHeight), 96);
  EXPECT_EQ(Boards::getCapability(board, Board::LcdDepth), 4);
  EXPECT_TRUE(Boards::getCapability(board, Board::LcdOLED));
  EXPECT_EQ(Boards::getCapability(board, Board::Sticks), 4);
  EXPECT_EQ(Boards::getCapability(board, Board::Pots), 0);
  EXPECT_EQ(Boards::getCapability(board, Board::Switches), 6);
  EXPECT_EQ(Boards::getCapability(board, Board::NumTrims), 4);
}

TEST_F(Tango2, NameLengthsMatchFirmware)
{
  EXPECT_EQ(fw->getCapability(ModelName), 10);
  EXPECT_EQ(fw->getCapability(FlightModesName), 6);
  EXPECT_EQ(fw->getCapability(TimersName), 3);
  EXPECT_EQ(fw->getCapability(ChannelsName), 4);
  EXPECT_EQ(fw->getCapability(InputsLength), 3);
}

TEST_F(Tango2, DefaultSettingsMatchFirmware)
{
  EXPECT_EQ(Boards::getCapability(board, Board::MinContrast), 10);
  EXPECT_EQ(Boards::getCapability(board, Board::MaxContrast), 30);

  GeneralSettings settings;
  EXPECT_EQ(settings.contrast, 20u);
  EXPECT_EQ(settings.vBatWarn, 34u);
  // stored with a -9 V and a -12 V offset, in 100 mV
  EXPECT_EQ(settings.vBatMin + 90, 33);
  EXPECT_EQ(settings.vBatMax + 120, 42);
}

TEST_F(Tango2, InternalModuleIsCrossfireOnly)
{
  EXPECT_EQ(Boards::getDefaultInternalModules(board),
            (int)MODULE_TYPE_CROSSFIRE);
  EXPECT_EQ(Boards::getSupportedInternalModules(board),
            QList<int>({(int)MODULE_TYPE_NONE, (int)MODULE_TYPE_CROSSFIRE}));
  EXPECT_TRUE(ModuleData::isAvailable(PULSES_CROSSFIRE, 0));
  EXPECT_FALSE(ModuleData::isAvailable(PULSES_MULTIMODULE, 0));
  EXPECT_TRUE(ModuleData::isAvailable(PULSES_CROSSFIRE, 1));
  EXPECT_TRUE(ModuleData::isAvailable(PULSES_MULTIMODULE, 1));
}
