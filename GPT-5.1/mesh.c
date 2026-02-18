#include "mesh.h"
#include <stdio.h>
#include <stdlib.h>

static int read_double_triplet(FILE *f, double *a, double *b, double *c) {
    return fscanf(f, "%lf,%lf,%lf", a, b, c) == 3;
}

int mesh_load(Mesh *m, const char *base_dir) {
    m->n_nodes = 24;
    m->n_elems = 44;

    char path[512];

    snprintf(path, sizeof(path), "%s/coords.csv", base_dir);
    FILE *fc = fopen(path, "r");
    if (!fc) return 0;
    for (int i = 0; i < m->n_nodes; ++i) {
        double x,y,z,w;
        if (fscanf(fc, "%lf,%lf,%lf,%lf", &x,&y,&z,&w) != 4) { fclose(fc); return 0; }
        m->nodes[i] = vec3(x,y,z);
    }
    fclose(fc);

    snprintf(path, sizeof(path), "%s/connectivity.csv", base_dir);
    FILE *fcon = fopen(path, "r");
    if (!fcon) return 0;
    for (int i = 0; i < m->n_elems; ++i) {
        double a,b,c;
        if (!read_double_triplet(fcon, &a,&b,&c)) { fclose(fcon); return 0; }
        m->elems[i][0] = (int)a;
        m->elems[i][1] = (int)b;
        m->elems[i][2] = (int)c;
    }
    fclose(fcon);

    const int frame = 8;
    int cols = 9;

    snprintf(path, sizeof(path), "%s/field_disp_x.csv", base_dir);
    FILE *fx = fopen(path, "r");
    if (!fx) return 0;
    for (int i = 0; i < m->n_nodes; ++i) {
        for (int c = 0; c < cols; ++c) {
            double v;
            if (fscanf(fx, "%lf", &v) != 1) { fclose(fx); return 0; }
            if (c < cols-1) {
                int ch = fgetc(fx);
                if (ch != ',' && ch != '\n' && ch != '\r' && ch != EOF) {}
            }
            if (c == frame) m->field_x[i] = v;
        }
    }
    fclose(fx);

    snprintf(path, sizeof(path), "%s/field_disp_y.csv", base_dir);
    FILE *fy = fopen(path, "r");
    if (!fy) return 0;
    for (int i = 0; i < m->n_nodes; ++i) {
        for (int c = 0; c < cols; ++c) {
            double v;
            if (fscanf(fy, "%lf", &v) != 1) { fclose(fy); return 0; }
            if (c < cols-1) {
                int ch = fgetc(fy);
                if (ch != ',' && ch != '\n' && ch != '\r' && ch != EOF) {}
            }
            if (c == frame) m->field_y[i] = v;
        }
    }
    fclose(fy);

    snprintf(path, sizeof(path), "%s/field_disp_z.csv", base_dir);
    FILE *fz = fopen(path, "r");
    if (!fz) return 0;
    for (int i = 0; i < m->n_nodes; ++i) {
        for (int c = 0; c < cols; ++c) {
            double v;
            if (fscanf(fz, "%lf", &v) != 1) { fclose(fz); return 0; }
            if (c < cols-1) {
                int ch = fgetc(fz);
                if (ch != ',' && ch != '\n' && ch != '\r' && ch != EOF) {}
            }
            if (c == frame) m->field_z[i] = v;
        }
    }
    fclose(fz);

    return 1;
}
