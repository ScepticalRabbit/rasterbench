#ifndef CAMERA_H
#define CAMERA_H

#include "math_utils.h"

typedef struct {
    int width, height;
    double pixel_size_x, pixel_size_y;
    double focal_length;
    Mat3 world_to_camera;
    Mat3 camera_to_world;
    Vec3 position;
    Vec3 roi_center;
    double fov_length_x, fov_length_y;
    double image_dist;
} Camera;

Camera* create_camera(int width, int height, double pixel_size_x, double pixel_size_y, 
                     double focal_length, Mat3 world_to_camera, Mat3 camera_to_world,
                     Vec3 position, Vec3 roi_center, double fov_length_x, double fov_length_y,
                     double image_dist);
void free_camera(Camera* camera);
Vec3 project_point(Camera* camera, Vec3 world_point);
int is_point_visible(Camera* camera, Vec3 screen_point);

#endif
