#ifndef MATH_H
#define MATH_H

#include <math.h>

typedef struct {
    double x, y, z, w;
} Vec4;

typedef struct {
    double x, y, z;
} Vec3;

typedef struct {
    double x, y;
} Vec2;

typedef struct {
    double m[4][4];
} Mat4;

// Vector operations
Vec3 vec3_create(double x, double y, double z);
Vec3 vec3_add(Vec3 a, Vec3 b);
Vec3 vec3_sub(Vec3 a, Vec3 b);
Vec3 vec3_scale(Vec3 v, double s);
double vec3_dot(Vec3 a, Vec3 b);
Vec3 vec3_cross(Vec3 a, Vec3 b);
double vec3_length(Vec3 v);
Vec3 vec3_normalize(Vec3 v);

// Vec4 operations
Vec4 vec4_create(double x, double y, double z, double w);
Vec4 vec4_add(Vec4 a, Vec4 b);
Vec4 vec4_scale(Vec4 v, double s);

// Matrix operations
Mat4 mat4_identity();
Mat4 mat4_multiply(Mat4 a, Mat4 b);
Vec4 mat4_multiply_vec4(Mat4 m, Vec4 v);

// Camera transformation
Vec3 world_to_camera(Vec3 world_pos, Mat4 world_to_cam);
Vec2 project_to_screen(Vec3 camera_pos, double focal_length, int width, int height);

#endif
