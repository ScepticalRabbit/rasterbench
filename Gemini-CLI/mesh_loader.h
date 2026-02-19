#ifndef MESH_LOADER_H
#define MESH_LOADER_H

#include "maths.h"

typedef struct {
    Vec3* vertices;
    int num_vertices;
    int* indices; // 3 per triangle
    int num_indices;
    int num_triangles;
} Mesh;

typedef struct {
    double* values; // One per vertex
    int num_values;
} ScalarField;

// Load mesh from coords and connectivity files
// Returns 0 on success, non-zero on failure
int load_mesh(const char* coords_file, const char* conn_file, Mesh* mesh);

// Load specific frame from field file (0-indexed frame_idx)
// Returns 0 on success
int load_field(const char* field_file, int frame_idx, ScalarField* field);

void free_mesh(Mesh* mesh);
void free_field(ScalarField* field);

#endif
