#include <stdio.h>
#include <stdlib.h>
#include "data_loader.h"

int main() {
    // Load mesh data
    MeshData* mesh = load_mesh_data("../input-data/coords.csv", "../input-data/connectivity.csv",
                                   "../input-data/field_disp_x.csv", "../input-data/field_disp_y.csv",
                                   "../input-data/field_disp_z.csv");
    if (!mesh) {
        fprintf(stderr, "Failed to load mesh data\n");
        return 1;
    }
    
    printf("Field data at timestep 8:\n");
    for (int i = 0; i < 10; i++) {
        double val_x = mesh->field_x.field_data[i * mesh->field_x.num_timesteps + 8];
        double val_y = mesh->field_y.field_data[i * mesh->field_y.num_timesteps + 8];
        double val_z = mesh->field_z.field_data[i * mesh->field_z.num_timesteps + 8];
        printf("Node %d: x=%.15e, y=%.15e, z=%.15e\n", i, val_x, val_y, val_z);
    }
    
    printf("\nFirst few triangles and their field values:\n");
    for (int elem = 0; elem < 5; elem++) {
        printf("Triangle %d: ", elem);
        double field_value = 0.0;
        for (int i = 0; i < 3; i++) {
            int node_idx = mesh->connectivity.connectivity[elem * 3 + i];
            double val = mesh->field_x.field_data[node_idx * mesh->field_x.num_timesteps + 8];
            printf("node%d=%.15e ", node_idx, val);
            field_value += val;
        }
        field_value /= 3.0;
        printf("avg=%.15e\n", field_value);
    }
    
    free_mesh_data(mesh);
    return 0;
}
