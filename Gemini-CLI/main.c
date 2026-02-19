#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include "mesh_loader.h"
#include "camera.h"
#include "rasterizer.h"
#include "image_writer.h"

int main() {
    Mesh mesh;
    if (load_mesh("../input-data/coords.csv", "../input-data/connectivity.csv", &mesh) != 0) {
        fprintf(stderr, "Failed to load mesh\n");
        return 1;
    }
    
    Camera cam;
    camera_init(&cam);
    
    Rasterizer rast;
    rasterizer_init(&rast, cam.width, cam.height);
    
    mkdir("raster-output", 0777);
    
    const char* field_files[] = {
        "../input-data/field_disp_x.csv",
        "../input-data/field_disp_y.csv",
        "../input-data/field_disp_z.csv"
    };
    
    for (int f = 0; f < 3; f++) {
        ScalarField field;
        if (load_field(field_files[f], 8, &field) != 0) {
            fprintf(stderr, "Failed to load field %d\n", f);
            continue;
        }
        
        printf("Rendering field %d...\n", f);
        rasterizer_render(&rast, &cam, &mesh, &field);
        
        char out_csv[256];
        char out_ppm[256];
        sprintf(out_csv, "raster-output/raster_one_field%d_frame8.csv", f);
        sprintf(out_ppm, "raster-output/raster_one_field%d_frame8.ppm", f);
        
        save_csv(out_csv, rast.value_buffer, cam.width, cam.height);
        save_ppm(out_ppm, rast.value_buffer, cam.width, cam.height);
        
        free_field(&field);
    }
    
    rasterizer_free(&rast);
    free_mesh(&mesh);
    
    return 0;
}
