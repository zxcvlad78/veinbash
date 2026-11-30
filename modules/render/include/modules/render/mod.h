#pragma once

#include <flecs.h>
#include <raylib.h>
#include <modules/assets/components.h>

namespace vb {
namespace render {

struct Sprite {
    assets::AssetId texture = assets::INVALID_ASSET_ID;
    Rectangle rect{0.0f, 0.0f, 0.0f, 0.0f};
};

struct module {
    module(flecs::world &world);
};

} // namespace render
} // namespace vb
