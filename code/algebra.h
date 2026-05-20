#if !defined(ALGEBRA_H)
#define ALGEBRA_H

#ifndef PI
#define PI 3.14159265358979323846
#endif
#define DEG_TO_RAD 0.01745329251994329577
#define radians(x) (float)((x)*DEG_TO_RAD)

#if !defined(CLAMP)
#define CLAMP(val, lo, hi) ((val) < (lo) ? (lo) : (val) > (hi) ? (hi) : (val))
#endif

#if !defined(MIN)
#define MIN(x, y) (x) > (y) ? (y) : (x)
#endif

#if !defined(MAX)
#define MAX(x, y) (x) > (y) ? (x) : (y)
#endif

typedef union {
    struct {
        float x, y;
    };
    float v[2];
} Vec2;
typedef union {
    struct {
        int32_t x, y;
    };
    int32_t v[2];
} Vec2i;
#define vec2(x, y) (Vec2){x, y}
#define vec2i(x, y) (Vec2i){x, y}
float dot2(Vec2 a, Vec2 b);
float length2(Vec2 a);
Vec2 norm2(Vec2 a);
Vec2 add2(Vec2 a, Vec2 b);
Vec2 sub2(Vec2 a, Vec2 b);
Vec2 neg2(Vec2 a);
Vec2 scale2(Vec2 a, float c);
Vec2 vec2itof(Vec2i a);
Vec2i vec2ftoi(Vec2 a);

typedef union {
    struct {
        float x, y, z;
    };
    float v[3];
} Vec3;
#define vec3(x, y, z) (Vec3){x, y, z}
float dot3(Vec3 a, Vec3 b);
float length3(Vec3 a);
Vec3 cross(Vec3 a, Vec3 b);
Vec3 norm3(Vec3 a);
Vec3 add3(Vec3 a, Vec3 b);
Vec3 sub3(Vec3 a, Vec3 b);
Vec3 neg3(Vec3 a);
Vec3 scale3(Vec3 a, float c);

typedef union {
    struct {
        float x, y, z, w;
    };
    float v[4];
} Vec4;
#define vec4(x, y, z, w) (Vec3){x, y, z, w}

// a + ib + jc + kd
typedef union {
    struct {
        float a, b, c, d;
    };
    struct {
        float r;
        Vec3 v;
    };
} Quaternion;
#define quat(theta, n) (Quaternion){ \
    .a = cosf((theta)*0.5f),         \
    .b = (n).x*sinf((theta)*0.5f),   \
    .c = (n).y*sinf((theta)*0.5f),   \
    .d = (n).z*sinf((theta)*0.5f),   \
}
#define QUAT_IDENTITY (Quaternion){ .a = 1.0f, };
Quaternion quat_inverse(Quaternion q, bool *exists);
Quaternion quat_mul_quat(Quaternion q, Quaternion p);
Quaternion quat_normalize(Quaternion q);
Vec3 rotate(Quaternion q, Vec3 p);

typedef union {
    float v[16];
} Mat4;
#define MAT4_IDENTITY (Mat4){.v = 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f}
Mat4 mat4_mul_mat4(Mat4 *a, Mat4 *b);
Vec4 mat4_mul_vec4(Mat4 *a, Vec4 b);

typedef struct {
    Vec3 x, y, z;
} Basis;
Mat4 basis_transform(Basis basis);
Mat4 translate(Vec3 p);

#endif