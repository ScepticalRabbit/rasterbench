#ifndef CAMERA_H
#define CAMERA_H

#include "math3d.h"

typedef struct {
    int width;
    int height;
    double pixel_size_x;
    double pixel_size_y;
    double focal_length;
    Mat3x4 cam_to_world;
    Mat3x4 world_to_cam;
    double fov_leng_x;
    double fov_leng_y;
    double image_dist;
    Vec3 cam_pos;
    Vec3 roi_center;
} Camera;

void camera_init(Camera *cam);

// project world point into camera image plane, returning pixel coords and depth
int camera_project(const Camera *cam, Vec3 world, double *out_x, double *out_y, double *out_z);

#endif
