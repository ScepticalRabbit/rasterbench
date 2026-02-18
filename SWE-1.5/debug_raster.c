#include <stdio.h>
#include <stdlib.h>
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
    
    // Create a simple test camera
    Mat3 identity = mat3_identity();
    Camera* camera = create_camera(250, 400, 0.001, 0.001, 0.025, 
                                  identity, identity,
                                  vec3_create(0, 0, 5), vec3_create(0, 0, 0), 
                                  0.125, 0.2, 5.0);
    if (!camera) {
        fprintf(stderr, "Failed to create camera\n");
        free_mesh_data(mesh);
        return 1;
    }
    
    printf("Camera parameters:\n");
    printf("  Position: (%.6f, %.6f, %.6f)\n", camera->position.x, camera->position.y, camera->position.z);
    printf("  ROI center: (%.6f, %.6f, %.6f)\n", camera->roi_center.x, camera->roi_center.y, camera->roi_center.z);
    printf("  Dimensions: %d x %d\n", camera->width, camera->height);
    printf("  Focal length: %.6f\n", camera->focal_length);
    printf("  Pixel size: %.6f x %.6f\n", camera->pixel_size_x, camera->pixel_size_y);
    
    // Test projection of first few nodes
    printf("\nTesting projections:\n");
    for (int i = 0; i < 5; i++) {
        Vec3 world_pos = mesh->coords.coords[i];
        Vec3 screen_pos = project_point(camera, world_pos);
        printf("Node %d: world(%.6f, %.6f, %.6f) -> screen(%.2f, %.2f, %.6f)\n", 
               i, world_pos.x, world_pos.y, world_pos.z, screen_pos.x, screen_pos.y, screen_pos.z);
    }
    
    // Test triangle rasterization
    printf("\nTesting triangle rasterization:\n");
    for (int elem = 0; elem < 5; elem++) {
        Triangle tri;
        for (int i = 0; i < 3; i++) {
            int node_idx = mesh->connectivity.connectivity[elem * 3 + i];
            Vec3 world_pos = mesh->coords.coords[node_idx];
            tri.vertices[i] = project_point(camera, world_pos);
        }
        
        int visible_count = 0;
        for (int i = 0; i < 3; i++) {
            if (is_point_visible(camera, tri.vertices[i])) {
                visible_count++;
            }
        }
        
        printf("Triangle %d: %d visible vertices\n", elem, visible_count);
        
        if (visible_count > 0) {
            // Calculate bounding box
            int min_x = camera->width, max_x = -1;
            int min_y = camera->height, max_y = -1;
            
            for (int i = 0; i < 3; i++) {
                if (is_point_visible(camera, tri.vertices[i])) {
                    int x = (int)tri.vertices[i].x;
                    int y = (int)tri.vertices[i].y;
                    min_x = (x < min_x) ? x : min_x;
                    max_x = (x > max_x) ? x : max_x;
                    min_y = (y < min_y) ? y : min_y;
                    max_y = (y > max_y) ? y : max_y;
                }
            }
            
            printf("  Bounding box: [%d,%d] to [%d,%d]\n", min_x, min_y, max_x, max_y);
        }
    }
    
    free_camera(camera);
    free_mesh_data(mesh);
    return 0;
}
