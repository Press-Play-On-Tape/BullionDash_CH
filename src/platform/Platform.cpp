// Lode Runner on CHGame: see Platform.h.

#include "Platform.h"
#include "../levels/LevelCoder.h"
#include <string.h>

// The sound effects (src/images/sounds.h) and the range-coded level data
// (src/levels/LevelData.cpp, made by scripts/make_level_data.py).
extern const audio::Effect LR_Sounds[];
extern const uint8_t LR_SoundCount;
extern const uint8_t LR_LevelCount;
extern const uint8_t LR_HeaderModel[];
extern const uint8_t LR_TileModel[];
extern const uint16_t LR_LevelIndex[][2];
extern const uint8_t LR_LevelData[];

// The palette and the colour art (src/images/ColourImages.h, made by
// scripts/make_colour_art.py from Images/).
extern const uint16_t LR_Palette[16];
extern const CH::ColourImage LR_ColourImages[];
extern const uint8_t LR_ColourImageCount;

Arduboy2Base::Audio Arduboy2Base::audio;

namespace {

bool frameSent = false;             // a flush has been started
bool clearNext = false;             // display(CLEAR_BUFFER): clear before the next frame's drawing
const uint8_t *remap = nullptr;     // CH::setRemap()


// -----------------------------------------------------------------------------
//  Saving: one record, written at the end of the frame (after gfx_wait()).
// -----------------------------------------------------------------------------

struct PendingSave {
    uint32_t magic;
    const void *data;
    uint16_t size;
    uint8_t version;
    bool pending;
};

PendingSave pendingSave = { 0, nullptr, 0, 0, false };

void writePendingSave() {

    if (!pendingSave.pending) return;

    pendingSave.pending = false;
    if (!save::available() || pendingSave.size > save::MAX_DATA) return;

    memcpy(save::buffer(), pendingSave.data, pendingSave.size);
    save::write(pendingSave.magic, pendingSave.version, pendingSave.size);

}


// -----------------------------------------------------------------------------
//  Sprites
// -----------------------------------------------------------------------------

// The colour version of an image drawn a given way, or nullptr. The last
// answer is kept: a frame draws the same tile image a hundred times running.
const CH::ColourImage *findColour(const uint8_t *mono, CH::DrawMode mode) {

    static const uint8_t *lastMono = nullptr;
    static CH::DrawMode lastMode = CH::DrawMode::Overwrite;
    static const CH::ColourImage *lastFound = nullptr;

    if (mono == lastMono && mode == lastMode) return lastFound;

    lastMono = mono;
    lastMode = mode;
    lastFound = nullptr;

    for (uint8_t i = 0; i < LR_ColourImageCount; i++) {
        if (LR_ColourImages[i].mono == mono && LR_ColourImages[i].mode == mode) {
            lastFound = &LR_ColourImages[i];
            break;
        }
    }

    return lastFound;

}

// A one-bit Arduboy sprite, as Arduboy2's Sprites::drawBitmap drew it: each
// page is eight rows, bit 0 at the top. Overwrite paints every row of the
// image's pages (WHITE where a bit is set, BLACK where not); Erase paints
// BLACK where a bit is set; Draw paints WHITE where a bit is set.
void drawBitmap(int16_t x, int16_t y, const uint8_t *bitmap, uint8_t frame, CH::DrawMode mode) {

    const uint8_t w = pgm_read_byte(bitmap);
    const uint8_t h = pgm_read_byte(bitmap + 1);
    const uint8_t pages = (h + 7) / 8;

    if (x + w <= 0 || x >= WIDTH || y + h <= 0 || y >= HEIGHT) return;

    if (CH::drawColour(bitmap, mode, frame, x, y)) return;

    bitmap += 2 + (uint16_t)frame * w * pages;

    const uint8_t ink = CH::inkColour();
    const int16_t c0 = x < 0 ? 0 : x;
    const int16_t c1 = x + w > WIDTH ? WIDTH : x + w;

    for (uint8_t page = 0; page < pages; page++) {

        const int16_t top = y + (page * 8);
        if (top + 8 <= 0) continue;
        if (top >= HEIGHT) break;

        const uint8_t *src = bitmap + (page * w) + (c0 - x);

        for (int16_t c = c0; c < c1; c++) {

            const uint8_t bits = pgm_read_byte(src++);

            for (uint8_t b = 0; b < 8; b++) {

                const bool set = (bits >> b) & 1;

                switch (mode) {
                    case CH::DrawMode::Overwrite:   CH::plot(c, top + b, set ? ink : CH::Paper); break;
                    case CH::DrawMode::Erase:       if (set) CH::plot(c, top + b, CH::Paper);    break;
                    case CH::DrawMode::Draw:        if (set) CH::plot(c, top + b, ink);          break;
                }

            }

        }

    }

}


// -----------------------------------------------------------------------------
//  The level data: FX::seekData() decodes the whole level (src/levels/
//  LevelCoder.h) and readPendingUInt8() hands its bytes out.
// -----------------------------------------------------------------------------

uint8_t fxLevel[LevelCoder::MaxBytes];
uint16_t fxLength = 0;
uint16_t fxPos = 0;

}  // namespace


// -----------------------------------------------------------------------------
//  Colour art
// -----------------------------------------------------------------------------

// art: a frame count, each frame's offset (two bytes, low first) from the
// start of art, then the frames in span4 form (see sprite4() in CHGame's
// chgame/Draw.h): w, h, then for each row a run count and one byte a run,
// (length - 1) << 4 | colour, colour 15 = clear.
// One frame of colour art: a frame count, each frame's offset (two bytes, low
// first) from the start of art, then the frames.
static const uint8_t *frameOf(const uint8_t *art, uint8_t frame) {

    if (frame >= pgm_read_byte(art)) frame = 0;
    return art + (pgm_read_byte(art + 1 + frame * 2) | (pgm_read_byte(art + 2 + frame * 2) << 8));

}

bool CH::drawColour(const uint8_t *mono, DrawMode mode, uint8_t frame, int16_t x, int16_t y, bool mirror) {

    const ColourImage *image = findColour(mono, mode);
    if (!image) return false;

    // Overwrite was an opaque box: what the colour art leaves clear is BLACK.

    if (mode == DrawMode::Overwrite) {
        const uint8_t *sprite = frameOf(image->art, frame);
        gfx_fillRect(x, y, pgm_read_byte(sprite), pgm_read_byte(sprite + 1), Paper);
    }

    drawArt(image->art, frame, x, y, mirror);
    return true;

}

void CH::drawArt(const uint8_t *art, uint8_t frame, int16_t x, int16_t y, bool mirror) {

    sprite4(frameOf(art, frame), x, y, remap, 256, mirror ? SPR_FLIP_H : 0);

}

bool CH::hasColour(const uint8_t *mono, DrawMode mode) {

    return findColour(mono, mode) != nullptr;

}

void CH::setRemap(const uint8_t *table) {

    remap = table;

}

uint8_t CH::inkColour() {

    return remap ? remap[Ink] : Ink;

}


// -----------------------------------------------------------------------------
//  Saving
// -----------------------------------------------------------------------------

void CH::saveLater(uint32_t magic, uint8_t version, const void *data, uint16_t size) {

    pendingSave = { magic, data, size, version, true };

}


// -----------------------------------------------------------------------------
//  Arduboy2
// -----------------------------------------------------------------------------

void Arduboy2Base::Audio::begin() {

    audio::begin(LR_Sounds, LR_SoundCount, true);

}

void Arduboy2Base::boot() {

    chgame.boot();                                  // the buttons
    chgame.startExits = false;                      // START held: timed in pollButtons()
    dbg::begin("LODE 1.0");                         // the debug protocol (simulator and CHGAME_DEBUG builds)
    gfx_begin(GFX_DIV2, GFX_12BPP);
    gfx_setPalette(LR_Palette, 16);
    gfx_clear(CH::Paper);
    gfx_flush();

}

void Arduboy2Base::initRandomSeed() {

    randomSeed(micros());

}

bool Arduboy2Base::nextFrame() {

    dbg::poll();                                    // the simulator and tools/device.py talk through this
    if (!chgame.nextFrame()) return false;

    frameCount++;
    audio::update();                                // the LED patterns


    // The game draws into the framebuffer itself, so the previous frame must
    // have left it (and SPI1) first. Saves are written here too, as
    // save::write() needs the chunk scratch the flush uses.

    if (frameSent) gfx_wait();

    writePendingSave();

    if (clearNext) {
        gfx_clear(CH::Paper);
        clearNext = false;
    }

    return true;

}

void Arduboy2Base::pollButtons() {

    chgame.pollButtons();

    previousButtonState = currentButtonState;
    currentButtonState = chgame.buttons();


    // START held 3 s leaves for the menu. (CHGame counts 180 polls, 3 s at
    // 60 fps; this game runs at 25, so the time is measured here instead.)

    if (currentButtonState & START_BUTTON) {
        if (startHeldSince == 0) startHeldSince = millis() | 1;
        if (millis() - startHeldSince >= CH::ExitHoldMs) chgame.exitToMenu();
    }
    else {
        startHeldSince = 0;
    }


    // The boot time is the same every power-on, so the first button press
    // seeds the random numbers again.

    if (!seeded && currentButtonState) {
        randomSeed(micros() ^ ((uint32_t)frameCount << 16));
        seeded = true;
    }

}

void Arduboy2Base::display(bool clearBuffer) {

    gfx_flushAsync();
    frameSent = true;
    clearNext = clearBuffer;

}

void Arduboy2Base::clear() {

    if (frameSent) gfx_wait();
    gfx_clear(CH::Paper);

}

void Arduboy2Base::drawPixel(int16_t x, int16_t y, uint8_t color) {

    CH::plot(x, y, color);

}

void Arduboy2Base::drawFastHLine(int16_t x, int16_t y, uint8_t w, uint8_t color) {

    gfx_hline(x, y, w, color);

}

void Arduboy2Base::drawFastVLine(int16_t x, int16_t y, uint8_t h, uint8_t color) {

    gfx_vline(x, y, h, color);

}

void Arduboy2Base::drawRect(int16_t x, int16_t y, uint8_t w, uint8_t h, uint8_t color) {

    drawFastHLine(x, y, w, color);
    drawFastHLine(x, y + h - 1, w, color);
    drawFastVLine(x, y, h, color);
    drawFastVLine(x + w - 1, y, h, color);

}

void Arduboy2Base::fillRect(int16_t x, int16_t y, uint8_t w, uint8_t h, uint8_t color) {

    gfx_fillRect(x, y, w, h, color);

}

bool Arduboy2Base::collide(Rect rect1, Rect rect2) {

    return !(rect2.x                >= rect1.x + rect1.width  ||
             rect2.x + rect2.width  <= rect1.x                ||
             rect2.y                >= rect1.y + rect1.height ||
             rect2.y + rect2.height <= rect1.y);

}

void Arduboy2Base::setRGBled(uint8_t red, uint8_t green, uint8_t blue) {

    const bool lit = red || green || blue;

    if (lit && !ledLit) {
        audio::led(green && !red && !blue ? audio::LED_TRIPLE : audio::LED_BLINK);
    }

    ledLit = lit;

}


// -----------------------------------------------------------------------------
//  Sprites
// -----------------------------------------------------------------------------

void Sprites::drawOverwrite(int16_t x, int16_t y, const uint8_t *bitmap, uint8_t frame) {

    drawBitmap(x, y, bitmap, frame, CH::DrawMode::Overwrite);

}

void Sprites::drawErase(int16_t x, int16_t y, const uint8_t *bitmap, uint8_t frame) {

    drawBitmap(x, y, bitmap, frame, CH::DrawMode::Erase);

}

void Sprites::drawSelfMasked(int16_t x, int16_t y, const uint8_t *bitmap, uint8_t frame) {

    drawBitmap(x, y, bitmap, frame, CH::DrawMode::Draw);

}


// -----------------------------------------------------------------------------
//  ArduboyFX
// -----------------------------------------------------------------------------

void FX::begin(uint16_t) {

    seekData(0);

}

// The game seeks only to the start of a level (fxdata.h's levelN): an address
// inside a level reads from the start of that level.
void FX::seekData(uint24_t address) {

    uint8_t level = 0;

    while (level + 1 < LR_LevelCount && LR_LevelIndex[level + 1][0] <= address) level++;

    fxLength = LevelCoder::decode(LR_LevelData + LR_LevelIndex[level][1], LR_HeaderModel, LR_TileModel, fxLevel);
    fxPos = 0;

}

uint8_t FX::readPendingUInt8() {

    return fxPos < fxLength ? fxLevel[fxPos++] : 0;

}

uint8_t FX::readEnd() {

    return readPendingUInt8();

}
