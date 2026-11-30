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

    flecs::entity bullet_prefab = world.prefab("bullet_suka")
        .set<Damage>(7.8f)
        .set<base::Transform2D>(base::Transform2D())
        ;
    
    world.observer<Damage>()
        .event<physics::CollisionEvent>()
        .each([](flecs::entity self, Damage& dmg, physics::CollisionEvent& event) {
            if (auto* health = event.entity.try_get_mut<character::Health>()) {
                health->points -= dmg.value;
            }

        });
        
}

} // namespace weapon
} // namespace vb
