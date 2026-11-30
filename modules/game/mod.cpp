#include <modules/game/mod.h>

#include <modules/animation/mod.h>
#include <modules/asset_server/mod.h>

#include <modules/base/mod.h>
#include <modules/base/components.h>

#include <modules/physics/mod.h>
#include <modules/physics/components.h>

#include <modules/character/mod.h>
#include <modules/character/components.h>

#include <modules/weapon/mod.h>
#include <modules/weapon/components.h>

#include <modules/render/mod.h>
#include <modules/scene/mod.h>


#include <raylib.h>

namespace vb {
namespace game {

constexpr float FIXED_DT = 1.0f / 60.0f;
constexpr float MAX_FRAME_DT = 0.25f;

static void init_window() {
    InitWindow(1280, 720, "veinbash");
    SetTargetFPS(144);
}

module::module(flecs::world &world) {
    world.module<module>();

    init_window();

    world.import<base::module>();
    world.import<physics::module>();
    world.import<animation::module>();
    world.import<scene::module>();
    world.import<asset_server::module>();
    world.import<character::module>();
    world.import<weapon::module>();
    world.import<render::module>();

    flecs::entity scene_entity = scene::create(world, "Scene");
    if (!scene_entity.is_alive()) {
        asset_server::fini(world);
        CloseWindow();
        return;
    }

    const asset_server::AssetTextureId player_atlas = asset_server::scene_texture(
        world, scene_entity, "textures/character.png", asset_server::ASSET_PRIORITY_CRITICAL);

    /*
    const asset_server::AssetTextureId bullet_atlas = asset_server::scene_texture(
        world, scene_entity, "textures/character.png", asset_server::ASSET_PRIORITY_CRITICAL);
    */

    static animation::AnimationFrame idle_frames[2];
    for (int i = 0; i < 2; ++i) {
        idle_frames[i] = animation::AnimationFrame{{i * 16.0f, 0.0f, 16.0f, 32.0f}};
    }

    static animation::AnimationClip clips[2] = {
        {"idle", idle_frames, 2, 1.0f, true},
        {"walk", idle_frames, 2, 10.0f, true},
    };

    flecs::entity player = scene::spawn(world, scene_entity, "Player");
    
    player.set<base::Transform2D>({{640.0f, 320.0f}, {2.0f, 2.0f}, 0.0f});
    player.set<character::CharacterControl>({});
    player.set<character::MoveSpeed>({150.0f, 150.0f});
    player.set<physics::Velocity>({{0.0f, 0.0f}, 0.0f});
    player.set<physics::WishVelocity>({{0.0f, 0.0f}, 0.0f});
    player.set<render::Sprite>({player_atlas, {0.0f, 0.0f, 16.0f, 32.0f}});
    player.set<animation::AnimationSet>({clips, 2});
    player.set<animation::Animator>({0, 0, 0.0f, false});
    player.set<physics::RectCollider>({16.0f, 32.0f});

    animation::play(world, player, "idle");

    
    auto bullet = scene::spawn(world, scene_entity, "BulletSuka")
        .set<base::Transform2D>({{0.0f, 0.0f}, {2.0f, 2.0f}, 0.0f})
        .set<physics::Velocity>({{50.0f, 50.0f}, 0.0f})
        .set<physics::RectCollider>({16.0f, 32.0f})
        .set<weapon::Damage>({5.0f})
        .set<render::Sprite>({player_atlas, {0.0f, 0.0f, 16.0f, 16.0f}});
    
    bullet.add<weapon::Projectile>();

    flecs::entity physics_pipeline = world.pipeline("Physics")
        .with(flecs::System)
        .with<vb::physics::FixedUpdate>()
        .build();

    float accumulator = 0.0f;
    while (!WindowShouldClose()) {
        const float frame_dt = GetFrameTime();

        accumulator += std::min(frame_dt, MAX_FRAME_DT);

        while (accumulator >= FIXED_DT) {
            world.run_pipeline(
                physics_pipeline,
                FIXED_DT
            );

            accumulator -= FIXED_DT;
        }

        BeginDrawing();
        ClearBackground(Color{110, 0, 0, 255});

        world.progress(frame_dt);

        EndDrawing();
    }

    scene::destroy(world, scene_entity);
    asset_server::fini(world);
    CloseWindow();
}

} // namespace game
} // namespace vb
