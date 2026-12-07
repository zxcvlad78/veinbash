#include <modules/base/components.h>
#include <modules/assets/mod.h>
#include <modules/assets/components.h>

namespace {
void parse_args(int argc, char *argv[], const char **wp) {
#if defined(DEFAULT_WP_DIR)
    *wp = DEFAULT_WP_DIR;
#else
    *wp = "data/";
#endif

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--wp") == 0) {
            if (i + 1 < argc) *wp = argv[++i];
            
        }
    }
}
}

namespace vb {
namespace assets {

module::module(flecs::world &world) {
    world.module<module>();

    if (const auto* args = world.try_get<base::AppArgs>()) {
        const char *wp = nullptr;
        parse_args(args->argc, args->argv, &wp);
        vb::assets::AssetServer::workspace = wp;
    }

    AssetServer::init(world);
}

}
}
