#pragma once

#include <stdint.h>
#include <stddef.h>

struct ecs_world_t;

namespace vb {
namespace assets {


struct AssetId {
    uint64_t id;
    bool is_valid() const { return id != 0; }
    bool operator==(const AssetId& o) const { return id == o.id; }
    bool operator!=(const AssetId& o) const { return id != o.id; }
};

constexpr AssetId INVALID_ASSET_ID = {0};
typedef uint16_t AssetTypeID;
constexpr AssetTypeID INVALID_ASSET_TYPE = 0xFFFF;

template <typename T, uint32_t Capacity = 1024>
struct ResourcePool {
    T data[Capacity];
    uint32_t generations[Capacity];
    uint32_t free_indices[Capacity];
    uint32_t free_count;
    bool initialized;

    void ensure_init() {
        if (initialized) return;
        free_count = Capacity;
        for (uint32_t i = 0; i < Capacity; ++i) {
            generations[i] = 1;
            free_indices[i] = (Capacity - 1) - i;
        }
        initialized = true;
    }

    bool alloc(const T& item, uint32_t* out_index, uint32_t* out_gen) {
        ensure_init();
        if (free_count == 0) return false;
        uint32_t idx = free_indices[--free_count];
        data[idx] = item;
        *out_index = idx;
        *out_gen = generations[idx];
        return true;
    }

    void free(uint32_t index) {
        if (!initialized || index >= Capacity) return;
        generations[index]++;
        free_indices[free_count++] = index;
    }

    const T* get(uint32_t index, uint32_t gen) const {
        if (!initialized || index >= Capacity || generations[index] != gen) return nullptr;
        return &data[index];
    }
};

template <typename T>
struct AssetStorage {
    static inline ResourcePool<T, 1024> pool{};
    static inline AssetTypeID type_id = INVALID_ASSET_TYPE;
};

template <typename T> using TypedParseFn  = bool (*)(const uint8_t* bytes, size_t size, T* out_asset);
template <typename T> using TypedUnloadFn = void (*)(T* asset);

namespace AssetServer::detail {
    typedef bool (*ErasedParseFn)(const uint8_t* bytes, size_t size, uint32_t* out_idx, uint32_t* out_gen);
    typedef void (*ErasedUnloadFn)(uint32_t idx);

    AssetTypeID register_type_id(ErasedParseFn parse_fn, ErasedUnloadFn unload_fn);
    void register_extension(AssetTypeID type_id, const char* ext, size_t len);
    bool get_raw_pool_info(AssetId asset, AssetTypeID expected_type, uint32_t* out_idx, uint32_t* out_gen);
}

namespace AssetServer {
    void init(ecs_world_t* world);
    void shutdown();

    AssetId load(const char* filepath);
    void unload(AssetId asset);
    bool is_loaded(AssetId asset);

    // Each argument may be a single extension or a comma-separated list, e.g.:
    //   register_type<Texture, parse, unload>(".png", ".jpg, .webp");
    // All extensions share one canonical type id for T.
    template <typename T, TypedParseFn<T> ParseFn, TypedUnloadFn<T> UnloadFn = nullptr, typename... ExtLists>
    void register_type(ExtLists... ext_lists) {
        AssetStorage<T>::pool.ensure_init();

        detail::ErasedParseFn parse_wrapper = [](const uint8_t* bytes, size_t size, uint32_t* out_idx, uint32_t* out_gen) -> bool {
            T item{};
            if (!ParseFn(bytes, size, &item)) return false;
            return AssetStorage<T>::pool.alloc(item, out_idx, out_gen);
        };

        detail::ErasedUnloadFn unload_wrapper = [](uint32_t idx) {
            if constexpr (UnloadFn != nullptr) {
                UnloadFn(&AssetStorage<T>::pool.data[idx]);
            }
            AssetStorage<T>::pool.free(idx);
        };

        if (AssetStorage<T>::type_id == INVALID_ASSET_TYPE) {
            AssetStorage<T>::type_id = detail::register_type_id(parse_wrapper, unload_wrapper);
        }

        auto register_list = [](const char* extensions) {
            if (!extensions) return;
            const char* p = extensions;
            while (*p) {
                while (*p == ' ' || *p == '\t') ++p;
                const char* start = p;
                while (*p && *p != ',') ++p;
                const char* end = p;
                while (end > start && (end[-1] == ' ' || end[-1] == '\t')) --end;
                if (end > start) {
                    detail::register_extension(AssetStorage<T>::type_id, start, static_cast<size_t>(end - start));
                }
                if (*p == ',') ++p;
            }
        };
        (register_list(ext_lists), ...);
    }

    template <typename T>
    const T* get(AssetId asset) {
        uint32_t idx = 0, gen = 0;
        if (!detail::get_raw_pool_info(asset, AssetStorage<T>::type_id, &idx, &gen)) {
            return nullptr;
        }
        return AssetStorage<T>::pool.get(idx, gen);
    }
}

}
}