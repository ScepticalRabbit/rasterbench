#ifndef MATHS_H
#define MATHS_H

#include <math.h>
#include <stdio.h>

typedef struct {
    double x, y, z;
} Vec3;

typedef struct {
    double m[3][3];
} Mat3;

typedef struct {
    double m[4][4];
} Mat4;

Vec3 vec3_add(Vec3 a, Vec3 b);
Vec3 vec3_sub(Vec3 a, Vec3 b);
Vec3 vec3_scale(Vec3 v, double s);
double vec3_dot(Vec3 a, Vec3 b);
Vec3 vec3_cross(Vec3 a, Vec3 b);
double vec3_length(Vec3 v);
Vec3 vec3_normalize(Vec3 v);

Mat3 mat3_identity();
Vec3 mat3_mul_vec3(Mat3 m, Vec3 v);

double min_double(double a, double b);
double max_double(double a, double b);
double clamp(double v, double min, double max);

#endif
