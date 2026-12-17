#include <modules/animation/components.h>
#include <modules/animation/assets.h>
#include "simdjson.h"
#include <cstdio>
#include <cstring>
#include <cstdint>

namespace {
bool parse_animation_set(const uint8_t* bytes, size_t size, vb::animation::AnimationSet* out_set) {
    //if (!bytes || size == 0 || !out_set) return false;
    
    static simdjson::ondemand::parser parser; 
    static char* scratch_buffer = nullptr;
    static size_t scratch_capacity = 0;

    const size_t required_capacity = size + simdjson::SIMDJSON_PADDING;
    if (required_capacity > scratch_capacity) {
        delete[] scratch_buffer;
        scratch_buffer = new char[required_capacity];
        scratch_capacity = required_capacity;
    }

    std::memcpy(scratch_buffer, bytes, size);
    std::memset(scratch_buffer + size, 0, simdjson::SIMDJSON_PADDING);
    
    simdjson::padded_string_view json_view(scratch_buffer, size, required_capacity);
    simdjson::ondemand::document doc;
    if (parser.iterate(json_view).get(doc) != simdjson::SUCCESS) {
        return false;
    }

    simdjson::ondemand::object root;
    if (doc.get_object().get(root) != simdjson::SUCCESS) {
        return false;
    }

    simdjson::ondemand::array clips_arr;

    if (root["clips"].get_array().get(clips_arr) == simdjson::SUCCESS) {
        size_t clips_count = clips_arr.count_elements();
        out_set->clips = new vb::animation::AnimationClip[clips_count];
        out_set->clip_count = 0;

        for (auto clip_val : clips_arr) {
            simdjson::ondemand::object clip_obj;
            if (clip_val.get_object().get(clip_obj) != simdjson::SUCCESS) {
                return false;
            }

            std::string_view clip_id;
            if (clip_obj["id"].get_string().get(clip_id) != simdjson::SUCCESS) {
                return false;
            }

            float clip_frame_time = 0.0f;
            if (clip_obj["frame_time"].get_float().get(clip_frame_time) != simdjson::SUCCESS) {
                return false;
            }

            bool clip_loop;
            if (clip_obj["loop"].get_bool().get(clip_loop) != simdjson::SUCCESS) {
                return false;
            }

            simdjson::ondemand::array frames_array;
            if (clip_obj["frames"].get_array().get(frames_array) != simdjson::SUCCESS) {
                return false;
            }

            auto& clip = out_set->clips[out_set->clip_count];

            size_t frames_count = frames_array.count_elements();
            clip.frames = new vb::animation::AnimationFrame[frames_count];
            clip.frame_count = 0;
            int frame_idx = 0;
            for (auto frame_val : frames_array) {
                simdjson::ondemand::array rect_arr;
                if (frame_val.get_array().get(rect_arr) != simdjson::SUCCESS) {
                    return false;
                }

                auto it = rect_arr.begin();
                double rect[4];
                for (int i = 0; i < 4; ++i) {
                    if (it == rect_arr.end() || (*it).get_double().get(rect[i]) != simdjson::SUCCESS) {
                        return false;
                    }
                    ++it;
                }

                clip.loop = clip_loop;
                clip.frame_time = clip_frame_time;
                clip.frame_count++;
                clip.frames[frame_idx++] = vb::animation::AnimationFrame{Rectangle{
                    static_cast<f32>(rect[0]),
                    static_cast<f32>(rect[1]),
                    static_cast<f32>(rect[2]),
                    static_cast<f32>(rect[3])
                }};
            }

            
            const size_t max_copy = sizeof(clip.id) - 1;
            const size_t copy_len = clip_id.size() < max_copy ? clip_id.size() : max_copy;

            std::memcpy(clip.id, clip_id.data(), copy_len);
            clip.id[copy_len] = '\0';
            
            out_set->clip_count++;
        }
    }

    return true;
}

void unload_animation_set(vb::animation::AnimationSet* set) {
    
}
}

namespace vb {
namespace animation {

void assets() {
    assets::AssetServer::register_type<AnimationSet,
        parse_animation_set,
        unload_animation_set
    >(".json");
}

}
}
