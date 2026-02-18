#ifndef MESH_H
#define MESH_H

#include "math3d.h"

#define MAX_NODES 24
#define MAX_ELEMS 44

typedef struct {
    int n_nodes;
    int n_elems;
    Vec3 nodes[MAX_NODES];
    int elems[MAX_ELEMS][3];
    double field_x[MAX_NODES];
    double field_y[MAX_NODES];
    double field_z[MAX_NODES];
} Mesh;

int mesh_load(Mesh *m, const char *base_dir);

#endif
