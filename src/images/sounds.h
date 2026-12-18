#pragma once

// -----------------------------------------------------------------------------
//  Sounds, on CHGame's audio:: engine.
//
//  The Arduboy original played ArduboyTones sequences (_arduboy_original/src/
//  images/sounds.h); these are the same notes and lengths as audio:: effect
//  steps (pitches round to 20 Hz). The title tune is a looping melody, raised
//  two octaves (TitleTranspose): at its original pitch, around 150 Hz, the
//  buzzer barely sounds it.
//
//  The game's calls are unchanged: sound.tones(pickUpGold), sound.noTone(),
//  sound.playing().
// -----------------------------------------------------------------------------

#include "../platform/Platform.h"

enum class Sfx : uint8_t {
    PickUpGold,
    DigAHole,
    EnemyFallsIn,
    FreeFalling,
    LevelComplete,
    Dead,
    Score,                  // the title tune: a melody, not an effect
};

constexpr Sfx pickUpGold    = Sfx::PickUpGold;
constexpr Sfx digAHole      = Sfx::DigAHole;
constexpr Sfx enemyFallsIn  = Sfx::EnemyFallsIn;
constexpr Sfx freeFalling   = Sfx::FreeFalling;
constexpr Sfx levelComplete = Sfx::LevelComplete;
constexpr Sfx dead          = Sfx::Dead;
constexpr Sfx score         = Sfx::Score;


// Effects. All share one priority, so - as with ArduboyTones - a new sound
// always replaces the one playing.

constexpr uint8_t SfxPriority = 1;

AUDIO_STEPS(PICK_UP_GOLD) = {
    AUDIO_STEP(1760, 0, 15), AUDIO_STEP(1047, 0, 15), AUDIO_STEP(1319, 0, 15),
};

AUDIO_STEPS(DIG_A_HOLE) = {
    AUDIO_STEP(587, 0, 75), AUDIO_REST(15), AUDIO_STEP(587, 0, 75), AUDIO_REST(15),
    AUDIO_STEP(587, 0, 75), AUDIO_REST(15), AUDIO_STEP(294, 0, 75),
};

AUDIO_STEPS(ENEMY_FALLS_IN) = {
    AUDIO_STEP(1760, 0, 30), AUDIO_REST(10), AUDIO_STEP(1760, 0, 30),
};

AUDIO_STEPS(FREE_FALLING) = {
    AUDIO_STEP(1568, 0, 75), AUDIO_REST(25), AUDIO_STEP(1397, 0, 75), AUDIO_REST(25),
    AUDIO_STEP(1319, 0, 75), AUDIO_REST(25), AUDIO_STEP(1175, 0, 75), AUDIO_REST(25),
    AUDIO_STEP(1047, 0, 75), AUDIO_REST(25), AUDIO_STEP(1976, 0, 75), AUDIO_REST(25),
    AUDIO_STEP(1760, 0, 75), AUDIO_REST(25), AUDIO_STEP(784, 0, 75), AUDIO_REST(25),
    AUDIO_STEP(698, 0, 75), AUDIO_REST(25), AUDIO_STEP(659, 0, 75), AUDIO_REST(25),
    AUDIO_STEP(587, 0, 75), AUDIO_REST(25), AUDIO_STEP(523, 0, 75), AUDIO_REST(25),
    AUDIO_STEP(988, 0, 75), AUDIO_REST(25), AUDIO_STEP(880, 0, 75), AUDIO_REST(25),
    AUDIO_STEP(392, 0, 75), AUDIO_REST(25), AUDIO_STEP(349, 0, 75), AUDIO_REST(25),
    AUDIO_STEP(330, 0, 75), AUDIO_REST(25), AUDIO_STEP(294, 0, 75), AUDIO_REST(25),
    AUDIO_STEP(262, 0, 75), AUDIO_REST(25), AUDIO_STEP(494, 0, 75), AUDIO_REST(25),
    AUDIO_STEP(440, 0, 75), AUDIO_REST(25), AUDIO_STEP(196, 0, 75), AUDIO_REST(25),
    AUDIO_STEP(175, 0, 75), AUDIO_REST(25), AUDIO_STEP(165, 0, 75), AUDIO_REST(25),
    AUDIO_STEP(147, 0, 75), AUDIO_REST(25), AUDIO_STEP(131, 0, 75), AUDIO_REST(25),
    AUDIO_STEP(247, 0, 75), AUDIO_REST(25), AUDIO_STEP(220, 0, 75), AUDIO_REST(25),
    AUDIO_STEP(98, 0, 75), AUDIO_REST(25), AUDIO_STEP(87, 0, 75), AUDIO_REST(25),
    AUDIO_STEP(82, 0, 75), AUDIO_REST(25), AUDIO_STEP(73, 0, 75), AUDIO_REST(25),
    AUDIO_STEP(65, 0, 75), AUDIO_REST(25), AUDIO_STEP(123, 0, 75), AUDIO_REST(25),
    AUDIO_STEP(110, 0, 75), AUDIO_REST(25), AUDIO_STEP(49, 0, 75), AUDIO_REST(25),
    AUDIO_STEP(44, 0, 75), AUDIO_REST(25), AUDIO_STEP(41, 0, 75), AUDIO_REST(25),
    AUDIO_STEP(37, 0, 75), AUDIO_REST(25), AUDIO_STEP(33, 0, 75), AUDIO_REST(25),
    AUDIO_STEP(62, 0, 75), AUDIO_REST(25), AUDIO_STEP(55, 0, 75), AUDIO_REST(25),
};

AUDIO_STEPS(LEVEL_COMPLETE) = {
    AUDIO_STEP(392, 0, 100), AUDIO_REST(20), AUDIO_STEP(988, 0, 100), AUDIO_REST(20),
    AUDIO_STEP(587, 0, 100), AUDIO_REST(40), AUDIO_STEP(1047, 0, 100), AUDIO_REST(20),
    AUDIO_STEP(1319, 0, 100), AUDIO_REST(20), AUDIO_STEP(1568, 0, 100), AUDIO_REST(40),
};

AUDIO_STEPS(DEAD) = {
    AUDIO_STEP(1568, 0, 100), AUDIO_REST(20), AUDIO_STEP(1319, 0, 100), AUDIO_REST(20),
    AUDIO_STEP(1047, 0, 100), AUDIO_REST(40), AUDIO_STEP(587, 0, 100), AUDIO_REST(20),
    AUDIO_STEP(988, 0, 100), AUDIO_REST(20), AUDIO_STEP(392, 0, 100), AUDIO_REST(40),
};

// In the order of Sfx. (extern: Platform.cpp hands the table to audio::begin().)
extern const audio::Effect LR_Sounds[] = {
    AUDIO_EFFECT(PICK_UP_GOLD, SfxPriority),
    AUDIO_EFFECT(DIG_A_HOLE, SfxPriority),
    AUDIO_EFFECT(ENEMY_FALLS_IN, SfxPriority),
    AUDIO_EFFECT(FREE_FALLING, SfxPriority),
    AUDIO_EFFECT(LEVEL_COMPLETE, SfxPriority),
    AUDIO_EFFECT(DEAD, SfxPriority),
};

extern const uint8_t LR_SoundCount = sizeof(LR_Sounds) / sizeof(LR_Sounds[0]);


// The title tune: (MIDI note, length in 9 ms units) pairs, 0 = a rest.

constexpr uint8_t TitleTranspose = 24;
#define T(note) ((note) + TitleTranspose)

const uint8_t TitleNotes[] = {
    0,56,     T(51),18, 0,19,  T(50),17, 0,1,   T(58),17, 0,1,   T(52),17, 0,1,
    T(59),17, 0,1,      T(52),18, 0,19,  T(58),18, 0,19,  T(48),17, 0,1,
    T(56),17, 0,1,      T(50),17, 0,1,   T(58),17, 0,1,   T(50),17, 0,1,
    T(49),17, 0,222,
};

#undef T

const audio::Melody TitleTune = { TitleNotes, sizeof(TitleNotes) / 2, 9, 0 };


// -----------------------------------------------------------------------------
//  ArduboyTones
// -----------------------------------------------------------------------------

class ArduboyTones {

    public:

        ArduboyTones(bool (*)()) { }

        static void tones(Sfx sfx) {

            if (sfx == Sfx::Score) {
                audio::melody(TitleTune, true);         // TONES_REPEAT
            }
            else {
                audio::sfx(sfx);
            }

        }

        static void noTone() {

            audio::stopMusic();
            if (audio::playing()) audio::note(0, 2, SfxPriority);   // a 2 ms rest cuts the effect off

        }

        static bool playing() {

            return audio::playing() || audio::musicPlaying();

        }

};
