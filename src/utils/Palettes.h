// Made by scripts/make_art.py from scripts/palette.py: do not edit.

#pragma once
#include <stdint.h>

namespace Palettes {
    static const uint16_t Game[16] = { 0x001, 0xFFF, 0x137, 0x25A, 0x48C, 0xBDE, 0x142, 0x374, 0x7A5, 0xEC8, 0x445, 0x889, 0xCCD, 0xD22, 0xFA2, 0xF0F };
    static const uint16_t Splash[16] = { 0x000, 0xFFF, 0x00F, 0x29F, 0xF04, 0xF91, 0xFF1, 0x174, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0x000, 0xF0F };
}

namespace Colour {
    constexpr uint8_t Black = 0;
    constexpr uint8_t White = 1;
    constexpr uint8_t DeepSea = 2;
    constexpr uint8_t Sea = 3;
    constexpr uint8_t Shallows = 4;
    constexpr uint8_t Foam = 5;
    constexpr uint8_t Forest = 6;
    constexpr uint8_t Green = 7;
    constexpr uint8_t Leaf = 8;
    constexpr uint8_t Sand = 9;
    constexpr uint8_t Gunmetal = 10;
    constexpr uint8_t Steel = 11;
    constexpr uint8_t Silver = 12;
    constexpr uint8_t Red = 13;
    constexpr uint8_t Gold = 14;
    constexpr uint8_t Clear = 15;
}
