#include <stdio.h>
#include <stdlib.h>
#include "math_utils.h"
#include "data_loader.h"
#include "camera.h"

int main() {
    // Load mesh data
    MeshData* mesh = load_mesh_data("../input-data/coords.csv", "../input-data/connectivity.csv",
                                   "../input-data/field_disp_x.csv", "../input-data/field_disp_y.csv",
                                   "../input-data/field_disp_z.csv");
    if (!mesh) {
        fprintf(stderr, "Failed to load mesh data\n");
        return 1;
    }
    
    // Simple orthographic projection to see if we get any reasonable results
    printf("Testing simple orthographic projection:\n");
    
    for (int i = 0; i < 5; i++) {
        Vec3 coord = mesh->coords.coords[i];
        printf("Node %d: (%.6f, %.6f, %.6f)\n", i, coord.x, coord.y, coord.z);
        
        // Simple scaling to screen coordinates
        int screen_x = (int)(coord.x * 10000 + 125);
        int screen_y = (int)(coord.y * 10000 + 200);
        
        printf("  Screen: (%d, %d)\n", screen_x, screen_y);
    }
    
    free_mesh_data(mesh);
    return 0;
}
