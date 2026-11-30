#pragma once
#include <raylib.h>
#include <flecs.h>

namespace vb {
namespace character {

struct EventDeath { flecs::entity killer; };

struct CharacterControl {
    bool up = false;
    bool down = false;
    bool left = false;
    bool right = false;
};

struct MoveSpeed {
    float x = 0.0f;
    float y = 0.0f;
};


struct Health {
    float points = 100.0f;
    float max_points = 100.0f;
};


}
}
