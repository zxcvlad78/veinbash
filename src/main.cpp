#include <flecs.h>
#include <modules/game/mod.h>
#include <modules/assets/components.h>

void parse_args(int argc, char *argv[], char **wp) {
    *wp = NULL;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--wp") == 0) {
            if (i + 1 <= argc) *wp = argv[++i];
            
        }
    }
}

int main(int argc, char *argv[]) {
    char *wp;
    if (wp) {
        printf("striiing  --  %s\n", wp);
    }
    parse_args(argc, argv, &wp);

    vb::assets::AssetServer::set_workspace(wp);

    flecs::world world;
    world.import<vb::game::module>();
    return 0;
}
