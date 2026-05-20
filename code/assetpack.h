#if !defined(ASSETPACK_H)
#define ASSETPACK_H

#define MAGIC(a, b, c, d) ((a) << 24 | (b) << 16 | (c) << 8 | (d))
#define PACK_MAGIC_NUMBER MAGIC('T', 'U', 'N', 'G')

#pragma pack(push, 1)
typedef struct {
    uint32_t magic;
    uint32_t version;
    uint32_t count;
} Pack_Header;

typedef struct {
    uint64_t hash;
    uint64_t offset;
    uint32_t size;
    uint16_t width;
    uint16_t height;
    uint8_t mip_level;
} Pack_Entry;
#pragma pack(pop)

#endif