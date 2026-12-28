#include "Sound.h"
#include <CHGame.h>

// CHGame's buzzer plays one note at a time. An effect cuts off any of the same
// priority or lower. The tunes were written for this version.

AUDIO_STEPS(SELECT)     = { AUDIO_STEP(1700, 0, 16) };
AUDIO_STEPS(GUN)        = { AUDIO_STEP(980, 300, 20), AUDIO_STEP(420, 160, 22) };
AUDIO_STEPS(ENEMY_GUN)  = { AUDIO_STEP(560, 200, 20) };
AUDIO_STEPS(HIT)        = { AUDIO_STEP(2400, 1500, 14), AUDIO_STEP(900, 400, 18) };
AUDIO_STEPS(HURT)       = { AUDIO_STEP(640, 120, 70), AUDIO_STEP(360, 80, 80) };
AUDIO_STEPS(COLLECT)    = { AUDIO_STEP(880, 0, 40), AUDIO_STEP(1320, 0, 40), AUDIO_STEP(1760, 0, 80) };
AUDIO_STEPS(LOOP)       = { AUDIO_STEP(340, 920, 420), AUDIO_STEP(920, 420, 420) };
AUDIO_STEPS(EXPLODE)    = { AUDIO_STEP(1100, 180, 50), AUDIO_STEP(600, 90, 80), AUDIO_STEP(300, 50, 130) };
AUDIO_STEPS(FALL)       = { AUDIO_STEP(1700, 1000, 450), AUDIO_STEP(1000, 500, 450), AUDIO_STEP(500, 180, 450) };

static const audio::Effect EFFECTS[] = {            // in the order of Sound::Effect
    AUDIO_EFFECT(SELECT, 1),
    AUDIO_EFFECT(GUN, 2),
    AUDIO_EFFECT(ENEMY_GUN, 1 | audio::SOFT),
    AUDIO_EFFECT(HIT, 3),
    AUDIO_EFFECT(HURT, 5 | audio::GLIDE),
    AUDIO_EFFECT(COLLECT, 6),
    AUDIO_EFFECT(LOOP, 2 | audio::SOFT | audio::GLIDE),
    AUDIO_EFFECT(EXPLODE, 4 | audio::GLIDE),
    AUDIO_EFFECT(FALL, 7 | audio::GLIDE),
};
static_assert(sizeof(EFFECTS) / sizeof(EFFECTS[0]) == static_cast<uint8_t>(Sound::Effect::COUNT), "one for each Effect");

// (MIDI note, length) pairs; 0 = a rest.

static const uint8_t TITLE_NOTES[] = {
    62,3, 62,1, 65,2, 69,2, 67,3, 65,1, 64,4,       60,3, 60,1, 64,2, 67,2, 65,3, 64,1, 62,4,
    70,3, 69,1, 67,2, 65,2, 69,4, 65,2, 62,2,       64,2, 65,2, 67,2, 61,2, 62,6, 0,2,
    74,3, 72,1, 70,2, 69,2, 70,4, 67,4,             72,3, 70,1, 69,2, 67,2, 69,4, 65,4,
    67,2, 69,2, 70,2, 74,2, 73,3, 71,1, 69,4,       62,2, 65,2, 69,2, 73,2, 74,6, 0,6,
};
static const uint8_t START_NOTES[] = { 57,1, 57,1, 57,2, 62,2, 57,1, 62,1, 65,2, 69,4 };
static const uint8_t SUCCESS_NOTES[] = { 65,2, 65,1, 65,1, 70,3, 69,1, 70,2, 74,2, 72,2, 70,1, 72,1, 74,2, 77,2, 82,6 };
static const uint8_t FAILURE_NOTES[] = { 69,3, 68,1, 69,2, 65,2, 64,3, 62,1, 61,4, 57,2, 61,2, 62,8 };

static const audio::Melody TITLE = { TITLE_NOTES, sizeof(TITLE_NOTES) / 2, 118, 12 };
static const audio::Melody START = { START_NOTES, sizeof(START_NOTES) / 2, 85, 12 };
static const audio::Melody SUCCESS = { SUCCESS_NOTES, sizeof(SUCCESS_NOTES) / 2, 90, 12 };
static const audio::Melody FAILURE = { FAILURE_NOTES, sizeof(FAILURE_NOTES) / 2, 130, 14 };

namespace Sound {

    void begin(bool on)         { audio::begin(EFFECTS, static_cast<uint8_t>(Effect::COUNT), on); }
    void setOn(bool on)         { audio::setOn(on); }
    void play(Effect effect)    { audio::sfx(static_cast<uint8_t>(effect)); }
    void title()                { audio::melody(TITLE, true); }
    void start()                { audio::melody(START, false); }
    void success()              { audio::melody(SUCCESS, false); }
    void failure()              { audio::melody(FAILURE, false); }
    void stop()                 { audio::stopMusic(); }

}
