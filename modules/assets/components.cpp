#include <modules/assets/components.h>
#include <flecs.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <atomic>
#include <new>

#ifdef _WIN32
    #define WIN32_LEAN_AND_MEAN
    #include <windows.h>
    typedef HANDLE ThreadHandle;
    typedef DWORD (WINAPI *ThreadFn)(void*);
    static inline ThreadHandle create_bg_thread(ThreadFn fn, void* arg) {
        return CreateThread(nullptr, 0, fn, arg, 0, nullptr);
    }
    static inline void join_bg_thread(ThreadHandle h) {
        WaitForSingleObject(h, INFINITE);
        CloseHandle(h);
    }
    static inline void sleep_ms(uint32_t ms) { Sleep(ms); }
    static inline double get_time_sec() {
        static LARGE_INTEGER freq{};
        if (freq.QuadPart == 0) QueryPerformanceFrequency(&freq);
        LARGE_INTEGER counter{};
        QueryPerformanceCounter(&counter);
        return (double)counter.QuadPart / (double)freq.QuadPart;
    }
#else
    #include <pthread.h>
    #include <unistd.h>
    #include <time.h>
    typedef pthread_t ThreadHandle;
    typedef void* (*ThreadFn)(void*);
    static inline ThreadHandle create_bg_thread(ThreadFn fn, void* arg) {
        ThreadHandle h;
        pthread_create(&h, nullptr, fn, arg);
        return h;
    }
    static inline void join_bg_thread(ThreadHandle h) { pthread_join(h, nullptr); }
    static inline void sleep_ms(uint32_t ms) { usleep(ms * 1000); }
    static inline double get_time_sec() {
        struct timespec ts;
        clock_gettime(CLOCK_MONOTONIC, &ts);
        return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
    }
#endif

namespace vb {
namespace assets {

template <typename T, uint32_t Capacity>
struct SpscQueue {
    static_assert((Capacity & (Capacity - 1)) == 0, "Capacity must be power of 2");
    T buffer[Capacity];
    std::atomic<uint32_t> head{0};
    std::atomic<uint32_t> tail{0};

    bool push(const T& item) {
        uint32_t h = head.load(std::memory_order_relaxed);
        uint32_t next_h = (h + 1) & (Capacity - 1);
        if (next_h == tail.load(std::memory_order_acquire)) return false;
        buffer[h] = item;
        head.store(next_h, std::memory_order_release);
        return true;
    }

    bool pop(T* out_item) {
        uint32_t t = tail.load(std::memory_order_relaxed);
        if (t == head.load(std::memory_order_acquire)) return false;
        *out_item = buffer[t];
        tail.store((t + 1) & (Capacity - 1), std::memory_order_release);
        return true;
    }
};

namespace {

    enum class AssetState : uint8_t {
        Queued,
        InFlight,
        Loaded,
        Failed
    };

    struct AssetPath {
        char path[256];
    };

    struct AssetMeta {
        AssetTypeID type_id;
        AssetState state;
        uint32_t pool_index;
        uint32_t generation;
    };

    struct IoRequest {
        uint64_t entity_id;
        char path[256];
    };

    struct IoResult {
        uint64_t entity_id;
        uint8_t* data;
        size_t size;
        bool success;
    };

    struct AssetHandler {
        AssetServer::detail::ErasedParseFn parse_fn;
        AssetServer::detail::ErasedUnloadFn unload_fn;
    };

    struct ExtensionRecord {
        char extension[16];
        AssetTypeID type_id;
    };

    constexpr uint16_t MAX_ASSET_TYPES = 256;

    struct AssetServerContext {
        flecs::world world;
        AssetHandler handlers[MAX_ASSET_TYPES];
        uint16_t handler_count;

        ExtensionRecord extensions[256];
        uint16_t extension_count;

        char workspace[256];

        SpscQueue<IoRequest, 512> request_queue;
        SpscQueue<IoResult, 512>  result_queue;
        std::atomic<bool> running{false};
        ThreadHandle io_thread{};
    };

    AssetServerContext* g_ctx = nullptr;

    #ifdef _WIN32
    DWORD WINAPI io_worker_loop(void* param) {
    #else
    void* io_worker_loop(void* param) {
    #endif
        AssetServerContext* ctx = (AssetServerContext*)param;
        IoRequest req;

        while (ctx->running.load(std::memory_order_acquire)) {
            if (ctx->request_queue.pop(&req)) {
                IoResult res{};
                res.entity_id = req.entity_id;
                res.success = false;

                FILE* f = fopen(req.path, "rb");
                if (f) {
                    fseek(f, 0, SEEK_END);
                    long fsize = ftell(f);
                    fseek(f, 0, SEEK_SET);

                    if (fsize > 0) {
                        res.data = (uint8_t*)malloc((size_t)fsize);
                        if (res.data) {
                            res.size = fread(res.data, 1, (size_t)fsize, f);
                            res.success = (res.size == (size_t)fsize);
                            if (!res.success) {
                                free(res.data);
                                res.data = nullptr;
                            }
                        }
                    }
                    fclose(f);
                }

                while (!ctx->result_queue.push(res) && ctx->running.load(std::memory_order_acquire)) {
                    sleep_ms(1);
                }
            } else {
                sleep_ms(1);
            }
        }
        return 0;
    }

} 

namespace AssetServer::detail {

    AssetTypeID register_type_id(ErasedParseFn parse_fn, ErasedUnloadFn unload_fn) {
        if (!g_ctx || g_ctx->handler_count >= MAX_ASSET_TYPES) return INVALID_ASSET_TYPE;

        AssetTypeID id = g_ctx->handler_count++;
        AssetHandler& h = g_ctx->handlers[id];
        h.parse_fn = parse_fn;
        h.unload_fn = unload_fn;
        return id;
    }

    void register_extension(AssetTypeID type_id, const char* ext, size_t len) {
        if (!g_ctx || type_id == INVALID_ASSET_TYPE || len == 0 || len >= 16) return;
        if (g_ctx->extension_count >= 256) return;

        ExtensionRecord& e = g_ctx->extensions[g_ctx->extension_count++];
        memcpy(e.extension, ext, len);
        e.extension[len] = '\0';
        e.type_id = type_id;
    }

    bool get_raw_pool_info(AssetId asset, AssetTypeID expected_type, uint32_t* out_idx, uint32_t* out_gen) {
        if (!g_ctx || !asset.is_valid() || expected_type == INVALID_ASSET_TYPE) return false;

        const AssetMeta* meta = (const AssetMeta*)ecs_get_id(
            g_ctx->world, asset.id, flecs::_::type<AssetMeta>::id(g_ctx->world)
        );

        if (!meta || meta->state != AssetState::Loaded || meta->type_id != expected_type) {
            return false;
        }

        *out_idx = meta->pool_index;
        *out_gen = meta->generation;
        return true;
    }

} 

namespace AssetServer {

    void init(::ecs_world_t* c_world) {
        if (!c_world || g_ctx) return;

        g_ctx = (AssetServerContext*)calloc(1, sizeof(AssetServerContext));
        new (&g_ctx->world) flecs::world(c_world);

        flecs::world& world = g_ctx->world;

        world.component<AssetPath>();
        world.component<AssetMeta>();

        g_ctx->running.store(true, std::memory_order_release);
        g_ctx->io_thread = create_bg_thread(io_worker_loop, g_ctx);

        world.system<const AssetPath, AssetMeta>("AssetRetryDispatchSystem")
            .kind(flecs::PreUpdate)
            .each([](flecs::entity e, const AssetPath& path, AssetMeta& meta) {
                if (meta.state != AssetState::Queued) return;

                IoRequest req{};
                req.entity_id = e.id();
                memcpy(req.path, path.path, sizeof(req.path));

                if (g_ctx->request_queue.push(req)) {
                    meta.state = AssetState::InFlight;
                }
            });

        world.system("AssetCommitSystem")
            .kind(flecs::PreUpdate)
            .run([](flecs::iter&) {
                const double start_time = get_time_sec();
                const double frame_budget_sec = 0.002;

                ecs_entity_t meta_comp_id = flecs::_::type<AssetMeta>::id(g_ctx->world);
                IoResult res;

                while ((get_time_sec() - start_time) < frame_budget_sec && g_ctx->result_queue.pop(&res)) {
                    if (!ecs_is_alive(g_ctx->world, res.entity_id)) {
                        if (res.data) free(res.data);
                        continue;
                    }

                    AssetMeta* meta = (AssetMeta*)ecs_get_mut_id(g_ctx->world, res.entity_id, meta_comp_id);
                    if (!meta) {
                        if (res.data) free(res.data);
                        continue;
                    }

                    if (!res.success || meta->type_id >= g_ctx->handler_count) {
                        meta->state = AssetState::Failed;
                        free(res.data);
                        res.data = nullptr;
                        continue;
                    }

                    const AssetHandler& handler = g_ctx->handlers[meta->type_id];
                    uint32_t pool_idx = 0, gen = 0;

                    if (handler.parse_fn(res.data, res.size, &pool_idx, &gen)) {
                        meta->pool_index = pool_idx;
                        meta->generation = gen;
                        meta->state = AssetState::Loaded;
                    } else {
                        meta->state = AssetState::Failed;
                    }

                    free(res.data);
                }
            });

        world.observer<const AssetMeta>("AssetCleanupObserver")
            .event(flecs::OnRemove)
            .each([](flecs::entity, const AssetMeta& meta) {
                if (meta.state == AssetState::Loaded && meta.type_id < g_ctx->handler_count) {
                    if (g_ctx->handlers[meta.type_id].unload_fn) {
                        g_ctx->handlers[meta.type_id].unload_fn(meta.pool_index);
                    }
                }
            });
    }

    void shutdown() {
        if (!g_ctx) return;

        g_ctx->running.store(false, std::memory_order_release);
        join_bg_thread(g_ctx->io_thread);

        IoResult res;
        while (g_ctx->result_queue.pop(&res)) {
            if (res.data) free(res.data);
        }

        g_ctx->world.~world();
        free(g_ctx);
        g_ctx = nullptr;
    }

    void set_workspace(const char* workspace) {
        if (!g_ctx) return;

        g_ctx->workspace[0] = '\0';
        if (!workspace) return;

        strncpy(g_ctx->workspace, workspace, sizeof(g_ctx->workspace) - 1);
        g_ctx->workspace[sizeof(g_ctx->workspace) - 1] = '\0';
    }

    AssetId load(const char* filepath) {
        if (!g_ctx || !filepath) return INVALID_ASSET_ID;

        char full_path[256];
        if (g_ctx->workspace[0]) {
            const int written = snprintf(full_path, sizeof(full_path), "%s%s", g_ctx->workspace, filepath);
            if (written < 0 || written >= static_cast<int>(sizeof(full_path))) return INVALID_ASSET_ID;
        } else {
            strncpy(full_path, filepath, sizeof(full_path) - 1);
            full_path[sizeof(full_path) - 1] = '\0';
        }

        flecs::entity existing = g_ctx->world.lookup(full_path);
        if (existing.is_valid()) return {existing.id()};

        const char* dot = strrchr(full_path, '.');
        if (!dot) return INVALID_ASSET_ID;

        AssetTypeID type_id = INVALID_ASSET_TYPE;
        for (uint16_t i = 0; i < g_ctx->extension_count; ++i) {
            if (strcmp(dot, g_ctx->extensions[i].extension) == 0) {
                type_id = g_ctx->extensions[i].type_id;
                break;
            }
        }
        if (type_id == INVALID_ASSET_TYPE) return INVALID_ASSET_ID;

        flecs::entity e = g_ctx->world.entity(full_path);

        AssetPath p{};
        strncpy(p.path, full_path, sizeof(p.path) - 1);
        p.path[sizeof(p.path) - 1] = '\0';

        IoRequest req{};
        req.entity_id = e.id();
        memcpy(req.path, p.path, sizeof(req.path));

        AssetState initial_state = g_ctx->request_queue.push(req)
            ? AssetState::InFlight
            : AssetState::Queued;

        e.set<AssetPath>(p);
        e.set<AssetMeta>({type_id, initial_state, 0, 0});

        return {e.id()};
    }

    void unload(AssetId asset) {
        if (!g_ctx || !asset.is_valid()) return;
        flecs::entity e(g_ctx->world, asset.id);
        if (e.is_alive()) e.destruct();
    }

    bool is_loaded(AssetId asset) {
        if (!g_ctx || !asset.is_valid()) return false;
        const AssetMeta* meta = (const AssetMeta*)ecs_get_id(
            g_ctx->world, asset.id, flecs::_::type<AssetMeta>::id(g_ctx->world)
        );
        return meta && meta->state == AssetState::Loaded;
    }

}

}
}
