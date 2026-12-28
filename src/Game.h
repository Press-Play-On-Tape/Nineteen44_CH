#pragma once
#include <stdint.h>
#include "Missions.h"
#include "utils/Constants.h"

enum class GameState : uint8_t { Splash, Title_Init, Title, Credits, Mission_Init, Playing, Paused, FlyOff, Mission_Over, Game_Over, HighScores };
enum class ItemType : uint8_t { Fuel, Bullets, Health, PowerUp, COUNT };
enum class Element : uint8_t { Launch1, Launch2, Wave1, Wave2, Cloud_Above, Cloud_Below, Island1, Island2, Island3, COUNT };

// Places are the middle of the thing, in 1/256ths of a pixel.

struct Player {
    int32_t x, y;
    int16_t fuel, health;
    uint16_t score;
    uint8_t bullets, powerUp;
    uint8_t loop;                   // frames into the loop; 0: not looping
    uint8_t reload;
    int8_t bank;                    // -24 .. 24: eases into and out of a turn
    uint8_t hurt;                   // frames of flashing left
    uint8_t dying;                  // frames since it was lost
};

struct Enemy {
    int32_t x, y;
    const Missions::Path *path;
    uint16_t heading;
    uint16_t turret;                // a boat's gun, the way a heading goes
    uint16_t age;
    int16_t turn;
    uint8_t leg, left;              // which leg of the path, and the frames left of it
    uint8_t delay;
    int8_t sense;                   // -1: it turns the other way
    EnemyType type;
    uint8_t hits, shots, flash;
    bool on, seen;

    void launch(const int8_t *line);
    void move();
    bool hittable() const;
    int16_t halfW() const           { return type == EnemyType::Bomber ? 18 : 8; }
    int16_t halfH() const           { return type == EnemyType::Boat ? 28 : (type == EnemyType::Bomber ? 11 : 8); }
};

struct Bullet  { int32_t x, y; int16_t vx, vy; bool on, ace; };
struct Item    { int32_t x, y; int16_t speed, value; ItemType type; bool on; };
struct Blast   { int16_t x, y; uint8_t age; bool on, water; };
struct Scenery { int16_t x, y; Element element; };
struct Coast   { int16_t y; bool on; };

struct Game {

    GameState state;
    uint16_t ticks;                 // in this state
    uint32_t frame;

    Player player;
    Enemy enemies[Constants::Enemy_Count];
    Bullet bullets[Constants::Player_Bullets];
    Bullet enemyBullets[Constants::Enemy_Bullets];
    Item item;
    Blast blasts[8];
    Scenery scenery[4];
    Coast coasts[2];                // left, right

    uint16_t mission;               // from 0
    uint8_t formation;              // within the mission
    bool noIslands;
    uint8_t intro;                  // frames left of "MISSION 001"
    uint8_t enemyWait;
    int16_t itemWait;
    uint8_t line, letter;           // the high score being entered; 255: none
    uint8_t clearHeld;

    void setup();
    void loop();
    void setState(GameState s)      { state = s; ticks = 0; }
    uint8_t rate() const;

    // Screens.cpp
    void splash();
    void title();
    void credits();
    void missionOver();
    void gameOver();
    void highScores();
    void flyPast();

    // Play.cpp
    void newGame();
    void startMission();
    void play();
    void paused();
    void flyOff();
    void movePlayer();
    void moveBullets();
    void enemiesShoot();
    void collisions();
    void launchFormation();
    void launchItem();
    void shoot(int16_t angle);
    void blast(int16_t x, int16_t y, bool water = false);
    void moveBlasts();

    // Render.cpp
    void resetScenery();
    void scrollScenery();
    void drawSea();
    void drawClouds(bool above);
    void drawWorld();
    void drawPlayer();
    void drawHud();

};

int32_t sin16(uint16_t angle);                      // 65536 a turn -> -256 .. 256
inline int32_t cos16(uint16_t angle)                { return sin16(angle + 16384); }
uint16_t angleTo(int32_t dx, int32_t dy);           // a heading: 0 is down, more is to the right

// A sprite about its middle; mirrored, or recoloured, if asked.
void drawMid(const uint8_t *image, int x, int y, bool mirror = false, const uint8_t *remap = nullptr);
void drawFighter(EnemyType type, uint16_t heading, int x, int y, const uint8_t *remap = nullptr);
void centred(int y, const char *words, uint8_t colour, uint8_t size = 1);
void number(char *out, uint32_t value, uint8_t digits);
