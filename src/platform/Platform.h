#pragma once

// -----------------------------------------------------------------------------
//  Lode Runner on CHGame
//
//  The game was written for the Arduboy FX: a 128x64 one-bit screen drawn
//  through Arduboy2, sprites drawn by Sprites, sound from ArduboyTones, saves
//  in EEPROM and the levels read from the FX flash chip with ArduboyFX.
//
//  This header rebuilds the parts of those libraries the game uses on top of
//  the CHGame platform (CHGame and CHGfx), so the game code itself is nearly
//  untouched:
//
//    Arduboy2      ->  the game draws straight into CHGfx's 16-colour
//                      framebuffer; display() sends it. One-bit drawing is
//                      in palette colours 0 (BLACK) and 1 (WHITE).
//    Sprites       ->  drawOverwrite / drawErase / drawSelfMasked, and
//                      (CHGameExt::drawImage draws the rest, all in colour,
//                      from src/images/DrawImages.h): the Arduboy images,
//                      pixel for pixel as Arduboy2 drew them - or, for any
//                      image with a 16-colour version (Images/, made
//                      into src/images/ColourImages.h by
//                      scripts/make_colour_art.py), that instead.
//    ArduboyTones  ->  CHGame's audio:: effects and a melody (src/images/sounds.h).
//    ArduboyFX     ->  the level data (fxdata/fxdata.txt) is compiled into
//                      flash, range coded (src/levels/LevelData.cpp and
//                      LevelCoder.h), read through the same FX::seekData /
//                      readPendingUInt8 calls.
//    EEPROM        ->  save:: records in flash (src/utils/EEPROM_Utils.h).
//
//  The screen is the whole 128x128 panel: WIDTH and HEIGHT are 128, and the
//  game's rendering uses the full height (src/utils/Enums.h: the play area is
//  HEIGHT_LESS_TOOLBAR tall, and the 64-pixel screens - title, menu - are
//  drawn CENTRE_Y down).
// -----------------------------------------------------------------------------

#include <Arduino.h>
#include <CHGame.h>
#ifndef CHSIM
    #include <avr/pgmspace.h>           // (the simulator's Arduino.h has PROGMEM itself)
#endif

using uint24_t = uint32_t;              // FX addresses (__uint24 on the AVR)

namespace CH {

    constexpr uint8_t ScreenWidth  = GFX_W;
    constexpr uint8_t ScreenHeight = GFX_H;

    constexpr uint16_t ExitHoldMs  = 3000;  // START held this long returns to the CHGame menu

    // The two colours one-bit art is drawn in (palette indices: the palette
    // is Images/palette.txt).
    constexpr uint8_t Paper = 0;        // Arduboy BLACK
    constexpr uint8_t Ink   = 1;        // Arduboy WHITE

    // How the game draws an image. A colour version replaces the one-bit
    // image for one of these, so an image the game draws two ways (the
    // digits) can have a colour version for each.
    enum class DrawMode : uint8_t {
        Overwrite,                      // Sprites::drawOverwrite: an opaque box
        Erase,                          // Sprites::drawErase: set pixels in BLACK
        Draw,                           // drawSelfMasked: set pixels only
    };

    // A 16-colour version of an image (src/images/ColourImages.h).
    struct ColourImage {
        const uint8_t *mono;            // the Arduboy image it replaces
        DrawMode mode;
        const uint8_t *art;             // frame count, frame offsets, span4 frames
    };

    // Draws a frame of colour art (a frame count, each frame's offset, then
    // CHGame span4 frames), through the remap.
    void drawArt(const uint8_t *art, uint8_t frame, int16_t x, int16_t y, bool mirror = false);

    // Draws the colour version of an image, if it has one: true if it did.
    bool drawColour(const uint8_t *mono, DrawMode mode, uint8_t frame, int16_t x, int16_t y, bool mirror = false);

    // Whether an image has a colour version for that way of drawing it.
    bool hasColour(const uint8_t *mono, DrawMode mode);

    // A colour remap for what is drawn next (nullptr: none). Enemy frames with
    // no colour art of their own (the one-bit ones, and the rebirth frames they
    // borrow from the player) are drawn through LR_EnemyRemap.
    void setRemap(const uint8_t *remap);
    uint8_t inkColour();                // CH::Ink through the remap

    // One pixel of the framebuffer, clipped to the screen.
    inline void plot(int16_t x, int16_t y, uint8_t colour) {
        if ((uint16_t)x >= GFX_W || (uint16_t)y >= GFX_H) return;
        uint8_t *p = gfx_fb + (y * GFX_FB_STRIDE) + (x >> 1);
        *p = (x & 1) ? (uint8_t)((*p & 0x0F) | (colour << 4)) : (uint8_t)((*p & 0xF0) | colour);
    }

    // The palette colour at a pixel of the screen being drawn (0 off it).
    inline uint8_t pixel(int16_t x, int16_t y) {
        if ((uint16_t)x >= GFX_W || (uint16_t)y >= GFX_H) return 0;
        const uint8_t p = gfx_fb[(y * GFX_FB_STRIDE) + (x >> 1)];
        return (x & 1) ? (p >> 4) : (p & 0x0F);
    }

    // Saving. The record is written at the end of the frame that asked for
    // it, after gfx_wait(), as save::write() requires.
    void saveLater(uint32_t magic, uint8_t version, const void *data, uint16_t size);

}


// -----------------------------------------------------------------------------
//  Arduboy2
// -----------------------------------------------------------------------------

#define WIDTH           128
#define HEIGHT          128             // 64 on the Arduboy
#define CLEAR_BUFFER    true

// Arduboy2's colours. (CHGame's palette enum already names WHITE = 1.)
constexpr uint8_t BLACK = 0;

struct Rect {
    int16_t x;
    int16_t y;
    uint8_t width;
    uint8_t height;
};

class Arduboy2Base {

    public:

        uint16_t frameCount = 0;

        // chGame.audio: sound is always on (the Arduboy kept the setting in EEPROM).
        struct Audio {
            static void begin();
            static bool enabled()               { return true; }
            static void on()                    { audio::setOn(true); }
            static void off()                   { audio::setOn(false); }
        };

        static Audio audio;

        void boot();
        void flashlight()                       { }
        void systemButtons()                    { }
        void setFrameRate(uint8_t rate)         { chgame.setFrameRate(rate); }
        void initRandomSeed();

        bool nextFrame();
        void pollButtons();
        bool pressed(uint8_t buttons) const     { return (currentButtonState & buttons) == buttons; }
        bool notPressed(uint8_t buttons) const  { return (currentButtonState & buttons) == 0; }
        bool justPressed(uint8_t button) const  { return !(previousButtonState & button) && (currentButtonState & button); }
        bool justReleased(uint8_t button) const { return (previousButtonState & button) && !(currentButtonState & button); }
        bool everyXFrames(uint8_t frames) const { return frameCount % frames == 0; }

        void display(bool clear = false);
        void clear();

        void drawPixel(int16_t x, int16_t y, uint8_t color = WHITE);
        void drawFastHLine(int16_t x, int16_t y, uint8_t w, uint8_t color = WHITE);
        void drawFastVLine(int16_t x, int16_t y, uint8_t h, uint8_t color = WHITE);
        void drawRect(int16_t x, int16_t y, uint8_t w, uint8_t h, uint8_t color = WHITE);
        void fillRect(int16_t x, int16_t y, uint8_t w, uint8_t h, uint8_t color = WHITE);

        static bool collide(Rect rect1, Rect rect2);

        // The Arduboy's RGB LED. CHGame has one status LED, run by patterns:
        // turning the LED on blinks it (three times for green, the "all gold
        // collected" signal).
        void setRGBled(uint8_t red, uint8_t green, uint8_t blue);

    protected:

        uint8_t currentButtonState = 0;
        uint8_t previousButtonState = 0;

    private:

        bool ledLit = false;
        bool seeded = false;
        uint32_t startHeldSince = 0;            // millis() (| 1) when START went down; 0: up

};


// -----------------------------------------------------------------------------
//  Sprites: Arduboy sprite format (width, height, then each frame's pages of
//  vertical bytes), or the image's colour version.
// -----------------------------------------------------------------------------

class Sprites {

    public:

        static void drawOverwrite(int16_t x, int16_t y, const uint8_t *bitmap, uint8_t frame);
        static void drawErase(int16_t x, int16_t y, const uint8_t *bitmap, uint8_t frame);
        static void drawSelfMasked(int16_t x, int16_t y, const uint8_t *bitmap, uint8_t frame);

};


// -----------------------------------------------------------------------------
//  ArduboyFX: the level data, in flash.
// -----------------------------------------------------------------------------

namespace FX {

    void begin(uint16_t dataPage);
    inline void enableOLED()                    { }
    inline void disableOLED()                   { }

    void seekData(uint24_t address);
    uint8_t readPendingUInt8();
    uint8_t readEnd();

}
