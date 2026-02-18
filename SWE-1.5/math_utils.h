#ifndef MATH_UTILS_H
#define MATH_UTILS_H

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

typedef struct {
    double x, y, z;
} Vec3;

typedef struct {
    double m[3][3];
} Mat3;

typedef struct {
    double m[4][4];
} Mat4;

typedef struct {
    Vec3 vertices[3];
    double field_values[3];
} Triangle;

// Vector operations
Vec3 vec3_create(double x, double y, double z);
Vec3 vec3_add(Vec3 a, Vec3 b);
Vec3 vec3_sub(Vec3 a, Vec3 b);
Vec3 vec3_mul(Vec3 v, double s);
Vec3 vec3_div(Vec3 v, double s);
double vec3_dot(Vec3 a, Vec3 b);
Vec3 vec3_cross(Vec3 a, Vec3 b);
double vec3_length(Vec3 v);
Vec3 vec3_normalize(Vec3 v);

// Matrix operations
Mat3 mat3_identity();
Mat3 mat3_multiply(Mat3 a, Mat3 b);
Vec3 mat3_vec3_multiply(Mat3 m, Vec3 v);
Mat3 mat3_transpose(Mat3 m);
double mat3_determinant(Mat3 m);

Mat4 mat4_identity();
Mat4 mat4_multiply(Mat4 a, Mat4 b);
Vec3 mat4_vec3_multiply(Mat4 m, Vec3 v);
Mat4 mat4_transpose(Mat4 m);
double mat4_determinant(Mat4 m);

// Camera operations
Vec3 world_to_camera(Vec3 world_pos, Mat3 world_to_cam_mat);
Vec3 camera_to_screen(Vec3 cam_pos, double focal_length, double pixel_size_x, double pixel_size_y, int width, int height);

// Triangle operations
double triangle_area(Triangle tri);
int triangle_contains_point(Triangle tri, Vec3 p);
Vec3 triangle_barycentric(Triangle tri, Vec3 p);

#endif
