#pragma once
#include <stdint.h>

// The Arduboy game's missions and formations, with curved paths in place of its
// straight-line sequences. Only Play.cpp includes this.

enum class EnemyType : uint8_t { Fighter, Ace, Bomber, Boat };      // Ace: the Arduboy's hollow-winged Fighter2

namespace Missions {

    // ------------------------------------------------------------------------
    //  Paths. A plane always flies the way it points, and a leg turns it a
    //  little each frame, so every corner is an arc.
    //
    //  Angles: 65536 is a full turn; 0 is down the screen; more is to the right.
    //  After its last leg a plane flies straight on, off the screen.

    struct Leg  { uint8_t frames; int16_t turn; };                  // turn: each frame
    struct Path { uint16_t heading; int16_t speed; uint8_t legs; const Leg *leg; };

    constexpr int16_t deg(int32_t d)                    { return (int16_t)(d * 65536 / 360); }
    constexpr int16_t over(int32_t d, int32_t frames)   { return (int16_t)(d * 65536 / 360 / frames); }

    static const Leg weave[] = { { 20, over(14, 20) }, { 40, over(-28, 40) }, { 40, over(28, 40) }, { 40, over(-28, 40) }, { 20, over(14, 20) } };
    static const Leg swing[] = { { 26, 0 }, { 58, over(100, 58) }, { 60, over(-14, 60) } };
    static const Leg dive[]  = { { 74, over(-62, 74) }, { 70, over(48, 70) } };
    static const Leg sweep[] = { { 110, over(56, 110) } };
    static const Leg loop[]  = { { 34, 0 }, { 120, over(360, 120) }, { 30, 0 } };

    enum : uint8_t { Weave, Swing, Dive, Sweep, Loop, Heavy, Sail };
    static const Path paths[] = {
        { 0,                 290, 5, weave },       // 0  down the screen, easing from side to side
        { 0,                 290, 3, swing },       // 1  down, then a wide turn off to the side
        { (uint16_t)deg(74), 300, 2, dive },        // 2  in from the side, down, and away
        { (uint16_t)deg(60), 300, 1, sweep },       // 3  across the top in a shallow bow
        { 0,                 300, 3, loop },        // 4  all the way round, and on
        { 0,                 235, 0, nullptr },     // 5  bombers
        { 0,                 190, 0, nullptr },     // 6  boats
    };

    // ------------------------------------------------------------------------
    //  Formations: the count, then for each: type, path, how far on (x) and
    //  across (y) it starts, delay in frames, from behind?, mirrored?, hits.
    //  x and y are in the Arduboy's pixels: Enemy::launch() turns them round.

    constexpr int8_t F = (int8_t)EnemyType::Fighter, A = (int8_t)EnemyType::Ace, M = (int8_t)EnemyType::Bomber, B = (int8_t)EnemyType::Boat;

    static const int8_t f00[] = { 2,  F,Weave,0,5,0,0,0,1,       F,Weave,0,0,24,0,0,1 };
    static const int8_t f01[] = { 5,  A,Weave,0,-26,36,0,0,2,    F,Weave,0,-16,18,0,0,1,  F,Weave,0,-7,0,0,0,1,    F,Weave,0,2,18,0,0,1,   A,Weave,0,12,36,0,0,2 };       // a V
    static const int8_t f02[] = { 5,  F,Swing,0,5,0,0,1,1,       F,Swing,0,-20,20,0,0,1,  A,Weave,0,-26,50,0,0,2,  A,Weave,0,-8,50,0,0,2,  A,Weave,0,12,50,0,0,2 };       // two cross, three behind
    static const int8_t f03[] = { 4,  F,Weave,0,-15,0,0,0,1,     F,Weave,0,3,0,0,0,1,     A,Weave,0,-16,18,0,0,2,  A,Weave,0,4,18,0,0,2 };
    static const int8_t f04[] = { 4,  F,Weave,0,-25,0,0,0,1,     F,Weave,0,-7,0,0,0,1,    F,Weave,0,11,0,0,0,1,    M,Heavy,0,-11,22,0,0,1 };                              // a bomber behind three
    static const int8_t f05[] = { 4,  F,Weave,0,-16,18,0,0,1,    F,Weave,0,-7,0,0,0,1,    F,Weave,0,2,18,0,0,1,    B,Sail,0,0,48,0,0,5 };                                 // a boat behind three
    static const int8_t f06[] = { 5,  F,Swing,0,5,0,0,0,1,       F,Swing,0,5,20,0,0,1,    F,Swing,0,-20,0,0,1,1,   F,Swing,0,-20,20,0,1,1, F,Weave,0,-7,40,0,0,1 };       // pairs peel off
    static const int8_t f07[] = { 5,  F,Dive,-16,-48,0,0,0,1,    F,Dive,-16,-48,40,0,0,1, A,Weave,0,-8,68,0,0,2,   F,Dive,-16,32,20,0,1,1, F,Dive,-16,32,60,0,1,1 };      // from both sides
    static const int8_t f08[] = { 6,  F,Sweep,-42,-48,0,0,0,1,   F,Sweep,-26,-32,0,0,0,1, A,Weave,0,-23,20,0,0,2,  A,Weave,0,-8,36,0,0,2,  A,Weave,0,8,52,0,0,2,    A,Weave,0,-8,64,0,0,2 };
    static const int8_t f09[] = { 6,  F,Weave,0,-16,18,0,0,1,    F,Weave,0,-7,0,0,0,1,    F,Weave,0,2,18,0,0,1,    M,Heavy,0,-28,64,0,0,2, M,Heavy,0,-11,44,0,0,2,  M,Heavy,0,6,64,0,0,2 };
    static const int8_t f10[] = { 5,  B,Sail,0,0,4,0,0,5,        B,Sail,0,-12,90,0,0,5,   F,Dive,-16,-48,0,0,0,1,  F,Dive,-16,-48,35,0,0,1, F,Dive,-16,-48,70,0,0,1 };    // two boats
    static const int8_t f11[] = { 5,  F,Dive,-16,-48,0,0,0,1,    F,Dive,-16,-48,40,0,0,1, A,Weave,0,-8,68,0,0,2,   F,Dive,0,32,0,1,1,1,    F,Dive,0,32,40,1,1,1 };        // and from behind
    static const int8_t f13[] = { 6,  F,Dive,-16,-48,0,0,0,1,    F,Dive,-16,-48,16,0,0,1, A,Weave,0,-17,36,0,0,2,  A,Weave,0,3,36,0,0,2,   F,Dive,-16,32,74,0,1,1,  F,Dive,-16,32,90,0,1,1 };
    static const int8_t f14[] = { 5,  F,Loop,0,-24,0,0,0,1,      F,Loop,0,8,0,0,1,1,      F,Loop,0,-24,18,0,0,1,   F,Loop,0,8,18,0,1,1,    A,Weave,0,-8,60,0,0,2 };       // new: looping pairs

    // On the Arduboy 12 was the same as 11.
    static const int8_t * const formations[] = { f00, f01, f02, f03, f04, f05, f06, f07, f08, f09, f10, f11, f11, f13, f14 };

    // ------------------------------------------------------------------------
    //  Missions: 14 formations each. S keeps new islands away, for a boat.

    constexpr uint8_t S = 0x10, Per_Mission = 14, Count = 5;
    static const uint8_t missions[Count][Per_Mission] = {
        { 0, 1, 2, 3, S|4, S|5, 6, 7, 8, S|9, S|10, 11, 12, 13 },
        { 14, 7, 8, 9, 13, 0, 1, 2, S|3, S|10, 11, 12, S|4, S|5 },
        { 0, 2, 4, 6, S|8, S|10, S|5, 12, 1, 3, 7, 9, 11, 13 },
        { 2, 1, S|7, S|10, 4, S|12, S|5, 0, 8, 9, 13, 3, 11, 6 },
        { 2, S|1, S|10, 7, 4, 12, 0, 8, 9, 13, 3, S|11, S|5, 6 },
    };

}
