#include <modules/animation/components.h>
#include <modules/animation/mod.h>
#include <modules/animation/assets.h>

#include <cstring>

namespace vb {
namespace animation {

bool play(flecs::entity e, const char *id, bool reset) {
    if (!e.has<Animator>()) return false;

    Animator &a = e.get_mut<Animator>();
    const auto* as = assets::AssetServer::get<AnimationSet>(a.animation_set);
    if (!as) return false;

    if (!reset) {
        if (std::strcmp(as->clips[a.clip_idx].id, id) == 0) {
            return false;
        }
    }

    for (i32 i = 0; i < as->clip_count; i++) {
        if (std::strcmp(as->clips[i].id, id) == 0) {
            a.clip_idx = i;
            a.frame_idx = 0;
            a.timer = 0.0f;
            a.finished = false;
            e.modified<Animator>();
            return true;
        }
    }

    return false;
}

module::module(flecs::world &world) {
    world.module<module>();

    world.component<AnimationSet>();
    world.component<Animator>();

    assets();

    world.system<Animator>("Animate")
        .each([](flecs::iter &it, size_t, Animator &a) {
            if (a.finished) return;
            
            const AnimationSet *as = assets::AssetServer::get<AnimationSet>(a.animation_set); 
            
            if (!as) return;
            if (a.clip_idx < 0 || a.clip_idx >= as->clip_count) return;

            const AnimationClip &c = as->clips[a.clip_idx];
            if (!c.frames || c.frame_count <= 0) return;

            a.timer += it.delta_time();
            while (a.timer >= c.frame_time) {
                a.timer -= c.frame_time;
                a.frame_idx++;

                if (a.frame_idx >= c.frame_count) {
                    if (c.loop) {
                        a.frame_idx = 0;
                    } else {
                        a.frame_idx = c.frame_count - 1;
                        a.finished = true;
                        break;
                    }
                }
            }
        });
}

} // namespace animation
} // namespace vb
