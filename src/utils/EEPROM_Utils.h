#pragma once

// -----------------------------------------------------------------------------
//  The saved game.
//
//  The Arduboy original kept the game, level, men and score in EEPROM (from
//  byte 175, marked with "LR"). CHGame has no EEPROM: the same values are a
//  save:: record in flash. They are read once at start-up into `saved`; each
//  change is written at the end of that frame (CH::saveLater). A change that
//  leaves the values as they were writes nothing, as eeprom_update_byte()
//  did not.
// -----------------------------------------------------------------------------

#include <string.h>
#include "../platform/Platform.h"
#include "Enums.h"

class EEPROM_Utils {

  public:

    EEPROM_Utils(){};

    static void initEEPROM(bool forceClear);
    static uint8_t getGameNumber();
    static uint8_t getLevelNumber();
    static uint8_t getMen();
    static void saveLevelNumber(uint8_t levelNumber);

    static void getSavedGameData(Level *level, Player *player);
    static void saveGameData(Level *level, Player *player);
    static void setGameNumber(uint8_t val);

  private:

    struct SaveData {
      uint8_t gameNumber;
      uint8_t levelNumber;
      uint8_t menLeft;
      uint8_t reserved;
      uint16_t score;
    };

    static constexpr uint32_t SaveMagic = save::magic("LRCH");
    static constexpr uint8_t SaveVersion = 1;

    static SaveData saved;
    static bool loaded;

    static void update(const SaveData &data);

};

EEPROM_Utils::SaveData EEPROM_Utils::saved;
bool EEPROM_Utils::loaded = false;


/* ----------------------------------------------------------------------------
 *   Store a change, if it is one.
 */
void EEPROM_Utils::update(const SaveData &data) {

  if (memcmp(&data, &saved, sizeof(saved)) == 0) return;

  saved = data;
  CH::saveLater(SaveMagic, SaveVersion, &saved, sizeof(saved));

}


/* ----------------------------------------------------------------------------
 *   Is there a saved game?  If not (or if forceClear), start a new one.
 */
void EEPROM_Utils::initEEPROM(bool forceClear) {

  if (!loaded) {
    loaded = true;
    if (!forceClear && save::load(SaveMagic, SaveVersion, saved)) return;
    forceClear = true;
  }

  if (forceClear) {

    SaveData data = {};
    data.gameNumber = 1;
    data.levelNumber = 1;
    data.menLeft = 5;
    data.score = 0;

    update(data);

  }

}


/* -----------------------------------------------------------------------------
 *   Get the current game number.
 */
uint8_t EEPROM_Utils::getGameNumber() {

  return saved.gameNumber;

}


/* -----------------------------------------------------------------------------
 *   Get the current level number.
 */
uint8_t EEPROM_Utils::getLevelNumber() {

  return saved.levelNumber;

}


/* -----------------------------------------------------------------------------
 *   Get the number of men remaining.
 */
uint8_t EEPROM_Utils::getMen() {

  return saved.menLeft;

}

/* -----------------------------------------------------------------------------
 *   Save the current level number.
 */
void EEPROM_Utils::saveLevelNumber(uint8_t levelNumber) {

  SaveData data = saved;
  data.levelNumber = levelNumber;
  update(data);

}


/* -----------------------------------------------------------------------------
 *   Get saved game data.
 */
void EEPROM_Utils::getSavedGameData(Level *level, Player *player) {

  level->setLevelNumber(saved.levelNumber);
  player->setMen(saved.menLeft);
  player->setScore(saved.score);

}


/* -----------------------------------------------------------------------------
 *   Save game data.
 */
void EEPROM_Utils::saveGameData(Level *level, Player *player) {

  SaveData data = saved;
  data.levelNumber = level->getLevelNumber();
  data.menLeft = player->getMen();
  data.score = player->getScore();
  update(data);

}


/* -----------------------------------------------------------------------------
 *   Save game number.
 */
void EEPROM_Utils::setGameNumber(uint8_t val) {

  SaveData data = saved;
  data.gameNumber = val;
  update(data);

}
