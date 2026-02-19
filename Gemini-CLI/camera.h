#ifndef CAMERA_H
#define CAMERA_H

#include "maths.h"

typedef struct {
    Mat3 world_to_cam_rot;
    Vec3 cam_pos;
    double focal_length;
    double pixel_size_x;
    double pixel_size_y;
    int width;
    int height;
} Camera;

void camera_init(Camera* cam);
// Project a world point to pixel coordinates. Returns 1 if in front of camera, 0 otherwise.
int camera_project(const Camera* cam, Vec3 world_p, double* px, double* py, double* pz);

#endif
