#ifndef CAMERA_H
#define CAMERA_H

#include "math.h"

typedef struct {
    Mat4 world_to_cam;
    Mat4 cam_to_world;
    int width, height;
    double focal_length;
    double pixel_size[2];
    double fov_length[2];
    double image_dist;
    Vec3 position;
    Vec3 roi_center;
} Camera;

// Camera creation and setup
Camera* create_camera(int width, int height);
void setup_camera_matrices(Camera* cam);

// Projection
Vec2 project_vertex(Camera* cam, Vec3 world_pos);
int is_visible(Camera* cam, Vec3 world_pos);

#endif
