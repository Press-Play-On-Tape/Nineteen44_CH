#include "Cookie.h"
#include <CHGame.h>

Cookie cookie;

static constexpr uint32_t Magic = save::magic("N44C");
static constexpr uint8_t Version = 1;
static bool dirty = false;

void Cookie::load() {

    if (save::load(Magic, Version, *this) && this->level < 3) return;
    this->level = 0;
    this->sound = 1;
    this->clearScores();

}

void Cookie::clearScores() {

    for (uint8_t i = 0; i < Constants::Score_Count; i++) this->scores[i] = { { 'A', 'A', 'A' }, (uint16_t)(10 - i * 2) };

}

uint8_t Cookie::place(uint16_t score) {

    for (uint8_t i = 0; i < Constants::Score_Count; i++) {
        if (this->scores[i].score >= score) continue;
        for (uint8_t j = Constants::Score_Count - 1; j > i; j--) this->scores[j] = this->scores[j - 1];
        this->scores[i] = { { 'A', 'A', 'A' }, score };
        this->save();
        return i;
    }
    return 255;

}

void Cookie::save() { dirty = true; }

void Cookie::flush() {

    if (!dirty) return;
    gfx_wait();                     // no DMA while flash is written
    save::store(Magic, Version, *this);
    dirty = false;

}
