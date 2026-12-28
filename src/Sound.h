#pragma once
#include <stdint.h>

namespace Sound {

    enum class Effect : uint8_t { Select, Gun, Enemy_Gun, Hit, Hurt, Collect, Loop, Explode, Fall, COUNT };

    void begin(bool on);
    void setOn(bool on);
    void play(Effect effect);
    void title();
    void start();
    void success();
    void failure();
    void stop();

}
