#include "Game.h"
#include <CHGame.h>
#include "Sound.h"
#include "utils/Cookie.h"
#include "utils/Palettes.h"

using namespace Constants;
using Sound::Effect;

static bool near(int32_t ax, int32_t ay, int32_t bx, int32_t by, int32_t w, int32_t h) {

    const int32_t dx = ax - bx, dy = ay - by;
    return dx < (w * 256) && dx > -(w * 256) && dy < (h * 256) && dy > -(h * 256);

}

// ---- enemies --------------------------------------------------------------------------------

void Enemy::launch(const int8_t *f) {

    *this = Enemy();
    this->type = (EnemyType)f[0];
    this->path = &Missions::paths[f[1]];

    // The Arduboy flew from left to right on 128 x 64. Its "along" is up the
    // screen here, and its "across", 64 pixels, is spread over 128.

    this->x = (64 + (f[3] + 8) * 2) * 256;
    this->y = (-14 - f[2]) * 256;
    if (this->type == EnemyType::Boat) this->y = -32 * 256;
    if (this->type == EnemyType::Bomber) this->y = -18 * 256;
    this->delay = f[4];
    this->heading = this->path->heading;
    this->sense = 1;
    if (f[5]) { this->y = 96 * 256; this->heading = 32768 - this->heading; this->sense = -this->sense; }     // from behind
    if (f[6]) { this->heading = -this->heading; this->sense = -this->sense; }                               // mirrored
    this->hits = f[7];
    this->shots = Enemy_Shots;
    this->on = true;

}

void Enemy::move() {

    if (!this->on) return;
    if (this->flash) this->flash--;
    if (this->delay) { this->delay--; return; }

    if (this->left == 0 && this->leg < this->path->legs) {
        this->left = this->path->leg[this->leg].frames;
        this->turn = this->path->leg[this->leg].turn * this->sense;
        this->leg++;
    }
    if (this->left) { this->heading += this->turn; this->left--; }

    this->x += (sin16(this->heading) * this->path->speed) >> 8;
    this->y += (cos16(this->heading) * this->path->speed) >> 8;

    // Gone, once it has been on the screen and has left it.

    const int16_t px = this->x >> 8, py = this->y >> 8, w = this->halfW() + 5, h = this->halfH() + 5;
    const bool inside = px > -w && px < 128 + w && py > -h && py < Play_H + h;
    if (inside) this->seen = true;
    if ((this->seen && !inside) || ++this->age > 1500) this->on = false;

}

bool Enemy::hittable() const {

    return this->on && !this->delay && (this->y >> 8) > -this->halfH() && (this->y >> 8) < Play_H;

}

void Game::enemiesShoot() {

    for (Enemy &e : this->enemies) {                                    // the boats' guns follow the player
        if (!e.on || e.type != EnemyType::Boat) continue;
        const int16_t off = (int16_t)(angleTo(this->player.x - e.x, this->player.y - (e.y + (14 * 256))) - e.turret);
        const int16_t most = 400;
        e.turret += off > most ? most : (off < -most ? -most : off);
    }

    if (--this->enemyWait) return;
    this->enemyWait = fx::rndRange(10, 20);

    for (Enemy &e : this->enemies) {
        const int16_t px = e.x >> 8, py = e.y >> 8;
        if (!e.hittable() || !e.shots || px < 0 || px > 127 || py < -14) continue;
        const bool boat = e.type == EnemyType::Boat;
        const int32_t fromY = e.y + (boat ? 14 * 256 : 0);
        const uint16_t facing = boat ? e.turret : e.heading;
        const int16_t off = (int16_t)(angleTo(this->player.x - e.x, this->player.y - fromY) - facing);
        if (off > Missions::deg(9) || off < -Missions::deg(9)) continue;            // not lined up

        for (uint8_t i = 0; i < Enemy_Bullets_Max[cookie.level]; i++) {
            Bullet &b = this->enemyBullets[i];
            if (b.on) continue;
            const int32_t s = sin16(facing), c = cos16(facing);
            b = { e.x + s * 9, fromY + c * 9, (int16_t)((s * Enemy_Bullet_Speed) >> 8), (int16_t)((c * Enemy_Bullet_Speed) >> 8), true, e.type == EnemyType::Ace };
            e.shots--;
            Sound::play(Effect::Enemy_Gun);
            return;
        }
        return;
    }

}

void Game::launchFormation() {

    const uint8_t entry = Missions::missions[this->mission % Missions::Count][this->formation++];
    this->noIslands = entry & Missions::S;
    const int8_t *f = Missions::formations[entry & 15];
    const uint8_t count = *f++;
    for (uint8_t i = 0; i < Enemy_Count; i++) {
        this->enemies[i].on = false;
        if (i < count) this->enemies[i].launch(f + i * 8);
    }

}

// ---- a game, a mission ----------------------------------------------------------------------

void Game::newGame() {

    this->mission = 0;
    this->player = Player();
    this->player.fuel = Fuel_Max;
    this->player.health = Health_Max;
    this->player.bullets = Bullets_Max;

}

void Game::startMission() {

    Player &p = this->player;

    // EASY and MEDIUM fill up for each mission. HARD carries on with what is
    // left, topped up to a minimum.

    if (cookie.level < 2 || this->mission == 60) { p.fuel = Fuel_Max; p.health = Health_Max; p.bullets = Bullets_Max; }
    if (p.fuel < 4000) p.fuel = 4000;
    if (p.health < 4000) p.health = 4000;
    if (p.bullets < 10) p.bullets = 10;
    p.powerUp = p.loop = p.reload = p.hurt = p.dying = 0;
    p.bank = 0;
    p.x = 64 * 256; p.y = 98 * 256;

    for (Enemy &e : this->enemies) e.on = false;
    for (Bullet &b : this->bullets) b.on = false;
    for (Bullet &b : this->enemyBullets) b.on = false;
    for (Blast &b : this->blasts) b.on = false;
    this->item.on = false;
    this->itemWait = Item_Delay_Min;
    this->enemyWait = 5;
    this->formation = 0;
    this->noIslands = false;
    this->intro = 90;
    this->resetScenery();
    Sound::start();
    chgame.setFrameRate(this->rate());

}

uint8_t Game::rate() const {

    const uint16_t fps = Frame_Rate + (this->mission + 1) * Frame_Rate_Inc[cookie.level];
    return fps > Frame_Rate_Most ? Frame_Rate_Most : fps;

}

// ---- items ----------------------------------------------------------------------------------

void Game::launchItem() {

    ItemType type = (ItemType)fx::rndRange(0, (int)ItemType::COUNT);
    if (this->player.fuel <= 4000) type = ItemType::Fuel;
    else if (this->player.health <= 4000) type = ItemType::Health;

    int32_t most = 14000 - (int32_t)this->mission * Item_Dec[cookie.level];
    if (most < 7000) most = 7000;
    int32_t value = fx::rndRange(most / 2, most);
    if (type == ItemType::Bullets || type == ItemType::PowerUp) value = value * Bullets_Max / 14000;

    this->item = { fx::rndRange(14, 114) * 256, -10 * 256, (int16_t)fx::rndRange(200, 380), (int16_t)value, type, true };

    uint16_t later = this->mission * Item_Delay_Inc[cookie.level];
    if (later > 200) later = 200;
    this->itemWait = fx::rndRange(Item_Delay_Min, Item_Delay_Max) + later;

}

// ---- the player -----------------------------------------------------------------------------

void Game::shoot(int16_t angle) {

    Player &p = this->player;
    if (!p.bullets) return;
    for (Bullet &b : this->bullets) {
        if (b.on) continue;
        b = { p.x, p.y - (12 * 256), (int16_t)((sin16(angle) * Bullet_Speed) >> 8), (int16_t)-((cos16(angle) * Bullet_Speed) >> 8), true, angle != 0 };
        p.bullets--;
        return;
    }

}

void Game::movePlayer() {

    Player &p = this->player;
    if (p.hurt) p.hurt--;
    if (p.reload) p.reload--;

    int8_t lean = 0;
    if (p.loop) {
        if (++p.loop > Loop_Frames) p.loop = 0;
    }
    else {
        p.fuel -= Fuel_Dec;
        if (chgame.pressed(UP_BUTTON)) p.y -= Player_Speed_Y;
        if (chgame.pressed(DOWN_BUTTON)) p.y += Player_Speed_Y;
        if (chgame.pressed(LEFT_BUTTON)) { p.x -= Player_Speed_X; lean = -24; }
        if (chgame.pressed(RIGHT_BUTTON)) { p.x += Player_Speed_X; lean = 24; }
        if (p.x < 13 * 256) p.x = 13 * 256;
        if (p.x > 115 * 256) p.x = 115 * 256;
        if (p.y < 14 * 256) p.y = 14 * 256;
        if (p.y > (Play_H - 13) * 256) p.y = (Play_H - 13) * 256;

        if (chgame.justPressed(B_BUTTON)) { p.loop = 1; Sound::play(Effect::Loop); }

        if ((chgame.justPressed(A_BUTTON) || (chgame.pressed(A_BUTTON) && !p.reload)) && p.bullets) {
            p.reload = Fire_Repeat;
            this->shoot(0);
            if (p.powerUp && p.bullets > 1) { p.powerUp--; this->shoot(-Missions::deg(20)); this->shoot(Missions::deg(20)); }
            Sound::play(Effect::Gun);
        }
    }
    p.bank += p.bank < lean ? 2 : (p.bank > lean ? -2 : 0);

}

void Game::moveBullets() {

    const auto move = [](Bullet &b) {
        if (!b.on) return;
        b.x += b.vx; b.y += b.vy;
        if (b.x < -4 * 256 || b.x > 132 * 256 || b.y < -4 * 256 || b.y > Play_H * 256) b.on = false;
    };
    for (Bullet &b : this->bullets) move(b);
    for (Bullet &b : this->enemyBullets) move(b);

    if (this->item.on) {
        this->item.y += this->item.speed;
        if (this->item.y > (Play_H + 8) * 256) this->item.on = false;
    }

}

void Game::collisions() {

    Player &p = this->player;

    for (Bullet &b : this->bullets) {
        if (!b.on) continue;
        for (Enemy &e : this->enemies) {
            if (!e.hittable() || !near(b.x, b.y, e.x, e.y, e.halfW() + 2, e.halfH() + 1)) continue;
            b.on = false;
            if (--e.hits) { e.flash = 4; Sound::play(Effect::Hit); break; }
            e.on = false;
            if (p.score < 9999) p.score++;
            const int16_t x = e.x >> 8, y = e.y >> 8;
            this->blast(x, y);
            if (e.type == EnemyType::Bomber) { this->blast(x - 12, y + 3); this->blast(x + 12, y + 2); }
            if (e.type == EnemyType::Boat) { this->blast(x + 2, y - 18); this->blast(x - 2, y + 17); }
            Sound::play(Effect::Explode);
            break;
        }
    }

    if (p.loop) return;                                                 // nothing touches it up there

    if (this->item.on && near(p.x, p.y, this->item.x, this->item.y, 15, 14)) {
        const int16_t v = this->item.value;
        switch (this->item.type) {
            case ItemType::Fuel:    if (p.fuel < v) p.fuel = v; break;
            case ItemType::Health:  p.health = p.health + v > Health_Max ? Health_Max : p.health + v; break;
            case ItemType::PowerUp: p.powerUp = PowerUp_Max;            // and its bullets: fall through
            default:                p.bullets = p.bullets + v > Bullets_Max ? Bullets_Max : p.bullets + v; break;
        }
        this->item.on = false;
        Sound::play(Effect::Collect);
    }

    for (Bullet &b : this->enemyBullets) {
        if (!b.on || !near(b.x, b.y, p.x, p.y, 8, 8)) continue;
        b.on = false;
        p.health -= b.ace ? Hit_Ace_Bullet : Hit_Bullet;
        p.hurt = 8;
        Sound::play(Effect::Hurt);
    }

    for (const Enemy &e : this->enemies) {
        if (!e.hittable() || e.type == EnemyType::Boat || !near(p.x, p.y, e.x, e.y, e.halfW() + 7, e.halfH() + 6)) continue;
        p.health -= Hit_Plane;
        if (!p.hurt) { p.hurt = 8; Sound::play(Effect::Hurt); }
        break;
    }

}

void Game::blast(int16_t x, int16_t y, bool water) {

    for (Blast &b : this->blasts) if (!b.on) { b = { x, y, 0, true, water }; return; }

}

void Game::moveBlasts() {

    for (Blast &b : this->blasts) {
        if (!b.on) continue;
        if (this->frame & 1) b.y++;
        if (++b.age >= (b.water ? 24 : 35)) b.on = false;
    }

}

// ---- a frame of play ------------------------------------------------------------------------

void Game::play() {

    Player &p = this->player;

    if (!p.dying && chgame.justPressed(START_BUTTON)) { this->setState(GameState::Paused); this->paused(); return; }

    this->scrollScenery();
    this->moveBlasts();
    this->moveBullets();
    for (Enemy &e : this->enemies) e.move();

    if (this->intro) { if (--this->intro == 0) this->launchFormation(); }

    if (p.dying) {

        // Out of fuel it spins down into the sea; out of health it blows up.

        p.dying++;
        const int16_t x = p.x >> 8, y = p.y >> 8;
        if (p.health <= 0) {
            if (p.dying % 9 == 4 && p.dying < 60) { this->blast(x + fx::rndRange(-9, 10), y + fx::rndRange(-9, 10)); Sound::play(Effect::Explode); }
        }
        else if (p.dying == 82) this->blast(x, y, true);
        if (p.dying == 40) Sound::failure();
        if (p.dying > 170) { this->setState(GameState::Game_Over); chgame.setFrameRate(Frame_Rate); this->gameOver(); return; }

    }
    else {

        this->movePlayer();
        if (!this->intro) {
            this->collisions();
            this->enemiesShoot();
            if (!this->item.on && --this->itemWait <= 0) this->launchItem();
        }

        if (p.health <= 0 || p.fuel <= 0) {
            if (p.health < 0) p.health = 0;
            if (p.fuel < 0) p.fuel = 0;
            p.dying = 1;
            p.loop = 0;
            Sound::stop();
            if (p.health) Sound::play(Effect::Fall);
        }
        else if (!this->intro) {

            bool clear = true;
            for (const Enemy &e : this->enemies) if (e.on) clear = false;
            if (clear) {
                if (this->formation < Missions::Per_Mission) this->launchFormation();
                else { this->mission++; Sound::success(); this->setState(GameState::FlyOff); }
            }

        }

    }

    gfx_wait();
    this->drawWorld();

    if (this->intro) {
        char words[12] = "MISSION 000";
        number(words + 8, this->mission + 1, 3);
        gfx_hline(20, 45, 88, Colour::White); gfx_hline(20, 63, 88, Colour::White);
        centred(49, words, Colour::Gold, 2);
    }

}

void Game::paused() {

    gfx_wait();
    this->drawWorld();
    centred(52, "PAUSED", Colour::White, 2);
    if (this->ticks > 1 && chgame.justPressed(START_BUTTON | A_BUTTON)) this->setState(GameState::Playing);

}

// The mission is done: it opens up and is gone off the top.
void Game::flyOff() {

    Player &p = this->player;
    p.loop = p.hurt = 0;
    if (p.bank) p.bank += p.bank > 0 ? -1 : 1;
    p.y -= this->ticks * 8;
    for (Bullet &b : this->enemyBullets) b.on = false;
    this->scrollScenery();
    this->moveBlasts();
    this->moveBullets();
    gfx_wait();
    this->drawWorld();
    if (p.y < -20 * 256 && this->ticks > 70) { chgame.setFrameRate(Frame_Rate); this->setState(GameState::Mission_Over); }

}
