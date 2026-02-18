#ifndef MESH_H
#define MESH_H

#include "math.h"

typedef struct {
    int node1, node2, node3;
} Triangle;

typedef struct {
    Vec3* vertices;      // Array of vertex positions
    double* fields[3];   // Array of field values [disp_x, disp_y, disp_z]
    Triangle* triangles; // Array of triangles
    int num_vertices;
    int num_triangles;
} Mesh;

// Mesh loading functions
Mesh* load_mesh(const char* coords_file, const char* connectivity_file, 
                const char* field_x_file, const char* field_y_file, const char* field_z_file);
void free_mesh(Mesh* mesh);

// Field access
double get_field_value(Mesh* mesh, int field_index, int vertex_index, int time_step);

#endif
