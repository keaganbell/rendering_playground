#if !defined(RENDER_H)
#define RENDER_H

typedef struct Render_State Render_State;

typedef struct {
    Vec3 position;
    Vec3 normal;
    Vec4 tangent;
    Vec3 color;
    Vec2 texcoord0;
    Vec2 texcoord1;
} Vertex;

// bytes_per_pixel = pitch/width
typedef struct {
    uint8_t *pixels;
    int width, height;
    uint32_t pitch;
} Bitmap;

typedef enum {
    Texture_Slot_State_Unloaded,
    Texture_Slot_State_Load_In_Progress,
    Texture_Slot_State_Loaded,
} Texture_Slot_State;

typedef int Texture_Slot_ID;

typedef int Texture_Upload_Work_ID;

typedef struct Texture_Upload_Work Texture_Upload_Work;
struct Texture_Upload_Work {
    Texture_Slot_ID id;
    Texture_Upload_Work_ID next;
};

typedef struct {
    char *uri;
    Texture_Slot_State state;
    SDL_GPUTexture *gpu_handle;
} Texture_Slot;

typedef struct {
    #define MAX_TEXTURE_SLOTS (1<<10ull)
    Texture_Slot slots[MAX_TEXTURE_SLOTS];
    int count;
    SDL_Mutex *mutex;
} Texture_Cache;

typedef enum {
    Render_Object_Type_None,
    Render_Object_Type_Object,
    Render_Object_Type_Decal,

    Render_Object_Type_Count,
} Render_Object_Type;

typedef int Render_Object_ID;
#define NULL_RENDER_OBJECT 0

typedef enum {
    Texture_Type_Albedo,
    Texture_Type_Normal,

    Texture_Type_Count,
} Texture_Type;

typedef struct {
    Render_Object_Type type;
    int index_count;
    int first_index;
    int vertex_offset;
    Vec3 bounds_min;
    Vec3 bounds_max;
    Quaternion orientation;
    Mat4 local_transform;
    Mat4 world_transform;

    float normal_scale;
    char *albedo_texture_uri; // SDL_malloc
    char *normal_texture_uri; // SDL_malloc
    Texture_Slot_ID albedo;
    Texture_Slot_ID normal;
} Render_Object;

typedef struct {
    Mat4 model_view;
    Mat4 projection;
} Basic_Vertex_Uniform_Buffer;

typedef struct {
    float normal_scale;
} Basic_Pixel_Uniform_Buffer;

typedef struct {
    Pack_Header header;
    Pack_Entry *entries;
    int entry_count;
    uint32_t min_mip_level;

    SDL_IOStream **streams;
    // thread_count number of streams

    #define MAX_TEXTURE_UPLOAD_WORK (1<<10)
    Texture_Upload_Work work[MAX_TEXTURE_UPLOAD_WORK];
    int work_count;
    SDL_Mutex *upload_mutex;
    SDL_Condition *upload_cv;
    Texture_Upload_Work_ID first_work;
    Texture_Upload_Work_ID last_work;
} Assets;

typedef struct {
    Arena *arena;
    Render_State *r;
    int thread_index;
} Thread_Context;

struct Render_State {
    Arena permanent_arena;
    Arena scratch_arena;

    Vec3 view_pos;
    Vec3 view_velocity;
    Basis view_basis;

    SDL_GPUDevice *device;
    SDL_GPUGraphicsPipeline *pipeline;

    SDL_GPUTexture *depth_texture; // msaa
    SDL_GPUTexture *msaa_color_texture;

    Assets assets;
    SDL_Thread **threads;
    Thread_Context *thread_ctxs;
    int thread_count;

    Texture_Cache textures;
    SDL_GPUTexture *blank_texture;
    SDL_GPUSampler *sampler;

    #define MAX_RENDER_OBJECTS (1<<16)
    Render_Object objects[MAX_RENDER_OBJECTS];
    int object_count;

    SDL_GPUBuffer *vertex_buffer;
    int vertex_count;

    SDL_GPUBuffer *index_buffer;
    int index_count;

    Basic_Vertex_Uniform_Buffer basic_vert_uniform;
    Basic_Pixel_Uniform_Buffer basic_frag_uniform;
};

static void render(Buffer *memory, SDL_Window *window);

#endif