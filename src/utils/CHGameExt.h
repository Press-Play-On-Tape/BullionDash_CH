#pragma once

#include "../platform/Platform.h"      // Arduboy2Base, rebuilt on CHGame

class CHGameExt : public Arduboy2Base {

  public:

    CHGameExt();

    uint8_t justPressedButtons() const;
    uint8_t pressedButtons() const;

    void clearButtonState();

    // Draws an image from src/images/DrawImages.h (made from Images/
    // by scripts/make_colour_art.py), flipped left to right if mirror.
    void drawImage(int16_t x, int16_t y, const uint8_t *image, bool mirror = false);

    void drawHorizontalDottedLine(uint8_t x1, uint8_t x2, uint8_t y);
    void drawVerticalDottedLine(uint8_t y1, uint8_t y2, uint8_t x);
    
};
