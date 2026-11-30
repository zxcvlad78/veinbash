#include <raylib.h>
#include <modules/assets/components.h>
#include <modules/assets/types.h>
#include <stdint.h>
#include <stddef.h>

namespace {
    bool parse_texture(const uint8_t* bytes, size_t size, Texture2D* out_tex) {
        const char* file_type = ".png";
        if (size >= 3 && bytes[0] == 0xFF && bytes[1] == 0xD8 && bytes[2] == 0xFF) {
            file_type = ".jpg";
        } else if (size >= 4 && bytes[0] == 'R' && bytes[1] == 'I' && bytes[2] == 'F' && bytes[3] == 'F') {
            file_type = ".webp";
        }

        Image img = LoadImageFromMemory(file_type, bytes, (int)size);
        if (img.data == nullptr) {
            return false;
        }

        *out_tex = LoadTextureFromImage(img);
        UnloadImage(img);
        return out_tex->id != 0;
    }

    void unload_texture(Texture2D* tex) {
        if (tex && tex->id != 0) {
            UnloadTexture(*tex);
            tex->id = 0;
        }
    }
}

namespace vb {
namespace assets {
namespace types {


void init() {
    AssetServer::register_type<Texture, parse_texture, unload_texture>(".png");
    AssetServer::register_type<Texture, parse_texture, unload_texture>(".jpg");
    AssetServer::register_type<Texture2D, parse_texture, unload_texture>(".png");
    AssetServer::register_type<Texture2D, parse_texture, unload_texture>(".jpg");
}

} // namespace types
} // namespace assets
} // namespace vb