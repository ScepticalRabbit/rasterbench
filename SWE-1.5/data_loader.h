#ifndef DATA_LOADER_H
#define DATA_LOADER_H

#include "math_utils.h"

typedef struct {
    Vec3* coords;
    int num_nodes;
} MeshCoords;

typedef struct {
    int* connectivity;
    int num_elements;
} MeshConnectivity;

typedef struct {
    double* field_data;
    int num_nodes;
    int num_timesteps;
} FieldData;

typedef struct {
    MeshCoords coords;
    MeshConnectivity connectivity;
    FieldData field_x;
    FieldData field_y;
    FieldData field_z;
} MeshData;

// Function prototypes
MeshData* load_mesh_data(const char* coords_file, const char* connectivity_file,
                        const char* field_x_file, const char* field_y_file, const char* field_z_file);
void free_mesh_data(MeshData* mesh);
int count_csv_rows(const char* filename);
int count_csv_columns(const char* filename);
double** read_csv_double(const char* filename, int* rows, int* cols);
int** read_csv_int(const char* filename, int* rows, int* cols);

#endif
