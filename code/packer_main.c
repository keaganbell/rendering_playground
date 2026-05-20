#include "base.h"

#include <SDL3/SDL.h>
#pragma comment(lib, "sdl3.lib")

#define NOB_IMPLEMENTATION
#include "nob.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include "algebra.h"
#include "assetpack.h"
#include "render.h"

#include "base.c"
#include "algebra.c"

#define TEXTURE_ROOT_DIR "..\\data\\textures"

typedef int File_Queue_Node_ID;

typedef enum {
    File_Queue_Node_Type_None,
    File_Queue_Node_Type_Texture,

    File_Queue_Node_Type_Count,
} File_Queue_Node_Type;

typedef struct File_Queue_Node File_Queue_Node;
struct File_Queue_Node {
    File_Queue_Node_Type type;
    char *path;
    uint64_t hash;
    File_Queue_Node_ID next;
};

typedef struct {
    #define MAX_FILE_QUEUE_NODES (1<<10)
    File_Queue_Node nodes[MAX_FILE_QUEUE_NODES];
    int node_count;

    File_Queue_Node_ID first;
    File_Queue_Node_ID last;
} File_Queue;

typedef struct {
    uint64_t hash;
    void *data;
    uint32_t size;
    uint16_t width;
    uint16_t height;
    uint8_t mip_level;
    bool occupied;
} Write_Command;

typedef int Write_Command_ID;

typedef struct {
    #define MAX_WRITE_COMMANDS (1<<10)
    Write_Command buffer[MAX_WRITE_COMMANDS];
    int command_count;
} Write_Commands;

typedef struct {
    Arena *arena;
    File_Queue files;
    SDL_Mutex *files_mutex;

    Arena **arenas;
    SDL_Thread **threads;
    int thread_count;

    Write_Commands commands;
    SDL_Mutex *write_cmd_mutex;
    SDL_Condition *write_cmd_cv;
    SDL_Thread *write_thread;
    bool done_writing_commands;
} Context;

static Context ctx = {0};

File_Queue_Node_ID file_queue_push(File_Queue *queue, File_Queue_Node_Type type) {
    File_Queue_Node_ID result = 0;

    if (queue) {
        for (int node_idx = 1; node_idx < MAX_FILE_QUEUE_NODES; node_idx += 1) {

            if (queue->nodes[node_idx].type == File_Queue_Node_Type_None) {
                result = node_idx;
                queue->nodes[result].type = type;
                queue->nodes[result].next = 0;

                if (!queue->last) {
                    queue->last = result;
                } else {
                    queue->nodes[queue->last].next = result;
                    queue->last = result;
                }

                if (!queue->first) {
                    queue->first = result;
                }
                
                queue->node_count += 1;
                break;
            }
        }
    }

    return result;
}

File_Queue_Node_ID file_queue_dequeue(File_Queue *queue) {
    File_Queue_Node_ID result = 0;
    if (queue && queue->first) {
        result = queue->first;
        queue->first = queue->nodes[result].next;
    }
    return result;
}

bool nob_walk_dir_function(Nob_Walk_Entry entry) {
    
    if (entry.type == NOB_FILE_REGULAR) {
        size_t temp_mark = nob_temp_save();
        char *filename = nob_temp_file_name(entry.path);
        char *file_ext = nob_temp_file_ext(entry.path);

        if (strcmp(file_ext, ".png") == 0) {
            File_Queue_Node_ID file_id = file_queue_push(&ctx.files, File_Queue_Node_Type_Texture);
            if (file_id) {
                File_Queue_Node *file = &ctx.files.nodes[file_id];
                file->path = malloc(strlen(entry.path) + 1);
                strcpy(file->path, entry.path);
                file->hash = compute_hash_from_string(filename);
            }
        }
        nob_temp_rewind(temp_mark);
    }
    return true;
}

static Write_Command_ID write_cmd_alloc(Write_Commands *commands) {
    Write_Command_ID result = 0;
    for (int cmd_idx = 1; cmd_idx < MAX_WRITE_COMMANDS; cmd_idx += 1) {
        if (!commands->buffer[cmd_idx].occupied) {
            result = cmd_idx;
            commands->buffer[cmd_idx] = (Write_Command) {
                .occupied = true,
            };
            break;
        }
    }
    return result;
}

static Write_Command_ID get_next_cmd(Write_Commands *commands) {
    Write_Command_ID result = 0;
    for (int cmd_idx = 1; cmd_idx < MAX_WRITE_COMMANDS; cmd_idx += 1) {
        if (commands->buffer[cmd_idx].occupied) {
            result = cmd_idx;
            break;
        }
    }
    return result;
}

static void write_bitmap(Bitmap bmp, uint64_t hash, uint8_t mip_level, size_t thread_idx) {
    SDL_LockMutex(ctx.write_cmd_mutex);
    Write_Command_ID cmd_id = write_cmd_alloc(&ctx.commands);
    if (cmd_id) {
        Write_Command *cmd = &ctx.commands.buffer[cmd_id];
        cmd->hash = hash;
        cmd->data = bmp.pixels;
        cmd->width = bmp.width;
        cmd->height = bmp.height;
        cmd->size = (uint32_t)bmp.pitch*bmp.height;
        cmd->mip_level = mip_level;
        SDL_SignalCondition(ctx.write_cmd_cv);
    } else {
        printf("ERROR (Thread %zu): failed to allocate write command.\n", thread_idx);
    }
    SDL_UnlockMutex(ctx.write_cmd_mutex);
}

static Bitmap make_mipmap(Arena *arena, Bitmap src) {
    Bitmap result = {0};
    result.width = (src.width + 1) >> 1;
    result.height = (src.height + 1) >> 1;
    result.pitch = result.width*4;
    result.pixels = push_array(arena, uint8_t, result.pitch*result.height);

    for (int dy = 0; dy < src.height; dy += 1) {
        for (int dx = 0; dx < src.width; dx += 1) {

            int sx0 = dx*2;
            int sy0 = dy*2;
            int sx1 = (sx0 + 1 < src.width) ? sx0 + 1 : sx0;
            int sy1 = (sy0 + 1 < src.height) ? sy0 + 1 : sy0;

            const uint8_t *p00 = &src.pixels[(sy0*src.width + sx0) * 4];
            const uint8_t *p10 = &src.pixels[(sy0*src.width + sx1) * 4];
            const uint8_t *p01 = &src.pixels[(sy1*src.width + sx0) * 4];
            const uint8_t *p11 = &src.pixels[(sy1*src.width + sx1) * 4];

            uint8_t *dst_pixel = &result.pixels[(dy * result.width + dx) * 4];

            dst_pixel[0] = (uint8_t)(((int)p00[0] + p10[0] + p01[0] + p11[0]) / 4);
            dst_pixel[1] = (uint8_t)(((int)p00[1] + p10[1] + p01[1] + p11[1]) / 4);
            dst_pixel[2] = (uint8_t)(((int)p00[2] + p10[2] + p01[2] + p11[2]) / 4);
            dst_pixel[3] = (uint8_t)(((int)p00[3] + p10[3] + p01[3] + p11[3]) / 4);
        }
    }

    return result;
}

int SDLCALL thread_entry_point(void *data) {
    HANDLE thread_handle = GetCurrentThread();
    ULONG64 start_cycles = 0;
    ULONG64 end_cycles = 0;
    QueryThreadCycleTime(thread_handle, &start_cycles);

    size_t thread_idx = (size_t)data;
    Arena *arena = ctx.arenas[thread_idx];
    for (;;) {
        File_Queue_Node_ID file_id = 0;
        SDL_LockMutex(ctx.files_mutex);
        file_id = file_queue_dequeue(&ctx.files);
        if (!file_id) {
            SDL_UnlockMutex(ctx.files_mutex);
            break;
        }
        char path[512];
        strcpy(path, ctx.files.nodes[file_id].path);
        uint64_t hash = ctx.files.nodes[file_id].hash;
        SDL_UnlockMutex(ctx.files_mutex);

        printf("Thread %zu: processing %s\n", thread_idx, path);
        int x, y, n;
        uint8_t *data = stbi_load(path, &x, &y, &n, 4);

        if (data) {
            size_t image_size = x*y*4;
            assert(image_size < UINT32_MAX);

            uint8_t *pixels = push_array(arena, uint8_t, image_size);
            assert(pixels);

            memcpy(pixels, data, image_size);
            stbi_image_free(data);

            Bitmap source_bmp = {
                .pixels = pixels,
                .width = x, .height = y,
                .pitch = x*4,
            };

            write_bitmap(source_bmp, hash, 0, thread_idx);

            Bitmap mip1_bmp = make_mipmap(arena, source_bmp);
            write_bitmap(mip1_bmp, hash, 1, thread_idx);

            Bitmap mip2_bmp = make_mipmap(arena, mip1_bmp);
            write_bitmap(mip2_bmp, hash, 2, thread_idx);
        } else {
            printf("Error (Thread %zu): failed to load image.\n", thread_idx);
        }
    }

    QueryThreadCycleTime(thread_handle, &end_cycles);
    printf("Thread %zu executed %zu cycles of work and used %zu bytes of memory.\n", thread_idx, end_cycles - start_cycles, arena->pos);

    return 0;
}

int SDLCALL write_thread_entry_point(void *data) {
    HANDLE thread_handle = GetCurrentThread();
    ULONG64 start_cycles = 0;
    ULONG64 end_cycles = 0;
    QueryThreadCycleTime(thread_handle, &start_cycles);

    Pack_Header header = {0};
    header.magic = PACK_MAGIC_NUMBER;
    header.version = 1;

    size_t offset = 0;

    Arena *arena = arena_alloc(GiB(1));

    SDL_IOStream *stream = SDL_IOFromFile("textures.blob", "wb");
    assert(stream);

    for (;;) {
        Write_Command_ID cmd_id = 0;
        SDL_LockMutex(ctx.write_cmd_mutex);
        while (!cmd_id) {
            cmd_id = get_next_cmd(&ctx.commands);
            if (!cmd_id) {
                if (ctx.done_writing_commands) break;
                SDL_WaitCondition(ctx.write_cmd_cv, ctx.write_cmd_mutex);
            }
        }
        Write_Command cmd;
        if (cmd_id) {
            memcpy(&cmd, &ctx.commands.buffer[cmd_id], sizeof(Write_Command));
            ctx.commands.buffer[cmd_id].occupied = false;
        }
        SDL_UnlockMutex(ctx.write_cmd_mutex);

        if (cmd_id) {
            assert(SDL_WriteIO(stream, cmd.data, cmd.size) == cmd.size);

            header.count += 1;

            Pack_Entry *entry = push_struct(arena, Pack_Entry);
            assert(entry);
            entry->hash = cmd.hash;
            entry->width = cmd.width;
            entry->height = cmd.height;
            entry->size = cmd.size;
            entry->offset = offset;
            entry->mip_level = cmd.mip_level;

            offset += cmd.size;
        } else {
            break;
        }
    }

    assert(SDL_CloseIO(stream));

    FILE *pack_file = fopen("textures.pack", "wb");
    assert(pack_file);

    size_t header_write_count = fwrite(&header, sizeof(Pack_Header), 1, pack_file);
    assert(header_write_count == 1);

    size_t entries_write_count = fwrite(arena->base, sizeof(Pack_Entry), header.count, pack_file);
    assert(entries_write_count == header.count);

    fclose(pack_file);

    QueryThreadCycleTime(thread_handle, &end_cycles);
    printf("Write Thread did %zu cycles of work.\n", end_cycles - start_cycles);
    return 0;
}

int main(void) {

    ctx.arena = arena_alloc(GiB(2));
    nob_walk_dir(TEXTURE_ROOT_DIR, nob_walk_dir_function);

    ctx.files_mutex = SDL_CreateMutex();

    ctx.write_cmd_mutex = SDL_CreateMutex();
    ctx.write_cmd_cv = SDL_CreateCondition();

    ctx.thread_count = SDL_GetNumLogicalCPUCores() - 1;
    ctx.threads = push_array(ctx.arena, SDL_Thread *, ctx.thread_count);
    ctx.arenas = push_array(ctx.arena, Arena *, ctx.thread_count);
    printf("Launching %d threads.\n", ctx.thread_count);
    for (size_t i = 0; i < ctx.thread_count; i += 1) {
        ctx.arenas[i] = arena_alloc(GiB(3));
        ctx.threads[i] = SDL_CreateThread(thread_entry_point, 0, (void *)i);
    }

    ctx.write_thread = SDL_CreateThread(write_thread_entry_point, 0, (void *)0);

    for (int i = 0; i < ctx.thread_count; i += 1) {
        SDL_WaitThread(ctx.threads[i], NULL);
    }

    SDL_LockMutex(ctx.write_cmd_mutex);
    ctx.done_writing_commands = true;
    SDL_SignalCondition(ctx.write_cmd_cv);
    SDL_UnlockMutex(ctx.write_cmd_mutex);

    SDL_WaitThread(ctx.write_thread, NULL);

    return 0;
}