#pragma once

// Decodes the levels in src/levels/LevelData.cpp (made by
// scripts/make_level_data.py; the script describes the coding).
//
// A level decodes to the bytes the game's Level::loadLevel() reads, in the
// FX data's own layout: the header (player, enemies, escape ladder, reentry
// points) as it is in fxdata/fxdata.txt, then ENCRYPTION_TYPE_GRID and the
// 14 x 16 bytes of tiles, two to a byte.
//
// No dependencies, so the same code runs on CHGame (src/platform/Platform.cpp)
// and in the script's native check.

#include <stdint.h>

namespace LevelCoder {

    constexpr uint8_t HeaderSymbols = 28;           // header bytes are 0 - 27
    constexpr uint8_t TileTypes = 7;                // tiles are 0 - 6
    constexpr uint8_t Edge = 7;                     // the "tile" beyond the level's edge
    constexpr uint8_t Columns = 28, Rows = 16;
    constexpr uint8_t MaxEnemies = 6, MaxLadder = 19, ReentryPoints = 4;
    constexpr uint8_t GridLayout = 2;               // ENCRYPTION_TYPE_GRID
    constexpr uint16_t MaxBytes = 3 + 2 * MaxEnemies + 1 + 2 * MaxLadder + 2 * ReentryPoints + 1 + Columns / 2 * Rows;

    // A range decoder (the LZMA kind, without its first byte, always 0).
    // Frequencies are 8-bit, adding up to 256.
    struct RangeDecoder {

        const uint8_t *in;
        uint32_t range, code;

        void begin(const uint8_t *data) {
            in = data;
            range = 0xFFFFFFFF;
            code = 0;
            for (uint8_t i = 0; i < 4; i++) code = (code << 8) | *in++;
        }

        uint8_t decode(const uint8_t *freq, uint8_t symbols) {
            const uint32_t r = range >> 8;
            uint32_t v = code / r;
            if (v > 255) v = 255;
            uint8_t s = 0;
            uint16_t cum = 0;
            while (s + 1 < symbols && cum + freq[s] <= v) cum += freq[s++];
            code -= r * cum;
            range = r * freq[s];
            while (range && range < (1ul << 24)) {
                range <<= 8;
                code = (code << 8) | *in++;
            }
            return s;
        }

    };

    // Decodes the level coded at data into out (MaxBytes long): returns how
    // many bytes it holds. headerModel: HeaderSymbols frequencies. tileModel:
    // TileTypes frequencies for each tile above (or Edge) * 8 + tile to the left.
    inline uint16_t decode(const uint8_t *data, const uint8_t *headerModel, const uint8_t *tileModel, uint8_t *out) {

        RangeDecoder rc;
        rc.begin(data);
        uint16_t n = 0;

        auto header = [&]() -> uint8_t { return out[n++] = rc.decode(headerModel, HeaderSymbols); };
        auto points = [&](uint8_t count) { while (count--) { header(); header(); } };

        points(1);                                  // the player
        uint8_t enemies = header();
        points(enemies > MaxEnemies ? MaxEnemies : enemies);
        uint8_t ladder = header();
        points(ladder > MaxLadder ? MaxLadder : ladder);
        points(ReentryPoints);

        out[n++] = GridLayout;

        uint8_t row[Columns];                       // the row above, becoming this one
        for (uint8_t y = 0; y < Rows; y++) {
            for (uint8_t x = 0; x < Columns; x++) {
                const uint8_t above = y ? row[x] : Edge;
                const uint8_t left = x ? row[x - 1] : Edge;
                row[x] = rc.decode(tileModel + (above * 8 + left) * TileTypes, TileTypes);
                if (x & 1) out[n++] = (row[x - 1] << 4) | row[x];
            }
        }

        return n;

    }

}
