/*
    Core
*/
static size_t align_pow2_up(size_t size, size_t alignment) {
    return (size + alignment - 1) & ~(alignment - 1);
}

static Buffer buffer_alloc(size_t size) {
    Buffer result = {0};
    result.data = (uint8_t *)calloc(size, 1);
    if (result.data)
        result.size = size;
    return result;
}

static Buffer load_file(char *filename) {
    Buffer result = {0};
    FILE *file = fopen(filename, "rb");
    if (file) {
        fseek(file, 0, SEEK_END);
        size_t size = ftell(file);
        fseek(file, 0, SEEK_SET);
        result = buffer_alloc(size + 1);
        if (result.size > 0) {
            result.data[size] = 0;
            fread(result.data, 1, size, file);
        }
        fclose(file);
    }
    return result;
}

/*
    Arenas
*/
static Arena *arena_alloc(size_t size) {
    Arena *result = (Arena *)calloc(size + sizeof(Arena), 1);
    if (result) {
        *result = arena_init(result + 1, size);
    }
    return result;
}

static void arena_free(Arena *arena) {
    if (arena) {
        *arena = (Arena){0};
        free(arena);
    }
}

static Arena arena_init(void *base, size_t cap) {
    Arena result = {0};
    result.base = base;
    result.cap = cap;
    return result;
}

static void arena_reset(Arena *arena) {
    arena->pos = 0;
}

static size_t arena_pos(Arena *arena) {
    return arena->pos;
}

static void *arena_push(Arena *arena, size_t size, size_t align, bool clear) {
    void *result = NULL;
    if (arena) {
        size_t aligned_pos = align_pow2_up(arena->pos + size, align);
        if (aligned_pos < arena->cap) {
            result = (char *)arena->base + arena->pos;
            arena->pos = aligned_pos;
            
            if (clear) memset(result, 0, size);
        }
    }
    return result;
}

static Temp_Arena begin_temp(Arena *arena) {
    Temp_Arena result = {0};
    result.arena = arena;
    result.saved_pos = arena->pos;
    result.saved_temp_count = arena->temp_count++;
    return result;
}

static void end_temp(Temp_Arena *temp) {
    temp->arena->temp_count -= 1;
    assert(temp->saved_temp_count == temp->arena->temp_count);
    temp->arena->pos = temp->saved_pos;
    temp->arena = 0;
}

/*
    TODO: Arrays
*/
//void *array_grow(Arena *arena, uint32_t n, void *v) {
//    void *result = v;
//    Array_Header *header = array_header_cast(v);
//    if (!v) {
//        header = push_struct(arena, Array_Header);
//        // if we are allocating the header, we need to know the stride
//        result = arena_push(arena, n*header->stride, true);
//        if (result) header->capacity = n;
//    }
//    if (header->count + n > header->capacity) {
//        int new_cap = (header->count + n + header->capacity - 1)/header->capacity*header->capacity;
//        void *new_base = arena_push(arena, new_cap*header->stride, true);
//        if (new_base) {
//            memcpy(new_base, v, header->count*header->stride);
//            header->capacity = new_cap;
//            header->count += n;
//            result = new_base;
//        }
//    } else {
//        header->count += n;
//    }
//    return result;
//}

void filename_from_path(const char *path, char *out, size_t len) {
    if (!path || !*path) return;

    size_t i = strlen(path) - 1;
    const char *name = path + i;
    while (i && name[0] != '/') {
        i -= 1;
        name -= 1;
    }
    name += 1;

    size_t out_len = strlen(name);
    if (out_len < len) {
        memcpy(out, name, out_len);
        out[out_len] = 0;
    }
}

static uint64_t compute_hash_from_string(char *str) {
    uint64_t result = 0;
    if (str) {
        result = FNV_OFFSET_BASIS;
        for (const char* p = str; *p != '\0'; p++) {
            result ^= (uint64_t)(uint8_t)(*p);
            result *= FNV_PRIME;
        }
    }
    return result;
}
