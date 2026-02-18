#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "mesh.h"
#include "camera.h"
#include "rasterizer.h"

// Create output directory if it doesn't exist
void create_output_directory() {
    struct stat st = {0};
    if (stat("raster-output", &st) == -1) {
        mkdir("raster-output", 0755);
    }
}

int main() {
    printf("Loading mesh data...\n");
    
    // Load mesh data
    Mesh* mesh = load_mesh(
        "../input-data/coords.csv",
        "../input-data/connectivity.csv",
        "../input-data/field_disp_x.csv",
        "../input-data/field_disp_y.csv",
        "../input-data/field_disp_z.csv"
    );
    
    if (!mesh) {
        printf("Failed to load mesh data\n");
        return 1;
    }
    
    printf("Mesh loaded: %d vertices, %d triangles\n", mesh->num_vertices, mesh->num_triangles);
    
    // Create camera
    int width = 250;
    int height = 400;
    Camera* cam = create_camera(width, height);
    if (!cam) {
        printf("Failed to create camera\n");
        free_mesh(mesh);
        return 1;
    }
    
    printf("Camera created: %dx%d\n", width, height);
    
    // Create output directory
    create_output_directory();
    
    // Create image buffer
    ImageBuffer* buffer = create_image_buffer(width, height);
    if (!buffer) {
        printf("Failed to create image buffer\n");
        free_mesh(mesh);
        free(cam);
        return 1;
    }
    
    // Render each displacement field (using last time step - index 8)
    const char* field_names[3] = {"disp_x", "disp_y", "disp_z"};
    
    for (int field = 0; field < 3; field++) {
        printf("Rendering field %s (time step 8)...\n", field_names[field]);
        
        // Rasterize mesh with displacement field
        rasterize_mesh(buffer, mesh, cam, field, 8);
        
        // Generate output filenames
        char ppm_filename[256];
        char csv_filename[256];
        snprintf(ppm_filename, sizeof(ppm_filename), "raster-output/raster_one_field%d_frame8.ppm", field);
        snprintf(csv_filename, sizeof(csv_filename), "raster-output/raster_one_field%d_frame8.csv", field);
        
        // Save images
        if (save_ppm(ppm_filename, buffer)) {
            printf("Saved PPM: %s\n", ppm_filename);
        } else {
            printf("Failed to save PPM: %s\n", ppm_filename);
        }
        
        if (save_csv(csv_filename, buffer)) {
            printf("Saved CSV: %s\n", csv_filename);
        } else {
            printf("Failed to save CSV: %s\n", csv_filename);
        }
        
        printf("Field %s: min=%.6e, max=%.6e\n", field_names[field], buffer->min_val, buffer->max_val);
    }
    
    // Cleanup
    free_image_buffer(buffer);
    free_mesh(mesh);
    free(cam);
    
    printf("Rendering complete!\n");
    return 0;
}
