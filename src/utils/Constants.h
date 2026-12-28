#pragma once
#include <stdint.h>

// How the game plays. Places and speeds are in 1/256ths of a pixel; fuel and
// health in thousandths (the Arduboy's 14 units are 14000).
namespace Constants {

    constexpr uint8_t Frame_Rate = 50;              // a mission adds the level's increase, up to the most
    constexpr uint8_t Frame_Rate_Most = 70;
    constexpr uint8_t Frame_Rate_Inc[3] = { 2, 3, 4 };

    constexpr int16_t Play_H = 118;                 // the scoreboard is below this

    constexpr uint8_t Enemy_Count = 6;
    constexpr uint8_t Player_Bullets = 15;
    constexpr uint8_t Enemy_Bullets = 20;
    constexpr uint8_t Enemy_Bullets_Max[3] = { 10, 15, 20 };
    constexpr uint8_t Enemy_Shots = 5;              // each

    constexpr uint8_t Bullets_Max = 75;
    constexpr int16_t Health_Max = 14000;
    constexpr int16_t Fuel_Max = 14000;
    constexpr int16_t Fuel_Dec = 10;                // a frame
    constexpr int16_t Hit_Plane = 120;              // a frame
    constexpr int16_t Hit_Bullet = 250;
    constexpr int16_t Hit_Ace_Bullet = 500;
    constexpr uint8_t PowerUp_Max = 10;             // triple shots
    constexpr uint8_t Fire_Repeat = 11;             // frames between shots, A held

    constexpr int16_t Item_Delay_Min = 125, Item_Delay_Max = 300;
    constexpr uint8_t Item_Delay_Inc[3] = { 0, 10, 25 };        // later missions: items come less often ...
    constexpr int16_t Item_Dec[3] = { 0, 500, 1100 };           // ... and hold less, down to half

    constexpr int16_t Player_Speed_X = 400, Player_Speed_Y = 230;
    constexpr int16_t Bullet_Speed = 900, Enemy_Bullet_Speed = 460;
    constexpr uint8_t Loop_Frames = 54;

    constexpr uint8_t Missions_Easy = 30, Missions_Medium = 60;     // HARD never ends

    constexpr uint8_t Score_Count = 5;

}
