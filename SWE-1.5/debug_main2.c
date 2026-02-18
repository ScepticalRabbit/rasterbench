#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "math_utils.h"
#include "data_loader.h"
#include "camera.h"
#include "rasteriser.h"

int main() {
    // Load mesh data
    MeshData* mesh = load_mesh_data("../input-data/coords.csv", "../input-data/connectivity.csv",
                                   "../input-data/field_disp_x.csv", "../input-data/field_disp_y.csv",
                                   "../input-data/field_disp_z.csv");
    if (!mesh) {
        fprintf(stderr, "Failed to load mesh data\n");
        return 1;
    }
    
    // Camera parameters from the specification
    int pixel_num_x = 250;
    int pixel_num_y = 400;
    double pixel_size_x = 5.3e-6;
    double pixel_size_y = 5.3e-6;
    double focal_length = 50.0e-3;
    
    // World to camera matrix
    Mat3 world_to_camera = {{
        {8.660e-1, -0.000e0, 5.000e-1},
        {8.682e-2, 9.848e-1, -1.504e-1},
        {-4.924e-1, 1.736e-1, 8.529e-1}
    }};
    
    // Camera to world matrix
    Mat3 camera_to_world = {{
        {8.660e-1, 8.682e-2, -4.924e-1},
        {0.000e0, 9.848e-1, 1.736e-1},
        {5.000e-1, -1.504e-1, 8.529e-1}
    }};
    
    // Camera position
    Vec3 camera_position = vec3_create(-2.231e-1, 8.794e-2, 3.976e-1);
    
    // ROI center position
    Vec3 roi_center = vec3_create(5.000e-3, 7.500e-3, 2.500e-3);
    
    // FOV parameters
    double fov_length_x = 0.012276279441628828;
    double fov_length_y = 0.01803150343436195;
    double image_dist = 0.4632558279859935;
    
    // Create camera
    Camera* camera = create_camera(pixel_num_x, pixel_num_y, pixel_size_x, pixel_size_y,
                                 focal_length, world_to_camera, camera_to_world,
                                 camera_position, roi_center, fov_length_x, fov_length_y,
                                 image_dist);
    if (!camera) {
        fprintf(stderr, "Failed to create camera\n");
        free_mesh_data(mesh);
        return 1;
    }
    
    printf("Testing projection with main program's camera:\n");
    for (int i = 0; i < 5; i++) {
        Vec3 world_pos = mesh->coords.coords[i];
        Vec3 screen_pos = project_point(camera, world_pos);
        printf("Node %d: world(%.6f, %.6f, %.6f) -> screen(%.2f, %.2f, %.6f) visible=%d\n", 
               i, world_pos.x, world_pos.y, world_pos.z, screen_pos.x, screen_pos.y, screen_pos.z,
               is_point_visible(camera, screen_pos));
    }
    
    // Test a few triangles
    printf("\nTesting triangles:\n");
    int total_visible = 0;
    for (int elem = 0; elem < 10; elem++) {
        Triangle tri;
        int visible_count = 0;
        
        for (int i = 0; i < 3; i++) {
            int node_idx = mesh->connectivity.connectivity[elem * 3 + i];
            Vec3 world_pos = mesh->coords.coords[node_idx];
            tri.vertices[i] = project_point(camera, world_pos);
            if (is_point_visible(camera, tri.vertices[i])) {
                visible_count++;
            }
        }
        
        if (visible_count > 0) {
            total_visible++;
            printf("Triangle %d: %d visible vertices\n", elem, visible_count);
        }
    }
    printf("Total visible triangles in first 10: %d\n", total_visible);
    
    free_camera(camera);
    free_mesh_data(mesh);
    return 0;
}
