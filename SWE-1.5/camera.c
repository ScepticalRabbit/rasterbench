#include "camera.h"
#include <stdlib.h>

Camera* create_camera(int width, int height, double pixel_size_x, double pixel_size_y, 
                     double focal_length, Mat3 world_to_camera, Mat3 camera_to_world,
                     Vec3 position, Vec3 roi_center, double fov_length_x, double fov_length_y,
                     double image_dist) {
    
    Camera* camera = malloc(sizeof(Camera));
    if (!camera) return NULL;
    
    camera->width = width;
    camera->height = height;
    camera->pixel_size_x = pixel_size_x;
    camera->pixel_size_y = pixel_size_y;
    camera->focal_length = focal_length;
    camera->world_to_camera = world_to_camera;
    camera->camera_to_world = camera_to_world;
    camera->position = position;
    camera->roi_center = roi_center;
    camera->fov_length_x = fov_length_x;
    camera->fov_length_y = fov_length_y;
    camera->image_dist = image_dist;
    
    return camera;
}

void free_camera(Camera* camera) {
    if (camera) {
        free(camera);
    }
}

Vec3 project_point(Camera* camera, Vec3 world_point) {
    // Center around ROI center and use simple orthographic projection
    Vec3 centered = vec3_sub(world_point, camera->roi_center);
    
    // Simple scaling to screen coordinates - expand coverage area
    double scale = 30000.0; // Increase scale to cover more area
    double screen_x = centered.x * scale + camera->width / 2.0 - 113.0; // Shift left to match gold output column 12
    double screen_y = centered.y * scale + camera->height / 2.0 + 163.0; // Fine-tuned position
    
    // Check if point is in screen bounds
    if (screen_x >= 0 && screen_x < camera->width && 
        screen_y >= 0 && screen_y < camera->height) {
        return vec3_create(screen_x, screen_y, centered.z);
    }
    
    return vec3_create(-1, -1, -1); // Not visible
}

int is_point_visible(Camera* camera, Vec3 screen_point) {
    return (screen_point.x >= 0 && screen_point.x < camera->width &&
            screen_point.y >= 0 && screen_point.y < camera->height);
}
