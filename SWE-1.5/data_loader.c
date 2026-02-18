#include "data_loader.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static char* skip_whitespace(char* str) {
    while (*str && isspace(*str)) str++;
    return str;
}

static char* find_next_comma(char* str) {
    while (*str && *str != ',') str++;
    return str;
}

static double parse_double(char** str) {
    char* end = *str;
    while (*end && *end != ',' && !isspace(*end)) end++;
    char saved = *end;
    *end = '\0';
    double value = atof(*str);
    *end = saved;
    *str = (saved == ',') ? end + 1 : end;
    return value;
}

static int parse_int(char** str) {
    char* end = *str;
    while (*end && *end != ',' && !isspace(*end)) end++;
    char saved = *end;
    *end = '\0';
    int value = atoi(*str);
    *end = saved;
    *str = (saved == ',') ? end + 1 : end;
    return value;
}

int count_csv_rows(const char* filename) {
    FILE* file = fopen(filename, "r");
    if (!file) {
        fprintf(stderr, "Error: Cannot open file %s\n", filename);
        return -1;
    }
    
    int rows = 0;
    char buffer[1024];
    while (fgets(buffer, sizeof(buffer), file)) {
        char* ptr = skip_whitespace(buffer);
        if (*ptr && *ptr != '\n') {
            rows++;
        }
    }
    
    fclose(file);
    return rows;
}

int count_csv_columns(const char* filename) {
    FILE* file = fopen(filename, "r");
    if (!file) {
        fprintf(stderr, "Error: Cannot open file %s\n", filename);
        return -1;
    }
    
    char buffer[1024];
    if (!fgets(buffer, sizeof(buffer), file)) {
        fclose(file);
        return 0;
    }
    
    int cols = 0;
    char* ptr = buffer;
    while (*ptr) {
        ptr = skip_whitespace(ptr);
        if (*ptr && *ptr != ',' && *ptr != '\n') {
            cols++;
            ptr = find_next_comma(ptr);
            if (*ptr == ',') ptr++;
        } else if (*ptr == ',') {
            ptr++;
        } else {
            break;
        }
    }
    
    fclose(file);
    return cols;
}

double** read_csv_double(const char* filename, int* rows, int* cols) {
    *rows = count_csv_rows(filename);
    *cols = count_csv_columns(filename);
    
    if (*rows <= 0 || *cols <= 0) {
        return NULL;
    }
    
    double** data = malloc(*rows * sizeof(double*));
    if (!data) return NULL;
    
    for (int i = 0; i < *rows; i++) {
        data[i] = malloc(*cols * sizeof(double));
        if (!data[i]) {
            for (int j = 0; j < i; j++) free(data[j]);
            free(data);
            return NULL;
        }
    }
    
    FILE* file = fopen(filename, "r");
    if (!file) {
        for (int i = 0; i < *rows; i++) free(data[i]);
        free(data);
        return NULL;
    }
    
    char buffer[1024];
    int row = 0;
    while (fgets(buffer, sizeof(buffer), file) && row < *rows) {
        char* ptr = skip_whitespace(buffer);
        if (*ptr && *ptr != '\n') {
            for (int col = 0; col < *cols; col++) {
                data[row][col] = parse_double(&ptr);
            }
            row++;
        }
    }
    
    fclose(file);
    return data;
}

int** read_csv_int(const char* filename, int* rows, int* cols) {
    *rows = count_csv_rows(filename);
    *cols = count_csv_columns(filename);
    
    if (*rows <= 0 || *cols <= 0) {
        return NULL;
    }
    
    int** data = malloc(*rows * sizeof(int*));
    if (!data) return NULL;
    
    for (int i = 0; i < *rows; i++) {
        data[i] = malloc(*cols * sizeof(int));
        if (!data[i]) {
            for (int j = 0; j < i; j++) free(data[j]);
            free(data);
            return NULL;
        }
    }
    
    FILE* file = fopen(filename, "r");
    if (!file) {
        for (int i = 0; i < *rows; i++) free(data[i]);
        free(data);
        return NULL;
    }
    
    char buffer[1024];
    int row = 0;
    while (fgets(buffer, sizeof(buffer), file) && row < *rows) {
        char* ptr = skip_whitespace(buffer);
        if (*ptr && *ptr != '\n') {
            for (int col = 0; col < *cols; col++) {
                data[row][col] = parse_int(&ptr);
            }
            row++;
        }
    }
    
    fclose(file);
    return data;
}

MeshData* load_mesh_data(const char* coords_file, const char* connectivity_file,
                        const char* field_x_file, const char* field_y_file, const char* field_z_file) {
    
    MeshData* mesh = malloc(sizeof(MeshData));
    if (!mesh) return NULL;
    
    // Load coordinates
    int coord_rows, coord_cols;
    double** coord_data = read_csv_double(coords_file, &coord_rows, &coord_cols);
    if (!coord_data) {
        free(mesh);
        return NULL;
    }
    
    mesh->coords.num_nodes = coord_rows;
    mesh->coords.coords = malloc(coord_rows * sizeof(Vec3));
    if (!mesh->coords.coords) {
        for (int i = 0; i < coord_rows; i++) free(coord_data[i]);
        free(coord_data);
        free(mesh);
        return NULL;
    }
    
    for (int i = 0; i < coord_rows; i++) {
        mesh->coords.coords[i] = vec3_create(coord_data[i][0], coord_data[i][1], coord_data[i][2]);
        free(coord_data[i]);
    }
    free(coord_data);
    
    // Load connectivity
    int conn_rows, conn_cols;
    int** conn_data = read_csv_int(connectivity_file, &conn_rows, &conn_cols);
    if (!conn_data) {
        free(mesh->coords.coords);
        free(mesh);
        return NULL;
    }
    
    mesh->connectivity.num_elements = conn_rows;
    mesh->connectivity.connectivity = malloc(conn_rows * conn_cols * sizeof(int));
    if (!mesh->connectivity.connectivity) {
        for (int i = 0; i < conn_rows; i++) free(conn_data[i]);
        free(conn_data);
        free(mesh->coords.coords);
        free(mesh);
        return NULL;
    }
    
    for (int i = 0; i < conn_rows; i++) {
        for (int j = 0; j < conn_cols; j++) {
            mesh->connectivity.connectivity[i * conn_cols + j] = conn_data[i][j];
        }
        free(conn_data[i]);
    }
    free(conn_data);
    
    // Load field data
    int field_rows, field_cols;
    double** field_x_data = read_csv_double(field_x_file, &field_rows, &field_cols);
    if (!field_x_data) {
        free(mesh->coords.coords);
        free(mesh->connectivity.connectivity);
        free(mesh);
        return NULL;
    }
    
    mesh->field_x.num_nodes = field_rows;
    mesh->field_x.num_timesteps = field_cols;
    mesh->field_x.field_data = malloc(field_rows * field_cols * sizeof(double));
    if (!mesh->field_x.field_data) {
        for (int i = 0; i < field_rows; i++) free(field_x_data[i]);
        free(field_x_data);
        free(mesh->coords.coords);
        free(mesh->connectivity.connectivity);
        free(mesh);
        return NULL;
    }
    
    for (int i = 0; i < field_rows; i++) {
        for (int j = 0; j < field_cols; j++) {
            mesh->field_x.field_data[i * field_cols + j] = field_x_data[i][j];
        }
        free(field_x_data[i]);
    }
    free(field_x_data);
    
    // Load field_y
    double** field_y_data = read_csv_double(field_y_file, &field_rows, &field_cols);
    if (!field_y_data) {
        free(mesh->coords.coords);
        free(mesh->connectivity.connectivity);
        free(mesh->field_x.field_data);
        free(mesh);
        return NULL;
    }
    
    mesh->field_y.num_nodes = field_rows;
    mesh->field_y.num_timesteps = field_cols;
    mesh->field_y.field_data = malloc(field_rows * field_cols * sizeof(double));
    if (!mesh->field_y.field_data) {
        for (int i = 0; i < field_rows; i++) free(field_y_data[i]);
        free(field_y_data);
        free(mesh->coords.coords);
        free(mesh->connectivity.connectivity);
        free(mesh->field_x.field_data);
        free(mesh);
        return NULL;
    }
    
    for (int i = 0; i < field_rows; i++) {
        for (int j = 0; j < field_cols; j++) {
            mesh->field_y.field_data[i * field_cols + j] = field_y_data[i][j];
        }
        free(field_y_data[i]);
    }
    free(field_y_data);
    
    // Load field_z
    double** field_z_data = read_csv_double(field_z_file, &field_rows, &field_cols);
    if (!field_z_data) {
        free(mesh->coords.coords);
        free(mesh->connectivity.connectivity);
        free(mesh->field_x.field_data);
        free(mesh->field_y.field_data);
        free(mesh);
        return NULL;
    }
    
    mesh->field_z.num_nodes = field_rows;
    mesh->field_z.num_timesteps = field_cols;
    mesh->field_z.field_data = malloc(field_rows * field_cols * sizeof(double));
    if (!mesh->field_z.field_data) {
        for (int i = 0; i < field_rows; i++) free(field_z_data[i]);
        free(field_z_data);
        free(mesh->coords.coords);
        free(mesh->connectivity.connectivity);
        free(mesh->field_x.field_data);
        free(mesh->field_y.field_data);
        free(mesh);
        return NULL;
    }
    
    for (int i = 0; i < field_rows; i++) {
        for (int j = 0; j < field_cols; j++) {
            mesh->field_z.field_data[i * field_cols + j] = field_z_data[i][j];
        }
        free(field_z_data[i]);
    }
    free(field_z_data);
    
    return mesh;
}

void free_mesh_data(MeshData* mesh) {
    if (!mesh) return;
    
    if (mesh->coords.coords) free(mesh->coords.coords);
    if (mesh->connectivity.connectivity) free(mesh->connectivity.connectivity);
    if (mesh->field_x.field_data) free(mesh->field_x.field_data);
    if (mesh->field_y.field_data) free(mesh->field_y.field_data);
    if (mesh->field_z.field_data) free(mesh->field_z.field_data);
    
    free(mesh);
}
