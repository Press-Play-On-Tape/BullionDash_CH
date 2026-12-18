#include "src/utils/CHGameExt.h"


// --------------------------------------------------------------------------------------
//  The title (CHGame): a wall of bricks (Images/banner_brick.png) lays itself
//  from the ground up, a band and a corridor are dug out of it, the words
//  (Images/banner_wordsonly.png) drop in and bounce, shaking the wall. Then a
//  shine runs across the words, gold glints in the wall and, in the corridor,
//  the runner collects the gold with two enemies after him.
//
//  A skips to the finished title; A again goes on to the game select.
// --------------------------------------------------------------------------------------

namespace Title {

  constexpr uint8_t BrickW = 16, BrickH = 8, Rows = 16, Columns = 9;

  // Brick rows dug out: a band behind the words, and the corridor for the
  // chase. Bullion Dash's words are 63 high (Lode Runner's 57), so its band
  // is a row taller each way and the corridor a row lower.
  #ifdef BULLION_DASH
  constexpr uint8_t BandTop = 2, BandBottom = 10;
  constexpr uint8_t CorridorTop = 13, CorridorBottom = 14;
  #else
  constexpr uint8_t BandTop = 3, BandBottom = 9;
  constexpr uint8_t CorridorTop = 12, CorridorBottom = 13;
  #endif
  constexpr uint8_t CorridorY = CorridorTop * BrickH + 2;  // the runner, enemies and gold

  // The words: Images/banner_wordsonly.png, or with BULLION_DASH (src/utils/Enums.h)
  // Images/banner_wordsonly_bulliondash.png.
  #ifdef BULLION_DASH
  const uint8_t * const Words = titleWordsBullionDash;
  #else
  const uint8_t * const Words = titleWords;
  #endif
  inline uint8_t wordsHeight() { return pgm_read_byte(Words + 4); }   // (after the frame count and offset, w then h)

  constexpr int16_t WordsMiddle = (BandTop + BandBottom + 1) * BrickH / 2 - 1;   // where the words come to rest: their middle
  inline int16_t wordsRestY() { return WordsMiddle - wordsHeight() / 2; }
  inline int16_t wordsStartY() { return -(wordsHeight() + 4); }   // just above the screen

  constexpr uint8_t DropFrames = 6;                         // a brick falling into place
  constexpr uint8_t CrumbleFrames = 6;                      // a brick being dug out
  constexpr uint8_t DigStart = 58;
  constexpr uint8_t WordsStart = 86;

  constexpr uint8_t LapFrames = 120;                        // one run along the corridor
  constexpr uint8_t ShineFrames = 90;

  constexpr uint8_t Gold = static_cast<uint8_t>(LevelElement::Gold);
  constexpr uint8_t GoldX[] = { 16, 40, 64, 88, 112 };

  constexpr uint8_t Black = 0, White = 1, Blue = 2, LightGrey = 7, Yellow = 10, DarkOrange = 14;

  uint16_t frame = 0;             // since the title started
  uint16_t idle = 0;              // since the words came to rest
  int16_t wordsY = -80 * 16;      // 1/16 px (set by reset())
  int16_t wordsV = 0;             // 1/16 px a frame
  bool settled = false;
  uint8_t shake = 0;

}

void reset() {

  Title::frame = 0;
  Title::idle = 0;
  Title::wordsY = Title::wordsStartY() * 16;
  Title::wordsV = 0;
  Title::settled = false;
  Title::shake = 0;

}

void finish() {

  Title::frame = Title::WordsStart + 40;
  Title::wordsY = Title::wordsRestY() * 16;
  Title::wordsV = 0;
  Title::settled = true;
  Title::shake = 0;

}

bool dugOut(uint8_t row) {
  return (row >= Title::BandTop && row <= Title::BandBottom) || (row >= Title::CorridorTop && row <= Title::CorridorBottom);
}


// When a brick lands: bottom row first, each row laid from alternate ends.

uint8_t layTime(uint8_t row, uint8_t col) {
  return (Title::Rows - 1 - row) * 3 + ((row & 1) ? (Title::Columns - 1 - col) : col) / 2;
}


// When a brick starts to crumble: the band from the middle outwards, the
// corridor from the left.

uint8_t digTime(uint8_t row, int16_t x) {

  if (row >= Title::CorridorTop) return Title::DigStart + 6 + (x + 8) / 8;
  return Title::DigStart + absT(x + Title::BrickW / 2 - WIDTH / 2) / 8 + (row - Title::BandTop) / 2;

}

void drawWall(int8_t dy) {

  for (uint8_t row = 0; row < Title::Rows; row++) {

    for (uint8_t col = 0; col < Title::Columns; col++) {

      const int16_t x = col * Title::BrickW - ((row & 1) ? Title::BrickW / 2 : 0);
      const int16_t y = row * Title::BrickH + dy;

      const uint8_t laid = layTime(row, col);
      if (Title::frame < laid) continue;

      uint8_t k = Title::frame - laid;
      if (k < Title::DropFrames) {

        const uint8_t fall = Title::DropFrames - k;              // speeds up as it falls
        chGame.drawImage(x, y - fall * fall / 2, titleBrick);
        continue;

      }

      if (dugOut(row)) {

        const uint8_t dug = digTime(row, x);
        if (Title::frame >= dug + Title::CrumbleFrames) continue;

        chGame.drawImage(x, y, titleBrick);

        if (Title::frame >= dug) {

          k = Title::frame - dug;
          const uint8_t h = (k + 1) * Title::BrickH / Title::CrumbleFrames;
          chGame.fillRect(x, y, Title::BrickW, h, BLACK);

          // A few crumbs falling away.
          CH::plot(x + 3, y + h + k, Title::Blue);
          CH::plot(x + 9, y + h + k * 2, Title::Blue);
          CH::plot(x + 13, y + h + k + 1, Title::Blue);

        }

      }
      else {

        chGame.drawImage(x, y, titleBrick);

      }

    }

  }

}


// Gravity, then a bounce or two, and the wall shakes on the first landing.

void moveWords() {

  if (Title::settled || Title::frame < Title::WordsStart) return;

  Title::wordsV += 12;
  Title::wordsY += Title::wordsV;

  if (Title::wordsY >= Title::wordsRestY() * 16) {

    Title::wordsY = Title::wordsRestY() * 16;
    if (Title::shake == 0 && Title::wordsV > 100) Title::shake = 8;
    Title::wordsV = -Title::wordsV * 3 / 8;
    if (Title::wordsV > -24) { Title::wordsV = 0; Title::settled = true; }

  }

}


// A diagonal shine over the words' light grey.

void drawShine(int16_t y) {

  const int16_t s = (Title::idle % Title::ShineFrames) * 4 - 40;
  if (s > WIDTH + 40) return;

  for (uint8_t yy = 0; yy < Title::wordsHeight(); yy++) {

    const int16_t x0 = s - yy / 2;
    for (int16_t x = x0; x < x0 + 10; x++) {
      if (x >= x0 + 5 && x < x0 + 8) continue;               // a broad stripe and a thin one
      if (CH::pixel(x, y + yy) == Title::LightGrey) CH::plot(x, y + yy, Title::White);
    }

  }

}


// A glint, growing then fading, at (x, y).

void drawGlint(int16_t x, int16_t y, uint8_t age) {

  const uint8_t arm = age < 4 ? age : 7 - age;
  CH::plot(x, y, arm > 1 ? Title::White : Title::Yellow);
  for (uint8_t i = 1; i <= arm; i++) {
    const uint8_t c = i == arm ? Title::DarkOrange : Title::Yellow;
    CH::plot(x - i, y, c);  CH::plot(x + i, y, c);
    CH::plot(x, y - i, c);  CH::plot(x, y + i, c);
  }

}


// Gold glinting in what is left of the wall (above the words, below them
// and in the floor).

void drawGlints(int8_t dy) {

  for (uint8_t n = 0; n < 2; n++) {

    const uint16_t t = Title::idle + n * 5;
    const uint16_t seed = (t / 10) * 37 + n * 101;
    const uint8_t band = seed % 3;
    const int16_t x = 4 + (seed * 53) % (WIDTH - 8);
    // In the bricks above the band, between the band and the corridor, or in the floor.
    const uint8_t top = band == 0 ? 0 : band == 1 ? Title::BandBottom + 1 : Title::CorridorBottom + 1;
    const uint8_t bottom = band == 0 ? Title::BandTop : band == 1 ? Title::CorridorTop : Title::Rows;
    const uint8_t spread = (bottom - top) * Title::BrickH - 5;
    const int16_t y = top * Title::BrickH + 3 + (seed * 7) % (spread < 10 ? spread : 10) + dy;
    drawGlint(x, y, (t % 10) < 8 ? t % 10 : 0);

  }

}


// The runner collects the gold along the corridor, left to right and back,
// two enemies after him.

void drawChase() {

  const uint8_t lap = Title::idle % Title::LapFrames;
  const bool right = ((Title::idle / Title::LapFrames) & 1) == 0;
  const int16_t run = -12 + lap * 2;                      // how far along, going right
  const int16_t runnerX = right ? run : WIDTH + 2 - run;
  static const uint8_t stride[] = { 1, 2, 3, 2 };

  for (uint8_t i = 0; i < sizeof(Title::GoldX); i++) {

    const int16_t g = right ? Title::GoldX[i] : WIDTH - 10 - Title::GoldX[i];
    const bool taken = right ? runnerX >= g : runnerX <= g;
    if (!taken) {
      Sprites::drawOverwrite(g, Title::CorridorY, levelElementImgs, Title::Gold);
    }
    else if (absT(runnerX - g) < 8) {
      drawGlint(g + 5, Title::CorridorY + 11, absT(runnerX - g));
    }

  }

  chGame.drawImage(runnerX, Title::CorridorY, men[stride[(lap >> 1) & 3]], !right);

  for (uint8_t e = 0; e < 2; e++) {
    const int16_t x = runnerX + (right ? -1 : 1) * (28 + e * 22);
    chGame.drawImage(x, Title::CorridorY, enemyImgs[stride[((lap >> 1) + 1 + e) & 3]], !right);
  }

}


// --------------------------------------------------------------------------------------
//  Display intro banner ..
//
void Intro() {


  const uint8_t buttons = chGame.justPressedButtons();

  if (buttons & A_BUTTON) {

    if (Title::settled) {
      reset();
      gameState = GameState::GameSelect;
      return;
    }

    finish();

  }

  moveWords();

  int8_t dy = 0;
  if (Title::shake) { dy = (Title::shake & 1) ? 2 : -2; Title::shake--; }

  // The chase first: the gold is drawn as a box, which the floor covers.
  if (Title::settled) drawChase();

  drawWall(dy);

  if (Title::settled) drawGlints(dy);

  const int16_t y = Title::wordsY / 16 + dy;
  if (Title::frame >= Title::WordsStart) chGame.drawImage(0, y, Title::Words);
  if (Title::settled) drawShine(y);

  if (Title::settled) {
    if (++Title::idle == Title::LapFrames * Title::ShineFrames) Title::idle = 0;        // (both loops start again together)
  }
  if (Title::frame < Title::WordsStart + 40) Title::frame++;

}
