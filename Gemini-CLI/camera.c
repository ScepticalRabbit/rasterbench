#include "camera.h"

void camera_init(Camera* cam) {
    // Rotation matrix (World to Camera)
    cam->world_to_cam_rot.m[0][0] = 8.660e-1;
    cam->world_to_cam_rot.m[0][1] = -0.000e0;
    cam->world_to_cam_rot.m[0][2] = 5.000e-1;
    
    cam->world_to_cam_rot.m[1][0] = 8.682e-2;
    cam->world_to_cam_rot.m[1][1] = 9.848e-1;
    cam->world_to_cam_rot.m[1][2] = -1.504e-1;
    
    cam->world_to_cam_rot.m[2][0] = -4.924e-1;
    cam->world_to_cam_rot.m[2][1] = 1.736e-1;
    cam->world_to_cam_rot.m[2][2] = 8.529e-1;
    
    // Camera position
    cam->cam_pos.x = -2.231e-1;
    cam->cam_pos.y = 8.794e-2;
    cam->cam_pos.z = 3.976e-1;
    
    cam->focal_length = 50.0e-3;
    cam->pixel_size_x = 5.3e-6;
    cam->pixel_size_y = 5.3e-6;
    cam->width = 250;
    cam->height = 400;
}

int camera_project(const Camera* cam, Vec3 world_p, double* px, double* py, double* pz) {
    // 1. World to Camera Space
    Vec3 rel_p = vec3_sub(world_p, cam->cam_pos);
    Vec3 cam_p = mat3_mul_vec3(cam->world_to_cam_rot, rel_p);
    
    // In our rotation matrix, the camera looks toward negative Z
    double depth = -cam_p.z;
    *pz = depth;
    
    if (depth <= 0) return 0; // Behind camera
    
    // 2. Projection (Pinhole)
    double x_img = cam_p.x * (cam->focal_length / depth);
    double y_img = cam_p.y * (cam->focal_length / depth);
    
    // Center at width/2, height/2
    *px = x_img / cam->pixel_size_x + (double)cam->width / 2.0;
    *py = (double)cam->height / 2.0 - y_img / cam->pixel_size_y;
    
    return 1;
}
