#pragma once

#include <flecs.h>

namespace vb {
namespace weapon {

struct Projectile {};

struct Damage {
    f32 value;
};

struct Weapon {
    flecs::entity projectile_prefab;
};

}
}
