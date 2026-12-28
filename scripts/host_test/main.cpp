// Plays Nineteen44 on this computer: see run.sh. The sketch itself is
// included, so its own setup() and loop() run, a frame at a time.
#include <map>
#include <string>
#include "Nineteen44_CH.ino"

static uint32_t now = 0;
static uint8_t held = 0;
uint32_t micros() { return now; }
uint8_t chgame_readButtons() { return held; }
bool framebufferKept();                             // framebuffer.cpp
void framebufferGuard();
static uint8_t scratch[1024];
uint8_t *gfx_chunkScratch() { return scratch; }
void gfx__begin(uint8_t, uint8_t) {}
void gfx__begin12(uint8_t) {}
void gfx_wait() {}
void gfx_waitRow(int) {}
int gfx_flushRow() { return GFX_H; }
bool gfx__paletteTake(uint16_t out[16]);
static uint16_t shown[16];
static uint8_t glass[GFX_FB_BYTES];
void gfx_flushAsync() { gfx__paletteTake(shown); memcpy(glass, gfx_fb, sizeof glass); }
namespace dbg { void begin(const char *) {} void poll() {} }

static void fail(const std::string &what) { fprintf(stderr, "FAILED at frame %u: %s\n", game.frame, what.c_str()); exit(1); }
#define expect(ok, what) do { if (!(ok)) fail(what); } while (0)

static void shot(const std::string &name) {
    FILE *f = fopen(("shots/" + name + ".ppm").c_str(), "wb");
    fprintf(f, "P6 128 128 255\n");
    for (int y = 0; y < 128; y++) for (int x = 0; x < 128; x++) {
        const uint8_t two = glass[y * GFX_FB_STRIDE + x / 2];
        const uint16_t c = shown[(x & 1) ? two >> 4 : two & 15];
        const uint8_t rgb[3] = { (uint8_t)((c >> 12) * 17), (uint8_t)((c >> 7 & 15) * 17), (uint8_t)((c >> 1 & 15) * 17) };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
}

static void tick(uint8_t b = 0) {
    held = b; now += 25000; loop();
    expect(framebufferKept(), "drew past the end of the framebuffer");
    if (game.state > GameState::Credits) for (int i = 0; i < GFX_FB_BYTES; i++) expect((glass[i] & 15) != 15 && glass[i] >> 4 != 15, "the see-through colour was drawn");
}
static void ticks(int n, uint8_t b = 0) { while (n--) tick(b); }
static void press(uint8_t b) { tick(b); tick(0); }
static void toPlay() { for (int i = 0; game.state != GameState::Playing; i++) { expect(i < 200, "reaches the game"); ticks(35); press(A_BUTTON); } }

static void screens() {
    ticks(12); expect(game.state == GameState::Splash, "splash"); shot("01_Splash");
    ticks(20); press(A_BUTTON); expect(game.state == GameState::Title, "title"); ticks(60); shot("02_Title");
    ticks(100); shot("02_Title_Planes");
    press(RIGHT_BUTTON); expect(cookie.level == 1, "level up"); press(RIGHT_BUTTON); press(RIGHT_BUTTON); expect(cookie.level == 2, "no further"); press(LEFT_BUTTON); press(LEFT_BUTTON); expect(cookie.level == 0, "and down");
    press(SELECT_BUTTON); expect(!cookie.sound, "sound off"); { Cookie c; c.load(); expect(!c.sound, "saved"); } press(SELECT_BUTTON);
    press(B_BUTTON); expect(game.state == GameState::Credits, "credits"); shot("03_Credits"); press(B_BUTTON);
    press(A_BUTTON); expect(game.state == GameState::Playing, "play"); ticks(40); shot("04_Mission");

    // Banking, the loop, out-of-reach edges, the pause.
    const int32_t x0 = game.player.x; ticks(20, RIGHT_BUTTON); expect(game.player.x > x0 && game.player.bank > 16, "banks right"); shot("05_Bank_Right");
    ticks(26); expect(game.player.bank == 0, "levels out"); ticks(20, LEFT_BUTTON); shot("05_Bank_Left"); ticks(20);
    press(START_BUTTON); expect(game.state == GameState::Paused, "paused"); shot("06_Paused"); press(START_BUTTON); expect(game.state == GameState::Playing, "carries on");
    tick(B_BUTTON); for (int i = 0; game.player.loop; i++) { if (i % 9 == 0) shot("07_Loop_" + std::to_string(i / 9)); tick(); expect(i < 60, "the loop ends"); }
    ticks(400, UP_BUTTON | LEFT_BUTTON); expect(game.player.x >= 0 && game.player.y >= 0, "stays on the screen");

    // Mirrored formations really are mirrored (they weren't, on the Arduboy).
    for (auto &e : game.enemies) e.on = false;
    const int8_t a[8] = { 0, Missions::Swing, 0, -8, 0, 0, 0, 1 }, b[8] = { 0, Missions::Swing, 0, -8, 0, 0, 1, 1 };
    Enemy l, r; l.launch(a); r.launch(b); for (int i = 0; i < 100; i++) { l.move(); r.move(); }
    expect(l.x > 64 * 256 && abs((l.x - 64 * 256) + (r.x - 64 * 256)) < 256 && abs(l.y - r.y) < 256, "mirrored");

    // Lost both ways, to the high scores and back.
    game.player.health = Constants::Health_Max; game.player.fuel = 5; game.player.score = 77;
    for (int i = 0; game.state == GameState::Playing; i++) { game.player.health = game.player.dying ? game.player.health : 9000; tick(); if (i == 25 || i == 60 || i == 92) shot("08_NoFuel_" + std::to_string(i)); expect(i < 400, "ends"); }
    expect(game.state == GameState::Game_Over, "game over"); ticks(90); shot("09_GameOver"); press(A_BUTTON);
    expect(game.state == GameState::HighScores && game.line == 0, "a high score"); press(UP_BUTTON); press(RIGHT_BUTTON); press(DOWN_BUTTON); ticks(6); shot("10_HighScores");
    press(A_BUTTON); expect(cookie.scores[0].score == 77 && cookie.scores[0].name[0] == 'B' && cookie.scores[0].name[1] == 'Z' && cookie.scores[1].score == 10, "kept");
    { Cookie c; c.load(); expect(c.scores[0].score == 77, "saved"); }
    ticks(70, UP_BUTTON | DOWN_BUTTON); expect(cookie.scores[0].score == 10, "cleared"); tick();
    press(A_BUTTON); expect(game.state == GameState::Title, "title again");

    press(A_BUTTON); ticks(5); game.player.health = 1; game.player.fuel = 9000;
    ticks(95); Enemy &e = game.enemies[0]; e.x = game.player.x; e.y = game.player.y; e.on = true; e.delay = 0; e.hits = 1; ticks(28); shot("11_Shot_Down");
    for (int i = 0; game.state == GameState::Playing; i++) { tick(); expect(i < 400, "ends"); }
}

// Every formation, alone: where it goes, and how sharply. Writes the tracks for run.sh to draw.
static void paths() {
    ticks(30); press(A_BUTTON); toPlay();
    FILE *out = fopen("work/tracks.txt", "w");
    int f = 0, sharpest = 0;
    for (const int8_t *line : Missions::formations) {
        const int n = *line++;
        for (int i = 0; i < n; i++) {
            Enemy e; e.launch(line + i * 8);
            int frames = 0, onScreen = 0; uint16_t was = e.heading;
            while (e.on) {
                e.move(); if (!e.on || e.delay) continue;
                frames++;
                const int turn = abs((int16_t)(e.heading - was)); was = e.heading; sharpest = max(sharpest, turn);
                const int x = e.x >> 8, y = e.y >> 8; if (x >= 0 && x < 128 && y >= 0 && y < Constants::Play_H) onScreen++;
                fprintf(out, "%d %d %d %.2f %.2f\n", f, i, (int)e.type, e.x / 256.0, e.y / 256.0);
            }
            expect(onScreen > 40, "formation " + std::to_string(f) + " enemy " + std::to_string(i) + " is hardly seen: " + std::to_string(onScreen));
            expect(frames < 900, "formation " + std::to_string(f) + " takes too long");
        }
        f++;
    }
    fclose(out);
    printf("the sharpest turn is %.1f degrees a frame (the Arduboy's were 45 or 90)\n", sharpest * 360 / 65536.0);
    expect(sharpest < 65536 / 100, "smooth");
    for (int a = 0; a < 65536; a += 97) { const int off = (int16_t)(angleTo(sin16(a) * 40, cos16(a) * 40) - a); expect(abs(off) < 500, "angleTo"); }
}

// Dodges bullets, picks up items, lines up on the nearest enemy.
static uint8_t pilot() {
    const Player &p = game.player;
    int32_t wantX = 64 << 8, wantY = 96 << 8; uint8_t b = 0; int32_t best = INT32_MAX;
    for (const Enemy &e : game.enemies) if (e.hittable() && e.y < p.y - 2000) { const int32_t d = abs(e.x - p.x) + (p.y - e.y) / 4; if (d < best) { best = d; wantX = e.x; if (abs(e.x - p.x) < 9 * 256) b |= A_BUTTON; } }
    if (game.item.on) { wantX = game.item.x; wantY = game.item.y < 40 * 256 ? 60 * 256 : game.item.y; }
    for (const Bullet &s : game.enemyBullets) if (s.on && abs(s.x - p.x) < 11 * 256 && p.y - s.y > 0 && p.y - s.y < 34 * 256) wantX = p.x + (s.x > p.x ? -9000 : 9000);
    for (const Enemy &e : game.enemies) if (e.hittable() && e.type != EnemyType::Boat && abs(e.x - p.x) < 15 * 256 && abs(e.y - p.y) < 22 * 256 && !p.loop && !(game.frame % 5)) b |= B_BUTTON;
    if (wantX > p.x + 700) b |= RIGHT_BUTTON; else if (wantX < p.x - 700) b |= LEFT_BUTTON;
    if (wantY > p.y + 700) b |= DOWN_BUTTON; else if (wantY < p.y - 700) b |= UP_BUTTON;
    if ((b & A_BUTTON) && (game.frame & 1)) b &= ~A_BUTTON;
    return b;
}

static void games(int part) {
    ticks(30 + part * 7); press(A_BUTTON); ticks(20);
    for (int i = 0; i < part % 3; i++) press(RIGHT_BUTTON);
    std::map<std::string, int> seen; std::map<std::string, uint32_t> last;
    const auto once = [&](const std::string &n, bool when) { if (part < 2 && when && seen[n] < 2 && (!last[n] || game.frame - last[n] > 300)) { last[n] = game.frame; shot("20_" + n + "_" + std::to_string(part) + std::to_string(seen[n]++)); } };
    int missions = 0, total = 0; uint32_t longest = 0, began = 0;
    for (int n = 0; n < 8; n++) {
        toPlay();
        if (n == 7) game.mission = part % 3 == 1 ? 59 : 29;                     // the last mission of EASY and MEDIUM
        const bool safe = n >= 6;                                           // the last two games can't be lost, to see it all
        began = game.frame;
        for (int i = 0; game.state != GameState::Game_Over; i++) {
            if (safe && !game.player.dying) { game.player.health = max<int16_t>(game.player.health, 8000); game.player.fuel = max<int16_t>(game.player.fuel, 6000); game.player.bullets = max<uint8_t>(game.player.bullets, 30); }
            if (safe && game.mission >= (n == 7 ? 62 : 6)) break;
            const GameState was = game.state;
            tick(game.state == GameState::Playing ? pilot() : (game.ticks > 40 && (game.frame & 1) ? A_BUTTON : 0));
            if (was != GameState::Mission_Init && game.state == GameState::Mission_Over && was != game.state) { missions++; longest = max(longest, game.frame - began); began = game.frame; }
            const Player &p = game.player;
            expect(p.fuel >= 0 && p.fuel <= Constants::Fuel_Max && p.health >= 0 && p.health <= Constants::Health_Max && p.bullets <= Constants::Bullets_Max, "gauges");
            expect(i < 260000, "a game that never ends");
            if (game.state == GameState::Playing) {
                int planes = 0, big = 0, boat = 0, dive = 0; for (const Enemy &e : game.enemies) if (e.hittable()) { planes++; big += e.type == EnemyType::Bomber; boat += e.type == EnemyType::Boat && e.y > 40 * 256; const int h = abs((int16_t)e.heading); dive += h > 5000 && h < 28000; }
                bool land = false; for (const auto &s : game.scenery) land |= s.element >= Element::Island1 && s.y > 20 && s.y < 90;
                once("Planes", planes >= 4); once("Bombers", big >= 2); once("Boat", boat); once("Turning", dive >= 2); once("Island", land && planes > 1); once("Coast", game.coasts[0].on && game.coasts[0].y > 50); once("Item", game.item.on && planes); once("Triple", p.powerUp && p.reload > 5);
                once("Blast", game.blasts[0].on && game.blasts[0].age > 8 && planes);
            }
            once("Success", game.state == GameState::Mission_Over && game.ticks == 25);
        }
        if (game.state == GameState::Game_Over) { ticks(20); once("Over_" + std::to_string(n), n == 7); }
        printf("part %d, %s, game %d%s: mission %d, score %d, %d s\n", part, cookie.level == 0 ? "easy" : cookie.level == 1 ? "medium" : "hard", n, safe ? " (kept alive)" : "", game.mission + 1, game.player.score, (game.frame - began) / 55);
        total += game.player.score;
        if (n == 7 && cookie.level < 2) expect(game.state == GameState::Game_Over, "the last mission ends the game");
        if (game.state != GameState::Game_Over) { game.setState(GameState::Title_Init); tick(); }
    }
    expect(missions > 4 && total > 50, "the pilot gets somewhere");
    printf("part %d: %d missions finished, the longest %u s\n", part, missions, longest / 55);
}

int main(int argc, char **argv) {
    framebufferGuard();
    setvbuf(stdout, nullptr, _IOLBF, 0);
    chgame.lockstep = -1;                   // the simulator build starts paused
    setup();
    const std::string what = argc > 1 ? argv[1] : "screens";
    if (what == "games") games(atoi(argv[2])); else if (what == "paths") paths(); else screens();
    printf("passed\n");
}
