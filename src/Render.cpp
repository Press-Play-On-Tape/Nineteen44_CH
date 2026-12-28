#include "Game.h"
#include <CHGame.h>
#include "images/Sprites.h"
#include "utils/Palettes.h"

using namespace Constants;

static const uint8_t Shadow[16] = { 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 15 };
static const uint8_t Flash[16]  = { 13, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 15 };

// ---- drawing --------------------------------------------------------------------------------

void drawMid(const uint8_t *image, int x, int y, bool mirror, const uint8_t *remap) {

    const uint8_t w = image[0], h = image[1];
    x -= w / 2; y -= h / 2;
    if (!mirror) { gfx_sprite4(image, x, y, remap); return; }

    // The library has no mirrored sprite: its runs (length - 1, colour), right to left.

    const uint8_t *d = image + 2;
    for (int row = y; row < y + h; row++) {
        int right = x + w;
        for (uint8_t n = *d++; n; n--, d++) {
            const uint8_t len = (*d >> 4) + 1, c = *d & 15;
            right -= len;
            if (c != Colour::Clear && row >= 0 && row < GFX_H) gfx_hline(right, row, len, remap ? remap[c] : c);
        }
    }

}

void drawFighter(EnemyType type, uint16_t heading, int x, int y, const uint8_t *remap) {

    // The pictures are drawn turning clockwise from straight up, 17 for half a
    // turn; the other half is those, mirrored: 32 directions.

    const uint8_t turn = (uint8_t)((uint16_t)(32768 - heading + 1024) >> 11);
    const bool mirror = turn > 16;
    const uint8_t i = mirror ? 32 - turn : turn;
    drawMid(type == EnemyType::Ace ? Images::Ace[i] : Images::Fighter[i], x, y, mirror, remap);

}

void centred(int y, const char *words, uint8_t colour, uint8_t size) {

    if (size == 1) text35s((GFX_W - text35Width(words)) / 2, y, words, colour);
    else text35x2s((GFX_W - text35x2Width(words)) / 2, y, words, colour);

}

void number(char *out, uint32_t value, uint8_t digits) {

    out[digits] = 0;
    while (digits--) { out[digits] = '0' + value % 10; value /= 10; }

}

// ---- the sea and what is on it --------------------------------------------------------------

static const uint8_t *image(Element e) {

    switch (e) {
        case Element::Launch1:      return Images::Launch_1;
        case Element::Launch2:      return Images::Launch_2;
        case Element::Wave1:        return Images::Wave_1;
        case Element::Wave2:        return Images::Wave_2;
        case Element::Cloud_Above:  return Images::Cloud_1;
        case Element::Cloud_Below:  return Images::Cloud_2;
        case Element::Island1:      return Images::Island_1;
        case Element::Island2:      return Images::Island_2;
        default:                    return Images::Island_3;
    }

}

void Game::resetScenery() {

    this->scenery[0] = { 40, 60, Element::Launch2 };
    this->scenery[1] = { 88, 6, Element::Island1 };
    this->scenery[2] = { 30, -48, Element::Cloud_Below };
    this->scenery[3] = { 74, -102, Element::Launch1 };
    this->coasts[0].on = this->coasts[1].on = false;

}

void Game::scrollScenery() {

    if (this->frame & 1) return;

    for (uint8_t i = 0; i < 4; i++) {
        Scenery &s = this->scenery[i];
        const bool cloud = s.element == Element::Cloud_Above || s.element == Element::Cloud_Below;
        s.y += cloud && (this->frame & 2) ? 2 : 1;                      // clouds are higher up, so faster
        if (s.y < 156) continue;

        // Back to the top as something else; never one island straight after another.

        const bool wasIsland = this->scenery[(i + 3) % 4].element >= Element::Island1;
        s.y = -38;
        s.element = (Element)fx::rndRange(0, (int)(wasIsland || this->noIslands ? Element::Island1 : Element::COUNT));
        s.x = fx::rndRange(24, 104);
    }

    for (Coast &c : this->coasts) {
        if (c.on) { if (++c.y > Play_H + 47) c.on = false; }
        else if (!this->noIslands && fx::rndRange(0, 260) == 0) c = { -47, true };
    }

}

void Game::drawSea() {

    gfx_clear(Colour::Sea);

    // Crests, scattered over a 128-row stretch that scrolls round for ever.

    for (uint8_t i = 0; i < 22; i++) {
        const uint8_t x = i * 53 + 17, y = (i * 29 + (this->frame >> 1)) & 127, blink = (this->frame >> 4) + i * 3;
        if ((blink & 7) < 6) gfx_sprite4((i & 3) ? Images::Wave_1 : Images::Wave_2, (x & 127) - 4, y - 3);
    }

    for (const Scenery &s : this->scenery) {
        if (s.element == Element::Cloud_Above || s.element == Element::Cloud_Below) continue;
        drawMid(image(s.element), s.x, s.y);
    }
    if (this->coasts[0].on) drawMid(Images::Coast, Images::Coast_W / 2, this->coasts[0].y);
    if (this->coasts[1].on) drawMid(Images::Coast, GFX_W - Images::Coast_W / 2, this->coasts[1].y, true);

}

void Game::drawClouds(bool above) {

    for (const Scenery &s : this->scenery) if (s.element == (above ? Element::Cloud_Above : Element::Cloud_Below)) drawMid(image(s.element), s.x, s.y);

}

// ---- the game -------------------------------------------------------------------------------

void Game::drawPlayer() {

    const Player &p = this->player;
    int x = p.x >> 8, y = p.y >> 8;
    const uint8_t *remap = (p.hurt & 2) ? Flash : nullptr;

    if (p.dying) {
        if (p.health <= 0) { if (p.dying < 40) drawMid(Images::Player[0], x, y); }
        else if (p.dying < 82) drawMid(Images::Player_Fall[(p.dying - 1) * 4 / 81], x, y);
        return;
    }
    if (p.loop) {
        y -= (sin16((uint16_t)(p.loop * 32768L / (Loop_Frames + 1))) * 16) >> 8;     // forward, over the top, and back
        drawMid(Images::Player_Loop[(p.loop - 1) * 12 / Loop_Frames], x, y);
        return;
    }

    const uint8_t lean = p.bank < 0 ? -p.bank : p.bank;
    const uint8_t i = lean > 16 ? 2 : (lean > 5 ? 1 : 0);
    drawMid(Images::Player[i], x, y, p.bank < 0, remap);

    // The propellers, a blur in front of each engine.

    const int8_t out = i == 2 ? 4 : 5;
    if (this->frame & 2) { gfx_hline(x - out - 2, y - 8, 5, Colour::Silver); gfx_hline(x + out - 2, y - 8, 5, Colour::Silver); }

}

void Game::drawWorld() {

    const Player &p = this->player;
    this->drawSea();

    for (const Enemy &e : this->enemies) {                              // boats, then everyone's shadows
        if (!e.on || e.delay || e.type != EnemyType::Boat) continue;
        const int x = e.x >> 8, y = e.y >> 8, gunY = y + 14;
        drawMid(Images::Destroyer, x, y, false, e.flash ? Flash : nullptr);
        const int tipX = x + ((sin16(e.turret) * 9) >> 8), tipY = gunY + ((cos16(e.turret) * 9) >> 8);
        gfx_line(x, gunY, tipX, tipY, Colour::Black); gfx_line(x + 1, gunY, tipX + 1, tipY, Colour::Black);
        drawMid(Images::Gun, x, gunY);
    }
    for (const Enemy &e : this->enemies) {
        if (!e.on || e.delay || e.type == EnemyType::Boat) continue;
        const int x = (e.x >> 8) + 7, y = (e.y >> 8) + 11;
        if (e.type == EnemyType::Bomber) drawMid(Images::Bomber, x, y, false, Shadow);
        else drawFighter(e.type, e.heading, x, y, Shadow);
    }
    if (!p.dying && !p.loop) drawMid(Images::Player[0], (p.x >> 8) + 7, (p.y >> 8) + 11, false, Shadow);

    this->drawClouds(false);

    static const uint8_t * const items[] = { Images::Item_Fuel, Images::Item_Bullets, Images::Item_Health, Images::Item_Power };
    if (this->item.on) drawMid(items[(uint8_t)this->item.type], this->item.x >> 8, this->item.y >> 8);

    for (const Bullet &b : this->bullets) if (b.on) drawMid(b.ace ? Images::Bullet_Single : Images::Bullet_Player, b.x >> 8, b.y >> 8);

    for (const Enemy &e : this->enemies) {
        if (!e.on || e.delay || e.type == EnemyType::Boat) continue;
        const uint8_t *remap = e.flash ? Flash : nullptr;
        if (e.type == EnemyType::Bomber) drawMid(Images::Bomber, e.x >> 8, e.y >> 8, false, remap);
        else drawFighter(e.type, e.heading, e.x >> 8, e.y >> 8, remap);
    }
    for (const Blast &b : this->blasts) if (b.on) drawMid(b.water ? Images::Splash_Water[b.age / 6] : Images::Explosion[b.age / 5], b.x, b.y);

    this->drawPlayer();
    this->drawClouds(true);
    for (const Bullet &b : this->enemyBullets) if (b.on) drawMid(b.ace ? Images::Bullet_Ace : Images::Bullet_Enemy, b.x >> 8, b.y >> 8);    // never hidden

    this->drawHud();

}

static void gauge(int x, char letter, int16_t value, uint8_t colour, bool blink) {

    const char words[2] = { letter, 0 };
    text35(x, Play_H + 3, words, Colour::Silver);
    gfx_fillRect(x + 5, Play_H + 3, 28, 5, Colour::Gunmetal);
    if (value <= 0 || (value <= 4000 && blink)) return;
    gfx_fillRect(x + 5, Play_H + 3, (value + 499) / 500, 5, value <= 4000 ? Colour::Red : colour);
    gfx_hline(x + 5, Play_H + 3, (value + 499) / 500, Colour::White);

}

void Game::drawHud() {

    const Player &p = this->player;
    const bool blink = this->frame & 16;
    char words[6];

    gfx_fillRect(0, Play_H, GFX_W, GFX_H - Play_H, Colour::Black);
    gfx_hline(0, Play_H, GFX_W, Colour::Steel);
    number(words, p.score, 4);
    text35(3, Play_H + 3, words, Colour::White);
    gauge(24, 'H', p.health, Colour::Leaf, blink);
    gauge(62, 'F', p.fuel, Colour::Gold, blink);
    drawMid(Images::Bullet_Single, 104, Play_H + 5);
    number(words, p.bullets, 2);
    if (p.bullets > 16 || !blink) text35(108, Play_H + 3, words, p.bullets > 16 ? Colour::White : Colour::Red);
    for (uint8_t i = 0; i < p.powerUp; i++) gfx_pixel(118 + (i % 5) * 2, Play_H + 4 + (i / 5) * 2, Colour::Shallows);

}
