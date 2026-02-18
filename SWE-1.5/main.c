#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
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
    
    // Create framebuffer
    Framebuffer* fb = create_framebuffer(pixel_num_x, pixel_num_y);
    if (!fb) {
        fprintf(stderr, "Failed to create framebuffer\n");
        free_mesh_data(mesh);
        free_camera(camera);
        return 1;
    }
    
    // Render each field at timestep 8 (last timestep)
    int timestep = 8;
    const char* field_names[] = {"field0", "field1", "field2"};
    
    // Start timing for rendering
    clock_t start_time = clock();
    
    for (int field_idx = 0; field_idx < 3; field_idx++) {
        printf("Rendering field %d at timestep %d\n", field_idx, timestep);
        
        // Rasterize the mesh field
        rasterize_mesh_field(fb, camera, mesh, field_idx, timestep);
    }
    
    // End timing for rendering
    clock_t end_time = clock();
    double rendering_time = ((double)(end_time - start_time)) / CLOCKS_PER_SEC * 1000.0;
    
    printf("Rendering complete! Time taken: %.1f ms\n", rendering_time);
    
    // Save images after rendering with timing for each field
    double total_save_time = 0.0;
    for (int field_idx = 0; field_idx < 3; field_idx++) {
        printf("Saving field %d\n", field_idx);
        
        clock_t save_start = clock();
        
        // Generate output filenames
        char ppm_filename[256];
        char csv_filename[256];
        snprintf(ppm_filename, sizeof(ppm_filename), "raster-output/raster_one_field%d_frame8.ppm", field_idx);
        snprintf(csv_filename, sizeof(csv_filename), "raster-output/raster_one_field%d_frame8.csv", field_idx);
        
        // Save outputs
        save_ppm(fb, ppm_filename, field_idx);
        save_csv(fb, csv_filename, field_idx);
        
        clock_t save_end = clock();
        double save_time = ((double)(save_end - save_start)) / CLOCKS_PER_SEC * 1000.0;
        total_save_time += save_time;
        
        printf("Saved %s and %s (%.1f ms)\n", ppm_filename, csv_filename, save_time);
    }
    
    printf("Total save time: %.1f ms\n", total_save_time);
    printf("Total time (rendering + saving): %.1f ms\n", rendering_time + total_save_time);
    
    // Cleanup
    free_framebuffer(fb);
    free_mesh_data(mesh);
    free_camera(camera);
    
    printf("Rasterisation complete!\n");
    return 0;
}
