#include <modules/base/components.h>
#include <modules/weapon/mod.h>
#include <modules/weapon/components.h>
#include <modules/physics/components.h>
#include <modules/character/components.h>

namespace vb {
namespace weapon {

module::module(flecs::world &world) {
    world.module<module>();
    
    world.component<Weapon>();
    world.component<Damage>();
    world.component<Projectile>();


    flecs::entity bullet_prefab = world.prefab("bullet_suka")
        .set<Damage>(7.8f)
        .set<base::Transform2D>(base::Transform2D())
        ;
    
    world.observer<const physics::RectCollider>()
        .with<Damage>()
        .event<physics::CollisionEvent>()
        .each([](flecs::iter& it, size_t i, const physics::RectCollider&){
            printf("damage!!\n");
            const auto* event = it.param<physics::CollisionEvent>();
            if (!event) return;
            
            printf("damage1!!\n");
            const auto& dmg = it.entity(i).get<Damage>();

            if (auto* health = event->entity.try_get_mut<character::Health>()) {
                health->points -= dmg.value;
                printf("damage2!!\n");
            }

        });
    world.observer<const physics::RectCollider>()
        .with<Projectile>()
        .event<physics::CollisionEvent>()
        .each([](flecs::entity e, const physics::RectCollider&) {
            e.destruct();
        });
        
}

} // namespace weapon
} // namespace vb
