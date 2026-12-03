#include <modules/base/components.h>
#include <modules/assets/mod.h>
#include <modules/assets/components.h>

namespace {
void parse_args(int argc, char *argv[], char **wp) {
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

    printf("[AssetServer] mod\n");

    if (const auto* args = world.try_get<base::AppArgs>()) {
        printf("[AssetServer] args\n");
        char *wp;
        parse_args(args->argc, args->argv, &wp);
        vb::assets::AssetServer::workspace = wp;
        printf("[AssetServer] workspace: %s\n", wp); 
    }

    AssetServer::init(world);
}

}
}
