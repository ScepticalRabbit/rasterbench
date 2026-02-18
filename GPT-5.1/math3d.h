#ifndef MATH3D_H
#define MATH3D_H

#include <math.h>

typedef struct { double x, y, z; } Vec3;
typedef struct { double x, y, z, w; } Vec4;

typedef struct { double m[3][3]; } Mat3;
typedef struct { double m[3][4]; } Mat3x4;

static inline Vec3 vec3(double x, double y, double z) { Vec3 v = {x,y,z}; return v; }
static inline Vec4 vec4(double x, double y, double z, double w) { Vec4 v = {x,y,z,w}; return v; }

static inline Vec3 vec3_add(Vec3 a, Vec3 b) { return vec3(a.x+b.x,a.y+b.y,a.z+b.z); }
static inline Vec3 vec3_sub(Vec3 a, Vec3 b) { return vec3(a.x-b.x,a.y-b.y,a.z-b.z); }
static inline Vec3 vec3_scale(Vec3 a, double s) { return vec3(a.x*s,a.y*s,a.z*s); }
static inline double vec3_dot(Vec3 a, Vec3 b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
static inline Vec3 vec3_cross(Vec3 a, Vec3 b) {
    return vec3(
        a.y*b.z - a.z*b.y,
        a.z*b.x - a.x*b.z,
        a.x*b.y - a.y*b.x
    );
}
static inline double vec3_len(Vec3 a) { return sqrt(vec3_dot(a,a)); }
static inline Vec3 vec3_norm(Vec3 a) {
    double l = vec3_len(a);
    return l > 0.0 ? vec3_scale(a, 1.0/l) : a;
}

static inline Vec3 mat3_mul_vec3(const Mat3 *m, Vec3 v) {
    Vec3 r;
    r.x = m->m[0][0]*v.x + m->m[0][1]*v.y + m->m[0][2]*v.z;
    r.y = m->m[1][0]*v.x + m->m[1][1]*v.y + m->m[1][2]*v.z;
    r.z = m->m[2][0]*v.x + m->m[2][1]*v.y + m->m[2][2]*v.z;
    return r;
}

static inline Vec3 mat3x4_mul_point(const Mat3x4 *m, Vec3 p) {
    Vec3 r;
    r.x = m->m[0][0]*p.x + m->m[0][1]*p.y + m->m[0][2]*p.z + m->m[0][3];
    r.y = m->m[1][0]*p.x + m->m[1][1]*p.y + m->m[1][2]*p.z + m->m[1][3];
    r.z = m->m[2][0]*p.x + m->m[2][1]*p.y + m->m[2][2]*p.z + m->m[2][3];
    return r;
}

#endif
