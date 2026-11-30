#include <modules/assets/mod.h>
#include <modules/assets/components.h>
#include <modules/assets/types.h>

#include <cstdio>

namespace vb {
namespace assets {

module::module(flecs::world &world) {
    world.module<module>();
    AssetServer::init(world);
    types::init();
}

}
}
