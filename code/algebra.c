
float lerp(float a, float t, float b) {
    return a + (b - a)*t;
}

/////////////////// vec2 ///////////////////////
float dot2(Vec2 a, Vec2 b) {
    return a.x*b.x + a.y*b.y;
}
float length2(Vec2 a) {
    return sqrtf(dot2(a, a));
}
Vec2 norm2(Vec2 a) {
    float len = length2(a);
    if (len > 1e-8f) {
        return scale2(a, 1.0f/len);
    }
    return vec2(0.0f, 0.0f);
}
Vec2 add2(Vec2 a, Vec2 b) {
    return vec2(a.x + b.x, a.y + b.y);
}
Vec2 sub2(Vec2 a, Vec2 b) {
    return vec2(a.x - b.x, a.y - b.y);
}
Vec2 neg2(Vec2 a) {
    return vec2(-a.x, -a.y);
}
Vec2 scale2(Vec2 a, float c) {
    return vec2(a.x*c, a.y*c);
}
Vec2 vec2itof(Vec2i a) {
    return vec2((float)a.x, (float)a.y);
}
Vec2i vec2ftoi(Vec2 a) {
    return vec2i((int32_t)a.x, (int32_t)a.y);
}

/////////////////// vec3 ///////////////////////
float dot3(Vec3 a, Vec3 b) {
    return a.x*b.x + a.y*b.y + a.z*b.z;
}
float length3(Vec3 a) {
    return sqrtf(dot3(a, a));
}
Vec3 cross(Vec3 a, Vec3 b) {
    Vec3 v = {0};
    v.x = a.y*b.z - a.z*b.y;
    v.y = a.z*b.x - a.x*b.z;
    v.z = a.x*b.y - a.y*b.x;
    return v;
}
Vec3 norm3(Vec3 a) {
    float len = length3(a);
    if (len > 1e-8f) {
        return scale3(a, 1.0f/len);
    }
    return vec3(0.0f, 0.0f, 0.0f);
}
Vec3 add3(Vec3 a, Vec3 b) {
    return vec3(a.x + b.x, a.y + b.y, a.z + b.z);
}
Vec3 sub3(Vec3 a, Vec3 b) {
    return vec3(a.x - b.x, a.y - b.y, a.z - b.z);
}
Vec3 neg3(Vec3 a) {
    return vec3(-a.x, -a.y, -a.z);
}
Vec3 scale3(Vec3 a, float c) {
    return vec3(a.x*c, a.y*c, a.z*c);
}

////////////////// vec4 //////////////////////


//////////////  quaternions  /////////////////
Quaternion quat_conjugate(Quaternion q) {
    Quaternion result = {0};
    result.a =  q.a;
    result.b = -q.b;
    result.c = -q.c;
    result.d = -q.d;
    return result;
}
Quaternion quat_inverse(Quaternion q, bool *exists) {
    Quaternion result = {0};
    *exists = false;
    float denom = q.a*q.a + q.b*q.b + q.c*q.c + q.d*q.d;
    if (denom > 1e-8f) {
        *exists = true;
        float recip = 1.0f/denom;
        result.a = q.a*recip;
        result.b = -q.b*recip;
        result.c = -q.c*recip;
        result.d = -q.d*recip;
    }
    return result;
}

Quaternion quat_mul_quat(Quaternion q, Quaternion p) {
    Quaternion result = {0};
    result.a = q.a*p.a - q.b*p.b - q.c*p.c - q.d*p.d;
    result.b = q.a*p.b + q.b*p.a + q.c*p.d - q.d*p.c;
    result.c = q.a*p.c - q.b*p.d + q.c*p.a + q.d*p.b;
    result.d = q.a*p.d + q.b*p.c - q.c*p.b + q.d*p.a;
    return result;
}

Quaternion quat_normalize(Quaternion q) {
    float len_sq = q.a*q.a + q.b*q.b + q.c*q.c + q.d*q.d;
    if (len_sq <= 0.0f) {
        return QUAT_IDENTITY;
    }
    float inv_len = 1.0f/sqrtf(len_sq);
    return (Quaternion){
        .a = q.a*inv_len,
        .b = q.b*inv_len,
        .c = q.c*inv_len,
        .d = q.d*inv_len,
    };
}

Vec3 rotate(Quaternion q, Vec3 p) {
    Quaternion v = { .v = p };
    bool exists;
    Quaternion qi = quat_inverse(q, &exists);
    if (exists) {
        Quaternion vqi = quat_mul_quat(v, qi);
        Quaternion result = quat_mul_quat(q, vqi);
        return result.v;
    }
    return p;
}

/////////////////  Mat4  /////////////////////
Mat4 mat4_mul_mat4(Mat4 *a, Mat4 *b) {
    Mat4 result = {0};
    for (uint32_t col = 0; col < 4; ++col) {
        for (uint32_t row = 0; row < 4; ++row) {
            result.v[col*4 + row] =
                a->v[0*4 + row] * b->v[col*4 + 0] +
                a->v[1*4 + row] * b->v[col*4 + 1] +
                a->v[2*4 + row] * b->v[col*4 + 2] +
                a->v[3*4 + row] * b->v[col*4 + 3];
        }
    }
    return result;
}

Vec4 mat4_mul_vec4(Mat4 *a, Vec4 b) {
    Vec4 result = {0};
    for (uint32_t j = 0; j < 4; ++j) {
        for (uint32_t i = 0; i < 4; ++i) {
            result.v[j] += a->v[j*4 + i]*b.v[i];
        }
    }
    return result;
}

Mat4 basis_transform(Basis basis) {
    return (Mat4) {
        basis.x.x, basis.y.x, basis.z.x, 0.0f,
        basis.x.y, basis.y.y, basis.z.y, 0.0f,
        basis.x.z, basis.y.z, basis.z.z, 0.0f,
            0.0f,   0.0f,   0.0f,   1.0f
    };
}

Mat4 translate(Vec3 p) {
    return (Mat4) {
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        -p.x, -p.y, -p.z, 1.0f,
    };
}
