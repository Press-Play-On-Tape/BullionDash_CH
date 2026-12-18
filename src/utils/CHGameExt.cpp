#include "CHGameExt.h"

CHGameExt::CHGameExt() : Arduboy2Base() { }

uint8_t CHGameExt::justPressedButtons() const {

  return (~previousButtonState & currentButtonState);

}

uint8_t CHGameExt::pressedButtons() const {

  return currentButtonState;

}

void CHGameExt::clearButtonState() {

  currentButtonState = previousButtonState = 0;

}

void CHGameExt::drawImage(int16_t x, int16_t y, const uint8_t *image, bool mirror) {

  CH::drawArt(image, 0, x, y, mirror);

}



/* ----------------------------------------------------------------------------
 *  Draw a horizontal dotted line. 
 */
void CHGameExt::drawHorizontalDottedLine(uint8_t x1, uint8_t x2, uint8_t y) {

  for (uint8_t x3 = x1; x3 <= x2; x3+=2) {
    drawPixel(x3, y, WHITE);
  }
  
}


/* ----------------------------------------------------------------------------
 *  Draw a vertical dotted line. 
 */
void CHGameExt::drawVerticalDottedLine(uint8_t y1, uint8_t y2, uint8_t x) {

  for (uint8_t y3 = y1; y3 <= y2; y3+=2) {
    drawPixel(x, y3, WHITE);
  }
  
}
