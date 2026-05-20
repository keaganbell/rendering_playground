#if !defined(BASE_H)
#define BASE_H

#define _CRT_SECURE_NO_WARNINGS

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <stdarg.h>

/*
    Platform
*/
#if defined(_WIN32)
#else
#error NYI
#endif

/*
    Compiler
*/
#if defined(_MSC_VER)
#else
#error NYI
#endif

/*
    Core
*/
#if !defined(arrcount)
#define arrcount(a) (sizeof(a)/sizeof(a[0]))
#endif

#if !defined(offsetof)
#define offsetof(t, m) (&(((t *)NULL)->m))
#endif

#if !defined(alignof)
#define alignof(t) offsetof(struct {char _; t member;}, member)
#endif

#define kiB(x) (1024ull*(x))
#define MiB(x) (1024ull*kiB(x))
#define GiB(x) (1024ull*MiB(x))

union _Alignment_Dummy {
    void *ptr;
    long long ll;
    long double ld;
};
#define DEFAULT_ALIGNMENT align_of(_Alignment_Dummy)

static size_t align_pow2_up(size_t size, size_t alignment);

typedef struct {
    uint8_t *data;
    size_t size;
} Buffer;

static Buffer buffer_alloc(size_t size);

static Buffer load_file(char *filename);

/*
    Arenas
*/
typedef struct {
    void *base;
    size_t pos, cap;
    int temp_count;
} Arena;

static Arena *arena_alloc(size_t size);
static void arena_free(Arena *arena);
static Arena arena_init(void *base, size_t cap);

static void arena_reset(Arena *arena);

static size_t arena_pos(Arena *arena);

static void *arena_push(Arena *arena, size_t size, size_t align, bool clear);
#define push_size(a, size) arena_push(a, size, DEFAULT_ALIGNMENT, false)
#define push_struct(a, t) (t *)arena_push(a, sizeof(t), alignof(t), true)
#define push_array(a, t, c) (t *)arena_push(a, (c)*sizeof(t), alignof(t), false)

typedef struct {
    Arena *arena;
    size_t saved_pos;
    int saved_temp_count;
} Temp_Arena;
static Temp_Arena begin_temp(Arena *arena);
static void end_temp(Temp_Arena *arena);

/*
    TODO: Arrays
*/
//#define _ARRAY_HEADER_ { size_t stride; uint32_t count; uint32_t capacity; }
//typedef struct _ARRAY_HEADER_ Array_Header;
//
//#define array_header_cast(v) ((Array_Header *)(v) - 1)
//#define array_count(v) array_header_cast(v)->count
//#define array_capacity(v) array_header_cast(v)->capacity
//
//static void *array_grow(Arena *arena, uint32_t n, void *v);
//
//#define array_init(arena, v, n) \
//    do { \
//        Array_Header *header = push_struct(arena, Array_Header); \
//        assert(header); \
//        header->capacity = n; \
//        header->count = 0; \
//        header->stride = sizeof(*(*(v))); \
//        *(v) = arena_push(arena, header->stride*n, true); \
//    } while(0)
//
//#define array_append(arena, v, item) \
//    do { \
//        Array_Header *header = array_header_cast(v); \
//        uint32_t count = header->count; \
//        (v) = array_grow((arena), 1, (v)); \
//        assert(array_count(v) <= array_capacity(v)); \
//        memcpy((v) + count, &(item), sizeof(item)); \
//    } while(0)


/*
    TODO: Strings
*/
typedef struct {
    char *value;
    size_t length;
} String_Span;

#define strspan(lit) (String_Span) { .value = lit, .length = strlen(lit) }

void filename_from_path(const char *path, char *out, size_t len);

// computes a hash value using constants derived to avoid collisions.
// returns 0 if the input string pointer is NULL.
static uint64_t compute_hash_from_string(char *str);
#define FNV_OFFSET_BASIS 0xcbf29ce484222325ULL
#define FNV_PRIME 0x100000001b3ULL

#endif