#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "math_utils.h"
#include "data_loader.h"
#include "camera.h"
#include "rasteriser.h"

int main() {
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
        return 1;
    }
    
    // Load mesh data
    MeshData* mesh = load_mesh_data("../input-data/coords.csv", "../input-data/connectivity.csv",
                                   "../input-data/field_disp_x.csv", "../input-data/field_disp_y.csv",
                                   "../input-data/field_disp_z.csv");
    if (!mesh) {
        fprintf(stderr, "Failed to load mesh data\n");
        free_camera(camera);
        return 1;
    }
    
    printf("Loaded mesh with %d nodes and %d elements\n", mesh->coords.num_nodes, mesh->connectivity.num_elements);
    printf("Field data has %d timesteps\n", mesh->field_x.num_timesteps);
    
    // Debug: Print some mesh coordinates
    printf("First few coordinates:\n");
    for (int i = 0; i < 5; i++) {
        Vec3 coord = mesh->coords.coords[i];
        printf("Node %d: (%.6f, %.6f, %.6f)\n", i, coord.x, coord.y, coord.z);
    }
    
    // Debug: Test projection of a few points
    printf("Testing projections:\n");
    for (int i = 0; i < 5; i++) {
        Vec3 world_coord = mesh->coords.coords[i];
        Vec3 screen_coord = project_point(camera, world_coord);
        printf("Node %d: world(%.6f, %.6f, %.6f) -> screen(%.2f, %.2f, %.6f)\n", 
               i, world_coord.x, world_coord.y, world_coord.z, 
               screen_coord.x, screen_coord.y, screen_coord.z);
    }
    
    // Debug: Test a few triangles
    printf("Testing triangles:\n");
    int visible_triangles = 0;
    for (int elem = 0; elem < 5 && elem < mesh->connectivity.num_elements; elem++) {
        Triangle tri;
        
        // Get triangle vertices
        for (int i = 0; i < 3; i++) {
            int node_idx = mesh->connectivity.connectivity[elem * 3 + i];
            tri.vertices[i] = mesh->coords.coords[node_idx];
        }
        
        // Project triangle vertices to screen space
        Vec3 screen_verts[3];
        int visible_count = 0;
        
        for (int i = 0; i < 3; i++) {
            screen_verts[i] = project_point(camera, tri.vertices[i]);
            if (is_point_visible(camera, screen_verts[i])) {
                visible_count++;
            }
        }
        
        printf("Triangle %d: %d visible vertices\n", elem, visible_count);
        if (visible_count > 0) {
            visible_triangles++;
        }
    }
    
    printf("Total visible triangles in first 5: %d\n", visible_triangles);
    
    // Cleanup
    free_mesh_data(mesh);
    free_camera(camera);
    
    printf("Debug complete!\n");
    return 0;
}
