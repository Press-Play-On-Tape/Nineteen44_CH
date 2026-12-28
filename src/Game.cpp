#include "Game.h"
#include <CHGame.h>
#include "Sound.h"
#include "utils/Cookie.h"

void Game::setup() {

    cookie.load();
    Sound::begin(cookie.sound);
    this->line = 255;
    this->setState(GameState::Splash);

}

void Game::loop() {

    this->frame++;
    if (this->ticks < 0xFFFF) this->ticks++;

    // The last frame may still be going to the screen: everything is moved
    // first, and each state waits (gfx_wait) before it draws.

    switch (this->state) {
        case GameState::Splash:         this->splash();         break;
        case GameState::Title_Init:
            this->newGame();
            this->resetScenery();
            Sound::title();
            this->setState(GameState::Title);
            // fall through
        case GameState::Title:          this->title();          break;
        case GameState::Credits:        this->credits();        break;
        case GameState::Mission_Init:
            this->startMission();
            this->setState(GameState::Playing);
            // fall through
        case GameState::Playing:        this->play();           break;
        case GameState::Paused:         this->paused();         break;
        case GameState::FlyOff:         this->flyOff();         break;
        case GameState::Mission_Over:   this->missionOver();    break;
        case GameState::Game_Over:      this->gameOver();       break;
        case GameState::HighScores:     this->highScores();     break;
    }

}

int32_t sin16(uint16_t angle) {

    const int32_t a = fx::isin(angle >> 8), b = fx::isin((angle >> 8) + 1);
    return a + (((b - a) * (angle & 255)) >> 8);

}

// The nearest of 256 directions, found a bit at a time.
uint16_t angleTo(int32_t dx, int32_t dy) {

    uint16_t angle = 0;
    if (dy < 0) { dx = -dx; dy = -dy; angle = 32768; }          // now below: -90 to 90 degrees
    int32_t at = 0;
    for (int32_t step = 8192; step >= 128; step >>= 1) {
        const int32_t cross = dx * cos16((uint16_t)at) - dy * sin16((uint16_t)at);
        if (cross > 0) at += step; else if (cross < 0) at -= step; else break;
    }
    return angle + (uint16_t)at;

}
