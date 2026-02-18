#include "camera.h"
#include <stdlib.h>

Camera* create_camera(int width, int height) {
    Camera* cam = (Camera*)malloc(sizeof(Camera));
    if (!cam) return NULL;
    
    cam->width = width;
    cam->height = height;
    cam->focal_length = 50.0e-3; // 50mm
    cam->pixel_size[0] = 5.3e-6;
    cam->pixel_size[1] = 5.3e-6;
    cam->fov_length[0] = 0.012276279441628828;
    cam->fov_length[1] = 0.01803150343436195;
    cam->image_dist = 0.4632558279859935;
    
    // Camera position
    cam->position = vec3_create(-2.231e-1, 8.794e-2, 3.976e-1);
    
    // ROI center position
    cam->roi_center = vec3_create(5.000e-3, 7.500e-3, 2.500e-3);
    
    setup_camera_matrices(cam);
    return cam;
}

void setup_camera_matrices(Camera* cam) {
    // World to camera matrix (given)
    cam->world_to_cam.m[0][0] = 8.660e-1;  cam->world_to_cam.m[0][1] = -0.000e0;   cam->world_to_cam.m[0][2] = 5.000e-1;  cam->world_to_cam.m[0][3] = 0.0;
    cam->world_to_cam.m[1][0] = 8.682e-2;  cam->world_to_cam.m[1][1] = 9.848e-1;   cam->world_to_cam.m[1][2] = -1.504e-1; cam->world_to_cam.m[1][3] = 0.0;
    cam->world_to_cam.m[2][0] = -4.924e-1; cam->world_to_cam.m[2][1] = 1.736e-1;   cam->world_to_cam.m[2][2] = 8.529e-1;  cam->world_to_cam.m[2][3] = 0.0;
    cam->world_to_cam.m[3][0] = 0.0;       cam->world_to_cam.m[3][1] = 0.0;        cam->world_to_cam.m[3][2] = 0.0;       cam->world_to_cam.m[3][3] = 1.0;
    
    // Camera to world matrix (given)
    cam->cam_to_world.m[0][0] = 8.660e-1;  cam->cam_to_world.m[0][1] = 8.682e-2;   cam->cam_to_world.m[0][2] = -4.924e-1; cam->cam_to_world.m[0][3] = 0.0;
    cam->cam_to_world.m[1][0] = 0.000e0;   cam->cam_to_world.m[1][1] = 9.848e-1;   cam->cam_to_world.m[1][2] = 1.736e-1;  cam->cam_to_world.m[1][3] = 0.0;
    cam->cam_to_world.m[2][0] = 5.000e-1;  cam->cam_to_world.m[2][1] = -1.504e-1;  cam->cam_to_world.m[2][2] = 8.529e-1;  cam->cam_to_world.m[2][3] = 0.0;
    cam->cam_to_world.m[3][0] = 0.0;       cam->cam_to_world.m[3][1] = 0.0;        cam->cam_to_world.m[3][2] = 0.0;       cam->cam_to_world.m[3][3] = 1.0;
}

Vec2 project_vertex(Camera* cam, Vec3 world_pos) {
    // Transform world position to camera space
    Vec4 world_vec4 = vec4_create(world_pos.x, world_pos.y, world_pos.z, 1.0);
    Vec4 camera_vec4 = mat4_multiply_vec4(cam->world_to_cam, world_vec4);
    
    // Check if behind camera
    if (camera_vec4.z <= 0) {
        return (Vec2){-1, -1};
    }
    
    // Perspective projection
    double x_proj = (camera_vec4.x * cam->focal_length) / camera_vec4.z;
    double y_proj = (camera_vec4.y * cam->focal_length) / camera_vec4.z;
    
    // Convert to screen coordinates
    // Adjust for ROI center and pixel size
    double x_screen = (x_proj - cam->roi_center.x) / cam->pixel_size[0];
    double y_screen = (y_proj - cam->roi_center.y) / cam->pixel_size[1];
    
    // Center on image and flip Y axis (screen coordinates)
    int screen_x = (int)(x_screen + cam->width / 2);
    int screen_y = (int)(cam->height / 2 - y_screen);
    
    return (Vec2){screen_x, screen_y};
}

int is_visible(Camera* cam, Vec3 world_pos) {
    Vec4 world_vec4 = vec4_create(world_pos.x, world_pos.y, world_pos.z, 1.0);
    Vec4 camera_vec4 = mat4_multiply_vec4(cam->world_to_cam, world_vec4);
    
    // Check if in front of camera and within reasonable distance
    return camera_vec4.z > 0.001 && camera_vec4.z < 1000.0;
}
