#pragma once
#include <stdint.h>
#include "Constants.h"

struct ScoreLine { char name[3]; uint16_t score; };

// What is remembered: a save:: record in flash. save() only marks it changed; flush() writes it.
struct Cookie {

    uint8_t level;                  // 0 - 2
    uint8_t sound;                  // 1: on
    ScoreLine scores[Constants::Score_Count];

    void load();
    void save();
    void flush();
    void clearScores();
    uint8_t place(uint16_t score);  // makes room for it and returns its line, or 255

};

extern Cookie cookie;
