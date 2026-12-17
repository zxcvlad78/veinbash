#include "modules/assets/components.h"
#include <modules/render/mod.h>
#include <modules/render/assets.h>
#include <modules/animation/components.h>
#include <modules/assets/mod.h>
#include <modules/base/components.h>
#include <modules/physics/components.h>

#include <raylib.h>

namespace vb {
namespace render {

void assets();

module::module(flecs::world &world) {
    world.module<module>();

    world.component<Sprite>();
    assets();


    world.system<Sprite, animation::Animator>("SpriteAnimation")
        .each([](Sprite &sprite, animation::Animator &anim) {
            auto *set = assets::AssetServer::get<animation::AnimationSet>(anim.animation_set);
            if (!set) return;

            const i32 clip_index = anim.clip_idx;
            if (clip_index < 0 || clip_index >= set->clip_count) return;

            const animation::AnimationClip &clip = set->clips[clip_index];
            if (!clip.frames || clip.frame_count <= 0 || anim.frame_idx < 0 || anim.frame_idx >= clip.frame_count) {
                return;
            }

            sprite.rect = clip.frames[anim.frame_idx].rect;
        });

    world.system<const base::Transform2D, const Sprite>("DrawSprite")
        .kind(flecs::PostUpdate)
        .each([](flecs::iter &it, size_t, const base::Transform2D &t, const Sprite &s) {
            const auto* texture = assets::AssetServer::get<Texture>(s.texture);
            if (!texture) return;

            Rectangle dest{
                t.translation.x,
                t.translation.y,
                s.rect.width * t.scale.x,
                s.rect.height * t.scale.y
            };
            Vector2 origin{0.0f, 0.0f};
            DrawTexturePro(*texture, s.rect, dest, origin, t.rotation, WHITE);
        });

    
    // world.system<const base::Transform2D, const physics::RectCollider>("DrawDebug")
    //     .kind(flecs::PostUpdate)
    //     .each([](flecs::iter &it, size_t, const base::Transform2D &t, const physics::RectCollider &rc) {
    //         DrawRectangleRec({
    //             t.translation.x,
    //             t.translation.y,
    //             rc.size.x * t.scale.x,
    //             rc.size.y * t.scale.y},
    //             {0, 255, 0, 127}
    //         );
    //     });
}

} // namespace render
} // namespace vb
