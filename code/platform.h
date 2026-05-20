#if !defined(PLATFORM_H)
#define PLATFORM_H

typedef struct {
    bool running;
    float start_x;
    float start_y;
    float mouse_x;
    float mouse_y;
    bool dragging;
    Vec2 drag_dir;

    uint64_t current_time;
    uint64_t last_time;
    float frametime;

    size_t vram_capacity;
} Platform_State;

static Vec2 mouse_pos();
static bool mouse_dragging();
static Vec2 drag_direction();
static float frametime();
static size_t query_vram();

#endif