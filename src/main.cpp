#include <flecs.h>
#include <modules/base/components.h>
#include <modules/game/mod.h>
#include <modules/game/components.h>

int main(int argc, char *argv[]) {
    flecs::world world;
    world.set<vb::base::AppArgs>({argc, argv});
    world.import<vb::game::module>();
    return 0;
}
