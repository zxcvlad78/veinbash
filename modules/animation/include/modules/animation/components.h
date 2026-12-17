#pragma once

#include <flecs.h>
#include <raylib.h>
#include <modules/assets/components.h>

namespace vb {
namespace animation {

struct AnimationFrame {
    Rectangle rect{};
};

struct AnimationClip {
    static constexpr size_t MAX_ID_LEN = 32;
    AnimationFrame *frames = nullptr;
    char id[MAX_ID_LEN];
    i32 frame_count = 0;
    f32 frame_time = 0.0f;
    bool loop = false;
};

struct AnimationSet {
    AnimationClip *clips = nullptr;
    i32 clip_count = 0;
};

struct Animator {
    i32 clip_idx = 0;
    i32 frame_idx = 0;
    f32 timer = 0.0f;
    assets::AssetId animation_set = assets::INVALID_ASSET_ID;
    bool finished = false;
};

bool play(flecs::world &world, flecs::entity e, const char *id);

}
}