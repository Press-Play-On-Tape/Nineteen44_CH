#include "Game.h"
#include <CHGame.h>
#include "Sound.h"
#include "images/Sprites.h"
#include "utils/Cookie.h"
#include "utils/Palettes.h"

using namespace Constants;

// Press Play On Tape's splash, in its own palette.
void Game::splash() {

    const uint8_t step = (this->ticks / 20) % 4;
    gfx_wait();
    gfx_clear(0);
    gfx_sprite4(Images::Splash_PPOT, 32, 49);
    if (step < 2) gfx_sprite4(Images::Splash_Arrow, 91, 57);
    if (step > 0) gfx_pixel(52, 61 + step, 1);
    if (step == 1 || step == 3) gfx_sprite4(Images::Splash_Spindle, 45, 60);

    if (this->ticks > 20 && chgame.justPressed(A_BUTTON | B_BUTTON | START_BUTTON | SELECT_BUTTON)) {
        fx::reseed();
        gfx_clear(0);
        pal::init(Palettes::Game);
        pal::setCycling(false);
        this->setState(GameState::Title_Init);
    }

}

// The player's plane after two fighters, up the screen.
void Game::flyPast() {

    const int t = this->ticks % 420;
    const auto sway = [&](int phase) { return (int)((sin16((uint16_t)((t + phase) * 420)) * 9) >> 8); };
    const auto lean = [&](int phase) { return (uint16_t)(32768 - ((cos16((uint16_t)((t + phase) * 420)) * 2600) >> 8)); };
    const struct { int x, y; uint16_t heading; } planes[2] = { { 40 + sway(30), 150 - t, lean(30) }, { 88 + sway(0), 172 - t, lean(0) } };
    for (const auto &p : planes) { drawFighter(EnemyType::Fighter, p.heading, p.x + 7, p.y + 11, nullptr); }
    drawMid(Images::Player[0], 64 + sway(60), 226 - t);

}

void Game::title() {

    static const char * const names[] = { "< EASY >", "< MEDIUM >", "< HARD >" };

    if (chgame.justPressed(LEFT_BUTTON) && cookie.level > 0) { cookie.level--; cookie.save(); Sound::play(Sound::Effect::Select); }
    if (chgame.justPressed(RIGHT_BUTTON) && cookie.level < 2) { cookie.level++; cookie.save(); Sound::play(Sound::Effect::Select); }
    if (chgame.justPressed(SELECT_BUTTON)) { cookie.sound = !cookie.sound; cookie.save(); Sound::setOn(cookie.sound); }

    this->scrollScenery();
    gfx_wait();
    this->drawSea();
    this->drawClouds(false);
    this->flyPast();
    this->drawClouds(true);
    gfx_sprite4(Images::Title_Logo, 8, 8);
    centred(73, "RETURN TO MIDWAY", Colour::White);
    if (this->ticks & 32) centred(87, "PRESS A", Colour::Gold, 2);
    centred(103, names[cookie.level], Colour::White);
    text35s(4, 119, "B CREDITS", Colour::Foam);
    const char *sound = cookie.sound ? "SEL SOUND ON" : "SEL SOUND OFF";
    text35s(124 - text35Width(sound), 119, sound, Colour::Foam);

    if (chgame.justPressed(A_BUTTON | START_BUTTON)) { this->newGame(); this->setState(GameState::Mission_Init); }
    else if (chgame.justPressed(B_BUTTON)) this->setState(GameState::Credits);

}

void Game::credits() {

    this->scrollScenery();
    gfx_wait();
    this->drawSea();
    this->flyPast();
    centred(12, "CREDITS", Colour::Gold, 2);
    centred(36, "CODE", Colour::Foam);          centred(44, "FILMOTE", Colour::White);
    centred(58, "TEST", Colour::Foam);          centred(66, "PHARAP", Colour::White);
    centred(80, "GRAPHICS", Colour::Foam);      centred(88, "VAMPIRICS", Colour::White);
    centred(112, "A HIGH SCORES   B BACK", Colour::Gold);

    if (chgame.justPressed(A_BUTTON)) { this->line = 255; this->clearHeld = 0; this->setState(GameState::HighScores); }
    else if (chgame.justPressed(B_BUTTON)) this->setState(GameState::Title);

}

void Game::missionOver() {

    // EASY and MEDIUM have a last mission.

    if ((cookie.level == 0 && this->mission >= Missions_Easy) || (cookie.level == 1 && this->mission >= Missions_Medium)) { this->setState(GameState::Game_Over); this->gameOver(); return; }

    char words[] = "SCORE 0000";
    number(words + 6, this->player.score, 4);
    this->scrollScenery();
    gfx_wait();
    this->drawSea();
    this->flyPast();
    gfx_sprite4(Images::Word_Success, 0, 12, nullptr, 512);
    drawMid(Images::Star, 9, 46); drawMid(Images::Star, 119, 46);
    drawMid(Images::Badge, 64, 74);
    centred(93, words, Colour::White, 2);
    centred(114, "PRESS A", Colour::Gold);
    if (this->ticks > 30 && chgame.justPressed(A_BUTTON | START_BUTTON)) this->setState(GameState::Mission_Init);

}

void Game::gameOver() {

    const bool finished = (cookie.level == 0 && this->mission >= Missions_Easy) || (cookie.level == 1 && this->mission >= Missions_Medium);
    char score[] = "SCORE 0000", high[] = "GH 0000";
    const uint16_t best = cookie.scores[0].score;
    number(score + 6, this->player.score, 4);
    number(high + 3, this->player.score > best ? this->player.score : best, 4);

    this->scrollScenery();
    gfx_wait();
    this->drawSea();
    this->flyPast();
    if (finished) gfx_sprite4(Images::Word_Complete, 2, 12, nullptr, 512);
    else {
        drawMid(Images::Word_Game, 64, 19);
        drawMid(Images::Word_Over, 64, 54);
        for (uint8_t i = 0; i < 5; i++) drawMid(Images::Star, 20 + i * 22, 81);
    }
    centred(93, score, Colour::White, 2);
    // HIGH, with its narrow I closed up: 2 pixels each side, as between the other letters.
    text35x2s(31, 106, "H", Colour::Foam);
    text35x2s(37, 106, "I", Colour::Foam);
    text35x2s(43, 106, high, Colour::Foam);
    centred(120, "PRESS A", Colour::Gold);
    if (this->ticks > 30 && chgame.justPressed(A_BUTTON | START_BUTTON)) {
        this->line = cookie.place(this->player.score);
        this->letter = this->clearHeld = 0;
        this->setState(GameState::HighScores);
    }

}

void Game::highScores() {

    const bool entering = this->line < Score_Count;
    if (entering) {
        char &c = cookie.scores[this->line].name[this->letter];
        if (chgame.repeat(UP_BUTTON)) c = c == 'Z' ? 'A' : c + 1;
        if (chgame.repeat(DOWN_BUTTON)) c = c == 'A' ? 'Z' : c - 1;
        if (chgame.justPressed(LEFT_BUTTON) && this->letter > 0) this->letter--;
        if (chgame.justPressed(RIGHT_BUTTON) && this->letter < 2) this->letter++;
        if (this->ticks > 1 && chgame.justPressed(A_BUTTON | START_BUTTON)) { this->line = 255; cookie.save(); Sound::play(Sound::Effect::Collect); }
    }
    else {
        // UP and DOWN held together clear the table.
        if (chgame.pressed(UP_BUTTON | DOWN_BUTTON)) { if (++this->clearHeld == 60) { cookie.clearScores(); cookie.save(); this->clearHeld = 0; Sound::play(Sound::Effect::Explode); } }
        else this->clearHeld = 0;
        if (this->ticks > 1 && chgame.justPressed(A_BUTTON | B_BUTTON | START_BUTTON)) { this->setState(GameState::Title_Init); return; }
    }

    this->scrollScenery();
    gfx_wait();
    this->drawSea();
    drawMid(Images::Word_Aces, 64, 20);
    gfx_fillRect(14, 38, 100, 74, Colour::DeepSea);
    gfx_rect(14, 38, 100, 74, Colour::Foam);
    for (uint8_t i = 0; i < Score_Count; i++) {
        const ScoreLine &s = cookie.scores[i];
        const int y = 43 + i * 14;
        char digits[5];
        number(digits, s.score, 4);
        for (uint8_t j = 0; j < 3; j++) {
            const char one[2] = { s.name[j], 0 };
            const bool here = i == this->line && j == this->letter;
            if (here && (this->ticks & 8)) gfx_fillRect(23 + j * 9, y - 2, 10, 14, Colour::Red);
            text35x2s(25 + j * 9, y, one, i == this->line ? Colour::Gold : Colour::White);
        }
        text35x2s(72, y, digits, i == this->line ? Colour::Gold : Colour::White);
    }
    centred(118, entering ? "D-PAD CHANGE   A SAVE" : "PRESS A", Colour::Gold);

}
