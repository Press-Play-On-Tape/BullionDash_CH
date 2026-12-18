#include "src/utils/CHGameExt.h"
#include "src/utils/Utils.h"


// ------------------------------------------------------------------------------------------
//  Render the screen, players and scoreboard ..
// ------------------------------------------------------------------------------------------

void renderScreen() {

  if (chGame.everyXFrames(12)) flashPlayer = !flashPlayer;

  if (gameState != GameState::NextLevel && gameState != GameState::GameOver && gameState != GameState::RestartLevel) {

    renderLevelElements();


    // Draw player ..

    if (gameState == GameState::LevelPlay || flashPlayer) {

      bool flip = (static_cast<int8_t>(player.getStance()) < 0);
      chGame.drawImage(player.getX(), player.getY(), men[absT(static_cast<int8_t>(player.getStance()))], flip);

    }

    renderEnemies();
    renderArrows();

  }


  // Draw entry rectangle ..

  renderEntryRectangle();


  // Draw footer ..

  chGame.fillRect(0, PLAY_HEIGHT, WIDTH, HEIGHT - PLAY_HEIGHT, BLACK);


  // Draw scoreboard ..

  renderScoreboard();

}


// ------------------------------------------------------------------------------------------
//  Render the level elements (bricks, ladders, rails, etc) ..
// ------------------------------------------------------------------------------------------

void renderLevelElements() {

  for (uint8_t y = 0; y < level.getHeight(); y++) {

    for (uint8_t x = 0; x < level.getWidth() * 2; x++) {

      const auto tx = level.getXOffset() + (x * GRID_SIZE);
      const auto ty = level.getYOffset() + (y * GRID_SIZE);

      if (tx > -GRID_SIZE && tx < WIDTH && ty > -GRID_SIZE && ty < PLAY_HEIGHT) {


        LevelElement element = (LevelElement)level.getLevelData(x, y);

        if (static_cast<uint8_t>(element) > 0) Sprites::drawOverwrite(tx, ty, levelElementImgs, static_cast<uint8_t>(element));

        if (element >= LevelElement::Brick_1 && element <= LevelElement::Brick_4) {

          Sprites::drawOverwrite(tx, ty - GRID_SIZE, brickDiggingImgs, static_cast<uint8_t>(element) - static_cast<uint8_t>(LevelElement::Brick_1));

        }

      }

    }

  }

}


// ------------------------------------------------------------------------------------------
//  Render the enemies ..
// ------------------------------------------------------------------------------------------

void renderEnemies() {

  // The enemies have their own images (enemyImgs, from Images/EnemyX.png),
  // except for rebirth, which borrows the player's: those frames are drawn
  // through LR_EnemyRemap (the "enemy:" line of Images/palette.txt).

  for (uint8_t x = 0; x < NUMBER_OF_ENEMIES; x++) {

    Enemy *enemy = &enemies[x];

    if (enemy->getEnabled()) {

      const auto ex = enemy->getX() + level.getXOffset();
      const auto ey = enemy->getY() + level.getYOffset();

      auto dx = ex;
      auto dy = ey;
      uint8_t const * image = enemy0;
      bool flip = false;

      switch (enemy->getEscapeHole()) {

        case EscapeHole::None:
          flip = (static_cast<int8_t>(enemy->getStance()) < 0);
          image = enemyImgs[absT(static_cast<int8_t>(enemy->getStance()))];
          break;

        case EscapeHole::Wait1 ... EscapeHole::WaitMax:
          break;

        case EscapeHole::Wiggle1:
        case EscapeHole::Wiggle2:
        case EscapeHole::Wiggle5:
        case EscapeHole::Wiggle6:
          dx = ex - 1;
          break;

        case EscapeHole::Wiggle3:
        case EscapeHole::Wiggle4:
        case EscapeHole::Wiggle7:
        case EscapeHole::Wiggle8:
          dx = ex + 1;
          break;

        case EscapeHole::MoveUp9 ... EscapeHole::MoveUp10:
          dy = ey - 2;
          image = enemy5;
          break;

        case EscapeHole::MoveUp7 ... EscapeHole::MoveUp8:
          dy = ey - 4;
          image = enemy6;
          break;

        case EscapeHole::MoveUp5 ... EscapeHole::MoveUp6:
          dy = ey - 6;
          image = enemy5;
          break;

        case EscapeHole::MoveUp3 ... EscapeHole::MoveUp4:
          dy = ey - 8;
          image = enemy6;
          break;

        case EscapeHole::MoveUp1 ... EscapeHole::MoveUp2:

          dy = ey - 10;
          image = enemy5;

          enemy->setY(enemy->getY() - 10);
          enemy->setEscapeHole(EscapeHole::None);
          setDirectionAfterHoleEscape(enemy);

          break;

        default:
          // Uncomment this if man_StandingStill being default is an issue
          // will increase code size by ~30 bytes
          //continue;
          break;

        }

        const bool reborn = (image == man_Rebirth_1 || image == man_Rebirth_2 || image == man_Rebirth_3);
        CH::setRemap(reborn ? LR_EnemyRemap : nullptr);
        chGame.drawImage(dx, dy, image, flip);
        CH::setRemap(nullptr);

    }

  }

}


// ------------------------------------------------------------------------------------------
//  Render arrows that point to the enemies ..
// ------------------------------------------------------------------------------------------

#ifdef TWO_ARROW_SIZES

// ------------------------------------------------------------------------------------------
//  Render the arrows that indicate enemy positions ..
//
void renderArrows() {

  renderArrows(true);
  renderArrows(false);
  
}


// ------------------------------------------------------------------------------------------
//  Render the arrows that indicate enemy positions.  Render small arrows first followed by
//  the larger ones.
//
void renderArrows(bool smallArrows) {

  int16_t px = player.getX() - level.getXOffset();
  int16_t py = player.getY() - level.getYOffset();

  for (uint8_t x = 0; x < NUMBER_OF_ENEMIES; x++) {

    Enemy *enemy = &enemies[x];

    if (enemy->getEnabled()) {

      int16_t dx = px - enemy->getX();
      int16_t dy = py - enemy->getY();

      uint16_t absDX = (dx > 0 ? absT(-level.getXOffset() - enemy->getX()) : absT(enemy->getX() + level.getXOffset() - WIDTH));
      uint16_t absDY = (dy > 0 ? absT(-level.getYOffset() - enemy->getY()) : absT(enemy->getY() + level.getYOffset() - HEIGHT_LESS_TOOLBAR));

      uint8_t picX = 255;
      uint8_t picY = 155;

      uint8_t const * image = arrow_TL;
      
      if (player.getY() - dy < -9) {

        if (player.getX() - dx < -1) {

          if (smallArrows && absDX > ARROW_SMALL_DIST_X_LEFT && absDY > ARROW_SMALL_DIST_Y_TOP) {

            picX = 0;
            picY = 0;
            
            image = arrow_TL_Sml;
            
          }
          else if (!smallArrows && absDX <= ARROW_SMALL_DIST_X_LEFT && absDY <= ARROW_SMALL_DIST_Y_TOP) {

            picX = 0;
            picY = 0;

            image = arrow_TL;

          }
          
        }
        else if (player.getX() - dx > 123) {

          if (smallArrows && absDX > ARROW_SMALL_DIST_X_RIGHT && absDY > ARROW_SMALL_DIST_Y_TOP) {

            picX = 123;
            picY = 0;

            image = arrow_TR_Sml;

          }
          else if (!smallArrows && absDX <= ARROW_SMALL_DIST_X_RIGHT && absDY <= ARROW_SMALL_DIST_Y_TOP) {

            picX = 123;
            picY = 0;

            image = arrow_TR;

          }

        }
        else {

          if (smallArrows && absDY > ARROW_SMALL_DIST_Y_TOP) {

            picX = player.getX() - dx + 1;
            picY = 0;

            image = arrow_TM_Sml;

          }
          else if (!smallArrows && absDY < ARROW_SMALL_DIST_Y_TOP) {

            picX = player.getX() - dx + 1;
            picY = 0;

            image = arrow_TM;

          }

        }

      }

      else if (player.getY() - dy > HEIGHT_LESS_TOOLBAR - 4) { 

        if (player.getX() - dx < -1) {

          if (smallArrows && absDX > ARROW_SMALL_DIST_X_LEFT && absDY > ARROW_SMALL_DIST_Y_BOTTOM) {

            picX = 0;
            picY = HEIGHT_LESS_TOOLBAR - 6;

            image = arrow_BL_Sml;

          }
          else if (!smallArrows && absDX <= ARROW_SMALL_DIST_X_LEFT && absDY <= ARROW_SMALL_DIST_Y_BOTTOM) {

            picX = 0;
            picY = HEIGHT_LESS_TOOLBAR - 6;

            image = arrow_BL;

          }
          
        }
        else if (player.getX() - dx > 123) {

          if (smallArrows && absDX > ARROW_SMALL_DIST_X_RIGHT && absDY > ARROW_SMALL_DIST_Y_BOTTOM) {

            picX = 123;
            picY = HEIGHT_LESS_TOOLBAR - 6;

            image = arrow_BR_Sml;

          }
          else if (!smallArrows && absDX <= ARROW_SMALL_DIST_X_RIGHT && absDY <= ARROW_SMALL_DIST_Y_BOTTOM) {

            picX = 123;
            picY = HEIGHT_LESS_TOOLBAR - 6;

            image = arrow_BR;

          }

        }
        else {

          if (smallArrows && absDY > ARROW_SMALL_DIST_Y_BOTTOM) {

            picX = player.getX() - dx + 1;
            picY = HEIGHT_LESS_TOOLBAR - 5;

            image = arrow_BM_Sml;

          }
          else if (!smallArrows && absDY <= ARROW_SMALL_DIST_Y_BOTTOM) {

            picX = player.getX() - dx + 1;
            picY = HEIGHT_LESS_TOOLBAR - 5;

            image = arrow_BM;

          }

        }

      }
      else {

        if (player.getX() - dx < -4) {

          if (smallArrows && absDX > ARROW_SMALL_DIST_X_LEFT) {

            picX = 0;
            picY = player.getY() - dy;

            image = arrow_ML_Sml;

          }
          else if (!smallArrows && absDX <= ARROW_SMALL_DIST_X_LEFT) {

            picX = 0;
            picY = player.getY() - dy;

            image = arrow_ML;

          }          
          
        }
        else if (player.getX() - dx > 123) {

          if (smallArrows && absDX > ARROW_SMALL_DIST_X_RIGHT) {

            picX = 124;
            picY = player.getY() - dy;

            image = arrow_MR_Sml;

          }
          else if (!smallArrows && absDX <= ARROW_SMALL_DIST_X_RIGHT) {           

            picX = 124;
            picY = player.getY() - dy;

            image = arrow_MR;

          }

        }

      }

      if (picX != 255) {

        chGame.drawImage(picX, picY, image);

      }

    }

  }

}

#endif

#ifndef TWO_ARROW_SIZES

void renderArrows() {

  int16_t px = player.getX() - level.getXOffset();
  int16_t py = player.getY() - level.getYOffset();

  for (uint8_t x = 0; x < NUMBER_OF_ENEMIES; x++) {

    Enemy *enemy = &enemies[x];

    if (enemy->getEnabled()) {

      int16_t dx = px - enemy->getX();
      int16_t dy = py - enemy->getY();

      uint8_t picX = 255;
      uint8_t picY = 155;

      uint8_t const * image = arrow_TL;
      
      if (player.getY() - dy < -9) {

        if (player.getX() - dx < -1) {

          picX = 0;
          picY = 0;
          
          image = arrow_TL_Sml;
          
        }
        else if (player.getX() - dx > 123) {

          picX = 123;
          picY = 0;

          image = arrow_TR_Sml;

        }
        else {

          picX = player.getX() - dx + 1;
          picY = 0;

          image = arrow_TM_Sml;

        }

      }

      else if (player.getY() - dy > HEIGHT_LESS_TOOLBAR - 4) { 

        if (player.getX() - dx < -1) {

          picX = 0;
          picY = HEIGHT_LESS_TOOLBAR - 6;

          image = arrow_BL_Sml;
          
        }
        else if (player.getX() - dx > 123) {

          picX = 123;
          picY = HEIGHT_LESS_TOOLBAR - 6;

          image = arrow_BR_Sml;

        }
        else {

          picX = player.getX() - dx + 1;
          picY = HEIGHT_LESS_TOOLBAR - 5;

          image = arrow_BM_Sml;

        }

      }
      else {

        if (player.getX() - dx < -4) {

          picX = 0;
          picY = player.getY() - dy;

          image = arrow_ML_Sml;
          
        }
        else if (player.getX() - dx > 123) {

          picX = 124;
          picY = player.getY() - dy;

          image = arrow_MR_Sml;

        }

      }

      if (picX != 255) {

        chGame.drawImage(picX, picY, image);

      }

    }

  }

}

#endif


// ------------------------------------------------------------------------------------------
//  Render the entry / exit rectangle ..
// ------------------------------------------------------------------------------------------

// How far the frame comes in from the top and bottom, introRect pixels in
// from the sides: scaled so that it closes the play area in the same
// LEVEL_ANIMATION_BANNER_WIDTH frames whatever the screen's height (on the
// Arduboy's 55-row play area, it was introRect itself).
//
int8_t irisInsetY(int8_t insetX) {

  if (insetX <= 0) return insetX;
  return (insetX * PLAY_HEIGHT + (2 * LEVEL_ANIMATION_BANNER_WIDTH) - 1) / (2 * LEVEL_ANIMATION_BANNER_WIDTH);

}

void renderEntryRectangle() {

  if (gameState == GameState::LevelEntryAnimation || gameState == GameState::LevelExitAnimation) {

    const int8_t insetX = introRect;
    const int8_t insetY = irisInsetY(introRect);
    const int16_t innerW = WIDTH - (insetX * 2);
    const int16_t innerH = PLAY_HEIGHT - (insetY * 2);


    // The frame's inner edge: a dotted rectangle ..

    if (innerW > 0 && innerH > 0) {
      chGame.drawRect(insetX, insetY, innerW, innerH, BLACK);
    }

    chGame.drawHorizontalDottedLine(0, 128, insetY);
    chGame.drawHorizontalDottedLine(0, 128, PLAY_HEIGHT - 1 - insetY);
    chGame.drawVerticalDottedLine(0, PLAY_HEIGHT, insetX);
    chGame.drawVerticalDottedLine(0, PLAY_HEIGHT, 127 - insetX);


    // .. and black outside it.

    if (insetY > 0) {
      chGame.fillRect(0, 0, WIDTH, insetY, BLACK);
      chGame.fillRect(0, PLAY_HEIGHT - insetY, WIDTH, insetY, BLACK);
    }

    if (insetX > 0) {
      chGame.fillRect(0, 0, insetX, PLAY_HEIGHT, BLACK);
      chGame.fillRect(WIDTH - insetX, 0, insetX, PLAY_HEIGHT, BLACK);
    }

    if( gameState == GameState::LevelEntryAnimation) {

      introRect--;

      if (introRect == -1) gameState = GameState::LevelFlash;

    }
    else {

      introRect++;

      // Game over, restart level or next level ?
      if (introRect == LEVEL_ANIMATION_BANNER_WIDTH) gameState = player.getNextState();

    }

  }
  else if (gameState == GameState::NextLevel || gameState == GameState::RestartLevel || gameState == GameState::GameOver) {

    if(gameState == GameState::RestartLevel) {

      chGame.drawImage(42, MESSAGE_Y + 25, tryAgain);

    }
    else if(gameState == GameState::GameOver) {

      chGame.drawImage(43, MESSAGE_Y + 25, gameOver);

    }
    else {

      uint8_t levelNumber = level.getLevelNumber();
      Sprites::drawOverwrite(72, MESSAGE_Y + 25, numbers, levelNumber / 100);
      levelNumber = levelNumber - (levelNumber / 100) * 100;
      Sprites::drawOverwrite(77, MESSAGE_Y + 25, numbers, levelNumber / 10);
      Sprites::drawOverwrite(82, MESSAGE_Y + 25, numbers, levelNumber % 10);

      chGame.drawImage(43, MESSAGE_Y + 25, levelChange);

    }

    chGame.drawHorizontalDottedLine(41, 87, MESSAGE_Y + 22);
    chGame.drawHorizontalDottedLine(41, 87, MESSAGE_Y + 32);
  
  }

}


// ------------------------------------------------------------------------------------------
//  Render the scorebaord ..
//
void renderScoreboard() {


  // Score ..
  Sprites::drawOverwrite(0, SCOREBOARD_Y, HUD_00, 0);
  {
      uint16_t score = player.getScore();
      uint8_t digits[6] = {};
      extractDigits(digits, score);
      
      for(uint8_t i = 0, x = 53; i < 6; ++i, x -= 5) {
        Sprites::drawOverwrite(x, SCOREBOARD_Y + 1, numbers, digits[i]);
      }
  }


  // Men left ..

  uint8_t menLeft = player.getMen();
  Sprites::drawOverwrite(61, SCOREBOARD_Y, HUD_01, 0);
  Sprites::drawOverwrite(81, SCOREBOARD_Y + 1, numbers, menLeft / 10);
  Sprites::drawOverwrite(86, SCOREBOARD_Y + 1, numbers, menLeft % 10);


  // Gold or level ..
  
  if (gameState == GameState::LevelPlay) {

    uint8_t goldLeft = level.getGoldLeft();
    Sprites::drawOverwrite(94, SCOREBOARD_Y, HUD_02, 0);
    Sprites::drawOverwrite(117, SCOREBOARD_Y + 1, numbers, goldLeft / 10);
    Sprites::drawOverwrite(122, SCOREBOARD_Y + 1, numbers, goldLeft % 10);

  }
  else {

    uint8_t levelNumber = level.getLevelNumber();
    Sprites::drawOverwrite(94, SCOREBOARD_Y, HUD_03, 0);
    
    const auto divT = div(levelNumber, 100);
    Sprites::drawOverwrite(112, SCOREBOARD_Y + 1, numbers, divT.quot);
    levelNumber = divT.rem;
    Sprites::drawOverwrite(117, SCOREBOARD_Y + 1, numbers, levelNumber / 10);
    Sprites::drawOverwrite(122, SCOREBOARD_Y + 1, numbers, levelNumber % 10);

  }

}
