// The ghost car under the lamps, on the graphics card (no disc). Run with GT3R_TEST_GPU=1.
#include "render/view3d.h"
#include "scene/model.h"
#include "test_framework.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>

using namespace gt3r;

namespace {

// A square across the view at depth `z`, facing the eye, `half` metres each way.
scene::Model square(float z, float half, u32 color) {
    scene::Model model;
    scene::Mesh mesh;
    for (const auto [x, y] : {std::pair{-1.f, -1.f}, {1.f, -1.f}, {1.f, 1.f}, {-1.f, 1.f}}) {
        scene::Vertex v;
        v.pos[0] = x * half, v.pos[1] = y * half, v.pos[2] = z, v.normal[2] = 1, v.color = color;
        mesh.vertices.push_back(v);
    }
    mesh.indices = {0, 1, 2, 0, 2, 3};
    scene::Primitive p;
    p.index_count = 6, p.flags = scene::kUnlit | scene::kDoubleSided;
    mesh.primitives.push_back(p);
    model.meshes.push_back(mesh);
    return model;
}

} // namespace

// At night, when the lamps are all the light there is, the ghost is half itself and half what is behind it, evenly: not solid,
// not gone, not in stripes.
TEST(ghost_see_through_under_the_lamps) {
    const char* mode = SDL_getenv("GT3R_TEST_GPU");
    if (!mode || SDL_strcmp(mode, "1") != 0) SKIP("needs GT3R_TEST_GPU and a Vulkan or Metal device");
    const bool video = SDL_InitSubSystem(SDL_INIT_VIDEO);
    CHECK(video);
    if (!video) return;
    struct QuitVideo {
        ~QuitVideo() { SDL_QuitSubSystem(SDL_INIT_VIDEO); }
    } quit;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("Ghost test", 320, 180, SDL_WINDOW_HIDDEN | SDL_WINDOW_NOT_FOCUSABLE), SDL_DestroyWindow);
    CHECK(window);
    if (!window) return;
    for (const int msaa : {1, 2}) {
        render::GpuOptions gpu;
        gpu.msaa = msaa, gpu.vsync = false;
        const auto ctx = render::GpuContext::create(window.get(), gpu);
        CHECK(ctx && ctx->cinema_supported());
        if (!ctx || !ctx->cinema_supported()) return;
        ctx->prepare_cinema();
        const Uint64 start = SDL_GetTicks();
        while (!ctx->cinema_ready() && SDL_GetTicks() - start < 120000) SDL_Delay(5);
        CHECK(ctx->cinema_ready());
        if (!ctx->cinema_ready()) return;

        const render::GpuModel wall(*ctx, square(-8, 20, 0xFFC0C0C0u)), panel(*ctx, square(-6, 1, 0xFF0000C0u)); // light grey, red
        CHECK(wall.valid() && panel.valid());
        std::vector<render::CinemaLight> lights(1);
        lights[0].pos = {0, 0, 0}, lights[0].range = 40;
        for (float& c : lights[0].rgb) c = 20;
        render::DrawOptions options;
        options.cinema.tier3 = true, options.cinema.albedo_vertex_color = true;
        options.cinema.ssgi = options.cinema.auto_exposure = options.cinema.shadows = false;
        options.cinema.night_dim = 1; // (nothing but the lamp's light)
        options.cinema.lights = &lights;

        // The middle 40 x 40 pixels: the mean of a channel, and the most it changes from a column to the next.
        struct Look {
            float red = 0, green = 0, step = 0;
        };
        const auto look = [&](bool with_panel, bool ghost) {
            std::vector<render::DrawItem> items(with_panel ? 2 : 1);
            items[0].model = &wall;
            if (with_panel) items[1].model = &panel, items[1].cinema_class = 1;
            if (ghost) items[1].half_samples = 1, items[1].fade = 0.5f;
            render::View3D view(*ctx);
            for (int i = 0; i < 2; ++i) {
                SDL_PumpEvents();
                SDL_RenderClear(ctx->renderer2d());
                view.draw(ctx->renderer2d(), {0, 0, 320, 180}, render::Mat4::identity(), render::perspective(0.6f, 320.0f / 180, 0.1f, 1000), {0, 0, 0}, items, options);
                SDL_RenderPresent(ctx->renderer2d());
                ctx->frame_presented();
            }
            std::vector<u32> rgba;
            int w = 0, h = 0;
            CHECK(view.read_picture(rgba, w, h) && w == 320 && h == 180);
            Look l;
            if (rgba.size() != 320 * 180) return l;
            for (int y = 70; y < 110; ++y)
                for (int x = 140; x < 180; ++x) {
                    const u32 p = rgba[size_t(y * w + x)], q = rgba[size_t(y * w + x + 1)];
                    l.red += float(p & 255) / 1600, l.green += float(p >> 8 & 255) / 1600;
                    l.step = std::max(l.step, std::fabs(float(p >> 8 & 255) - float(q >> 8 & 255)));
                }
            return l;
        };
        const Look behind = look(false, false), solid = look(true, false), ghost = look(true, true);
        std::printf("  msaa %d: green behind %.1f, solid %.1f, ghost %.1f (step %.0f), its red %.1f\n", msaa, behind.green, solid.green, ghost.green, ghost.step, ghost.red);
        CHECK(behind.green > solid.green + 40);
        CHECK(ghost.green > solid.green + 15 && ghost.green < behind.green - 15);
        CHECK(ghost.red > 40);
        CHECK(ghost.step < 6);
        CHECK(SDL_WaitForGPUIdle(ctx->device()));
    }
}
