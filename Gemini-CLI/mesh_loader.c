#include "mesh_loader.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LINE_LENGTH 4096

static int count_lines(const char* filename) {
    FILE* f = fopen(filename, "r");
    if (!f) return -1;
    int count = 0;
    char buffer[MAX_LINE_LENGTH];
    while (fgets(buffer, sizeof(buffer), f)) {
        if (strlen(buffer) > 1) count++;
    }
    fclose(f);
    return count;
}

int load_mesh(const char* coords_file, const char* conn_file, Mesh* mesh) {
    // 1. Load coordinates
    int num_verts = count_lines(coords_file);
    if (num_verts < 0) return 1;
    
    mesh->num_vertices = num_verts;
    mesh->vertices = (Vec3*)malloc(num_verts * sizeof(Vec3));
    
    FILE* f = fopen(coords_file, "r");
    if (!f) return 1;
    
    char buffer[MAX_LINE_LENGTH];
    int v_idx = 0;
    while (fgets(buffer, sizeof(buffer), f) && v_idx < num_verts) {
        double x, y, z, w;
        // Format: x,y,z,w
        if (sscanf(buffer, "%lf,%lf,%lf,%lf", &x, &y, &z, &w) >= 3) {
            mesh->vertices[v_idx].x = x;
            mesh->vertices[v_idx].y = y;
            mesh->vertices[v_idx].z = z;
            v_idx++;
        }
    }
    fclose(f);
    
    // 2. Load connectivity
    int num_tris = count_lines(conn_file);
    if (num_tris < 0) {
        free(mesh->vertices);
        return 1;
    }
    
    mesh->num_triangles = num_tris;
    mesh->num_indices = num_tris * 3;
    mesh->indices = (int*)malloc(mesh->num_indices * sizeof(int));
    
    f = fopen(conn_file, "r");
    if (!f) {
        free(mesh->vertices);
        free(mesh->indices);
        return 1;
    }
    
    int t_idx = 0;
    while (fgets(buffer, sizeof(buffer), f) && t_idx < num_tris) {
        double i0, i1, i2; // Use double because connectivity is stored as float
        // Format: i0,i1,i2
        if (sscanf(buffer, "%lf,%lf,%lf", &i0, &i1, &i2) == 3) {
            mesh->indices[t_idx * 3 + 0] = (int)i0;
            mesh->indices[t_idx * 3 + 1] = (int)i1;
            mesh->indices[t_idx * 3 + 2] = (int)i2;
            t_idx++;
        }
    }
    fclose(f);
    
    return 0;
}

int load_field(const char* field_file, int frame_idx, ScalarField* field) {
    int num_rows = count_lines(field_file);
    if (num_rows < 0) return 1;
    
    field->num_values = num_rows;
    field->values = (double*)malloc(num_rows * sizeof(double));
    
    FILE* f = fopen(field_file, "r");
    if (!f) {
        free(field->values);
        return 1;
    }
    
    char buffer[MAX_LINE_LENGTH];
    int r_idx = 0;
    while (fgets(buffer, sizeof(buffer), f) && r_idx < num_rows) {
        // Parse CSV line
        char* token;
        char* rest = buffer;
        int col = 0;
        double val = 0.0;
        int found = 0;
        
        while ((token = strtok_r(rest, ",", &rest))) {
            if (col == frame_idx) {
                val = strtod(token, NULL);
                found = 1;
                break; 
            }
            col++;
        }
        
        if (found) {
            field->values[r_idx] = val;
        } else {
            // Handle error or default
            field->values[r_idx] = 0.0;
        }
        r_idx++;
    }
    fclose(f);
    
    return 0;
}

void free_mesh(Mesh* mesh) {
    if (mesh->vertices) free(mesh->vertices);
    if (mesh->indices) free(mesh->indices);
    mesh->vertices = NULL;
    mesh->indices = NULL;
    mesh->num_vertices = 0;
    mesh->num_indices = 0;
    mesh->num_triangles = 0;
}

void free_field(ScalarField* field) {
    if (field->values) free(field->values);
    field->values = NULL;
    field->num_values = 0;
}
