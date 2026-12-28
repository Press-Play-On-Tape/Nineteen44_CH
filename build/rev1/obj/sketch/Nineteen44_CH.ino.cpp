#include <Arduino.h>
#line 1 "/Users/simonholmes/projects/Nineteen44_CH/Nineteen44_CH.ino"
// Nineteen44: Return to Midway, for CHGame.
//
// A port of Filmote's Arduboy game, which is kept in Nineteen44/.
// The pictures are in art/*.png: edit them, then run scripts/make_art.py.

// Arduino finds libraries from the sketch's own includes, so both are named here.
#include <CHGame.h>
#include <CHGfx.h>

#include "src/Game.h"
#include "src/utils/Cookie.h"
#include "src/utils/Palettes.h"

static Game game;

void setup() {

    chgame.boot();
    dbg::begin("NINETEEN44 1.0");
    gfx_begin(GFX_DIV2, GFX_12BPP);
    pal::init(Palettes::Splash);
    pal::setCycling(false);
    chgame.setFrameRate(Constants::Frame_Rate);
    game.setup();

}

void loop() {

    dbg::poll();
    if (!chgame.nextFrame()) return;
    chgame.pollButtons();               // START held for 3 s leaves for the game menu, from here

    pal::tick();
    audio::update();
    cookie.flush();                     // a changed save is written here

    game.loop();

    pal::commit();
    gfx_flushAsync();

}
