#include "camera.h"

void camera_init(Camera *cam) {
    cam->width = 400;
    cam->height = 250;
    cam->pixel_size_x = 5.3e-6;
    cam->pixel_size_y = 5.3e-6;
    cam->focal_length = 50.0e-3;

    // cam to world 3x3 rotation and translation (in last column)
    Mat3x4 c2w = { .m = {
        { 8.660e-1, 8.682e-2, -4.924e-1, 0.0 },
        { 0.0,       9.848e-1,  1.736e-1, 0.0 },
        { 5.000e-1, -1.504e-1,  8.529e-1, 0.0 }
    }};
    Mat3x4 w2c = { .m = {
        { 8.660e-1, -0.0,       5.000e-1, 0.0 },
        { 8.682e-2,  9.848e-1, -1.504e-1, 0.0 },
        {-4.924e-1,  1.736e-1,  8.529e-1, 0.0 }
    }};
    cam->cam_to_world = c2w;
    cam->world_to_cam = w2c;

    cam->fov_leng_x = 0.012276279441628828;
    cam->fov_leng_y = 0.01803150343436195;
    cam->image_dist = 0.4632558279859935;

    cam->cam_pos = vec3(-2.231e-1, 8.794e-2, 3.976e-1);
    cam->roi_center = vec3(5.0e-3, 7.5e-3, 2.5e-3);
}

int camera_project(const Camera *cam, Vec3 world, double *out_x, double *out_y, double *out_z) {
    Vec3 cam_space = mat3x4_mul_point(&cam->world_to_cam, world);
    if (cam_space.z <= 0.0) return 0;

    double x_n = cam_space.x * (cam->image_dist / cam_space.z);
    double y_n = cam_space.y * (cam->image_dist / cam_space.z);

    double half_w = cam->fov_leng_x * 0.5;
    double half_h = cam->fov_leng_y * 0.5;

    double u = (x_n / half_w) * 0.5 + 0.5;
    double v = (y_n / half_h) * 0.5 + 0.5;

    double px = u * cam->width;
    double py = (1.0 - v) * cam->height;

    if (px < 0.0 || px >= cam->width || py < 0.0 || py >= cam->height) return 0;

    *out_x = px;
    *out_y = py;
    *out_z = cam_space.z;
    return 1;
}
