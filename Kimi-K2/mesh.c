#include "mesh.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Helper function to count lines in a file
int count_lines(const char* filename) {
    FILE* file = fopen(filename, "r");
    if (!file) return 0;
    
    int count = 0;
    char line[1024];
    while (fgets(line, sizeof(line), file)) {
        count++;
    }
    fclose(file);
    return count;
}

// Helper function to parse CSV line with 4 values
int parse_csv_line_4(const char* line, double* values) {
    return sscanf(line, "%lf,%lf,%lf,%lf", &values[0], &values[1], &values[2], &values[3]);
}

// Helper function to parse CSV line with 3 values
int parse_csv_line_3(const char* line, double* values) {
    return sscanf(line, "%lf,%lf,%lf", &values[0], &values[1], &values[2]);
}

// Helper function to parse CSV line with 9 time steps
int parse_field_line(const char* line, double* values) {
    return sscanf(line, "%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf,%lf", 
                  &values[0], &values[1], &values[2], &values[3], &values[4], 
                  &values[5], &values[6], &values[7], &values[8]);
}

Mesh* load_mesh(const char* coords_file, const char* connectivity_file, 
                const char* field_x_file, const char* field_y_file, const char* field_z_file) {
    Mesh* mesh = (Mesh*)malloc(sizeof(Mesh));
    if (!mesh) return NULL;
    
    // Count vertices (24 nodes)
    mesh->num_vertices = count_lines(coords_file);
    if (mesh->num_vertices != 24) {
        printf("Warning: Expected 24 vertices, got %d\n", mesh->num_vertices);
    }
    
    // Count triangles (44 elements)
    mesh->num_triangles = count_lines(connectivity_file);
    if (mesh->num_triangles != 44) {
        printf("Warning: Expected 44 triangles, got %d\n", mesh->num_triangles);
    }
    
    // Allocate memory
    mesh->vertices = (Vec3*)malloc(mesh->num_vertices * sizeof(Vec3));
    mesh->fields[0] = (double*)malloc(mesh->num_vertices * 9 * sizeof(double)); // disp_x
    mesh->fields[1] = (double*)malloc(mesh->num_vertices * 9 * sizeof(double)); // disp_y
    mesh->fields[2] = (double*)malloc(mesh->num_vertices * 9 * sizeof(double)); // disp_z
    mesh->triangles = (Triangle*)malloc(mesh->num_triangles * sizeof(Triangle));
    
    if (!mesh->vertices || !mesh->fields[0] || !mesh->fields[1] || !mesh->fields[2] || !mesh->triangles) {
        free_mesh(mesh);
        return NULL;
    }
    
    // Load coordinates (ignore W coordinate)
    FILE* file = fopen(coords_file, "r");
    if (!file) {
        free_mesh(mesh);
        return NULL;
    }
    
    char line[1024];
    int vertex_idx = 0;
    while (fgets(line, sizeof(line), file) && vertex_idx < mesh->num_vertices) {
        double coords[4];
        if (parse_csv_line_4(line, coords) == 4) {
            mesh->vertices[vertex_idx] = vec3_create(coords[0], coords[1], coords[2]);
            vertex_idx++;
        }
    }
    fclose(file);
    
    // Load field data for all 9 time steps
    const char* field_files[3] = {field_x_file, field_y_file, field_z_file};
    for (int field = 0; field < 3; field++) {
        file = fopen(field_files[field], "r");
        if (!file) {
            free_mesh(mesh);
            return NULL;
        }
        
        vertex_idx = 0;
        while (fgets(line, sizeof(line), file) && vertex_idx < mesh->num_vertices) {
            double field_values[9];
            if (parse_field_line(line, field_values) == 9) {
                for (int time_step = 0; time_step < 9; time_step++) {
                    mesh->fields[field][vertex_idx * 9 + time_step] = field_values[time_step];
                }
                // Debug: print first few values
                if (vertex_idx < 5 && field == 0) {
                    printf("Field %d vertex %d time 8: %.6e\n", field, vertex_idx, field_values[8]);
                }
                vertex_idx++;
            }
        }
        fclose(file);
        printf("Loaded field %d: %d vertices\n", field, vertex_idx);
    }
    
    // Load connectivity data
    file = fopen(connectivity_file, "r");
    if (!file) {
        free_mesh(mesh);
        return NULL;
    }
    
    int triangle_idx = 0;
    while (fgets(line, sizeof(line), file) && triangle_idx < mesh->num_triangles) {
        double indices[3];
        if (parse_csv_line_3(line, indices) == 3) {
            mesh->triangles[triangle_idx].node1 = (int)indices[0];
            mesh->triangles[triangle_idx].node2 = (int)indices[1];
            mesh->triangles[triangle_idx].node3 = (int)indices[2];
            triangle_idx++;
        }
    }
    fclose(file);
    
    return mesh;
}

void free_mesh(Mesh* mesh) {
    if (mesh) {
        free(mesh->vertices);
        free(mesh->fields[0]);
        free(mesh->fields[1]);
        free(mesh->fields[2]);
        free(mesh->triangles);
        free(mesh);
    }
}

double get_field_value(Mesh* mesh, int field_index, int vertex_index, int time_step) {
    if (field_index >= 0 && field_index < 3 && 
        vertex_index >= 0 && vertex_index < mesh->num_vertices &&
        time_step >= 0 && time_step < 9) {
        return mesh->fields[field_index][vertex_index * 9 + time_step];
    }
    return 0.0;
}
