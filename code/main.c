#include "base.h"

#include "SDL3/SDL.h"
#pragma comment(lib, "SDL3.lib")

#include <dxgi.h>
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "dxguid.lib")

#define CGLTF_IMPLEMENTATION
#include "cgltf.h"

#include "algebra.h"
#include "assetpack.h"
#include "render.h"
#include "platform.h"

static Platform_State pf;

#include "base.c"
#include "algebra.c"
#include "render.c"

static Vec2 mouse_pos() {
    return vec2(pf.mouse_x, pf.mouse_y);
}

static bool mouse_dragging() {
    return pf.dragging;
}

static Vec2 drag_direction() {
    return pf.drag_dir;
}

static float frametime() {
    return pf.frametime;
}

static size_t query_vram() {
    return pf.vram_capacity;
}

static size_t win32_get_vram() {
    size_t bytes = 0;
    IDXGIFactory *factory = NULL;
    if (SUCCEEDED(CreateDXGIFactory(&IID_IDXGIFactory, (void**)&factory))) {
        IDXGIAdapter *adapter = NULL;
        if (SUCCEEDED(factory->lpVtbl->EnumAdapters(factory, 0, &adapter))) {
            DXGI_ADAPTER_DESC desc;
            if (SUCCEEDED(adapter->lpVtbl->GetDesc(adapter, &desc))) {
                bytes = (size_t)desc.DedicatedVideoMemory;
            }
            adapter->lpVtbl->Release(adapter);
        }
        factory->lpVtbl->Release(factory);
    }
    return bytes;
}

static void input(SDL_Window *window) {
    pf.drag_dir = vec2(0.0f, 0.0f);

    pf.current_time = SDL_GetTicks();
    pf.frametime = (pf.current_time - pf.last_time) / 1000.0f;
    pf.last_time = pf.current_time;

    char title[128];
    snprintf(title, sizeof(title), "Frametime (ms): %.1f", pf.frametime*1000.0f);
    SDL_SetWindowTitle(window, title);

    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT) {
            pf.running = false;
        }

        switch (event.type) {
            case SDL_EVENT_MOUSE_BUTTON_DOWN: {
                if (event.button.button == SDL_BUTTON_RIGHT) {
                    pf.dragging = true;
                    pf.start_x = event.button.x;
                    pf.start_y = event.button.y;
                    pf.mouse_x = pf.start_x;
                    pf.mouse_y = pf.start_y;
                }
            } break;

            case SDL_EVENT_MOUSE_MOTION: {
                pf.mouse_x = event.motion.x;
                pf.mouse_y = event.motion.y;
                if (pf.dragging) {
                    pf.mouse_x = event.motion.x;
                    pf.mouse_y = event.motion.y;
                    pf.drag_dir.x = pf.mouse_x - pf.start_x;
                    pf.drag_dir.y = pf.mouse_y - pf.start_y;
                    pf.start_x = pf.mouse_x;
                    pf.start_y = pf.mouse_y;
                }
            } break;

            case SDL_EVENT_MOUSE_BUTTON_UP: {
                pf.dragging = false;
            } break;
        }
    }
}

int main(void) {
    SDL_Init(SDL_INIT_VIDEO);

    SDL_Window *window = SDL_CreateWindow("Sponza", 1920, 1080, SDL_WINDOW_RESIZABLE);
    if (!window) abort();

    pf.vram_capacity = win32_get_vram();

    Buffer render_memory = buffer_alloc(GiB(8));
    assert(render_memory.size > 0);
    render_setup(&render_memory, window);

    pf.running = true;

    while (pf.running) {
        input(window);
        render(&render_memory, window);
    }

    exit(0);

    return 0;
}