#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "vec_mat.h"

#define NUM_NODES 24
#define NUM_ELEMENTS 44
#define NUM_TIME_STEPS 9
#define FRAME_INDEX 8

#define WIDTH 250
#define HEIGHT 400
#define AA_SAMPLES 4

typedef struct {
    double coords[NUM_NODES][3];
} Mesh;

typedef struct {
    int elements[NUM_ELEMENTS][3];
} Connectivity;

typedef struct {
    double values[NUM_NODES][NUM_TIME_STEPS];
} Field;

typedef struct {
    int width;
    int height;
    double pixel_size[2];
    double focal_length;
    Mat4 cam_to_world;
    Mat4 world_to_cam;
    double fov_length[2];
    double image_dist;
    Vec3 cam_pos;
    Vec3 roi_center;
} Camera;

static void trim_whitespace(char *s) {
    while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') s++;
    char *end = s + strlen(s) - 1;
    while (end > s && (*end == ' ' || *end == '\t' || *end == '\n' || *end == '\r')) {
        *end = '\0';
        end--;
    }
}

static int count_columns(char *line) {
    int count = 1;
    char *p = line;
    while (*p) {
        if (*p == ',') count++;
        p++;
    }
    return count;
}

static void parse_double_array(char *line, double *values, int max_count) {
    char *token = strtok(line, ",");
    int count = 0;
    while (token && count < max_count) {
        trim_whitespace(token);
        values[count] = atof(token);
        token = strtok(NULL, ",");
        count++;
    }
}

static void parse_int_array(char *line, int *values, int max_count) {
    char *token = strtok(line, ",");
    int count = 0;
    while (token && count < max_count) {
        trim_whitespace(token);
        values[count] = (int)atof(token);
        token = strtok(NULL, ",");
        count++;
    }
}

static int load_mesh(const char *filename, Mesh *mesh) {
    FILE *fp = fopen(filename, "r");
    if (!fp) {
        fprintf(stderr, "Cannot open %s\n", filename);
        return -1;
    }
    
    char line[1024];
    int node_idx = 0;
    while (fgets(line, sizeof(line), fp) && node_idx < NUM_NODES) {
        trim_whitespace(line);
        if (strlen(line) == 0) continue;
        
        double values[4];
        parse_double_array(line, values, 4);
        mesh->coords[node_idx][0] = values[0];
        mesh->coords[node_idx][1] = values[1];
        mesh->coords[node_idx][2] = values[2];
        node_idx++;
    }
    
    fclose(fp);
    return 0;
}

static int load_connectivity(const char *filename, Connectivity *conn) {
    FILE *fp = fopen(filename, "r");
    if (!fp) {
        fprintf(stderr, "Cannot open %s\n", filename);
        return -1;
    }
    
    char line[1024];
    int elem_idx = 0;
    while (fgets(line, sizeof(line), fp) && elem_idx < NUM_ELEMENTS) {
        trim_whitespace(line);
        if (strlen(line) == 0) continue;
        
        int values[3];
        parse_int_array(line, values, 3);
        conn->elements[elem_idx][0] = values[0];
        conn->elements[elem_idx][1] = values[1];
        conn->elements[elem_idx][2] = values[2];
        elem_idx++;
    }
    
    fclose(fp);
    return 0;
}

static int load_field(const char *filename, Field *field) {
    FILE *fp = fopen(filename, "r");
    if (!fp) {
        fprintf(stderr, "Cannot open %s\n", filename);
        return -1;
    }
    
    char line[4096];
    int node_idx = 0;
    while (fgets(line, sizeof(line), fp) && node_idx < NUM_NODES) {
        trim_whitespace(line);
        if (strlen(line) == 0) continue;
        
        parse_double_array(line, field->values[node_idx], NUM_TIME_STEPS);
        node_idx++;
    }
    
    fclose(fp);
    return 0;
}

static void init_camera(Camera *cam) {
    cam->width = WIDTH;
    cam->height = HEIGHT;
    cam->pixel_size[0] = 5.3e-6;
    cam->pixel_size[1] = 5.3e-6;
    cam->focal_length = 50.0e-3;
    cam->fov_length[0] = 0.012276279441628828;
    cam->fov_length[1] = 0.01803150343436195;
    cam->image_dist = 0.4632558279859935;
    
    cam->cam_to_world = (Mat4){{
        {8.660e-1, 8.682e-2, -4.924e-1, 0.0},
        {0.000e0, 9.848e-1, 1.736e-1, 0.0},
        {5.000e-1, -1.504e-1, 8.529e-1, 0.0},
        {0.0, 0.0, 0.0, 1.0}
    }};
    
    cam->world_to_cam = (Mat4){{
        {8.660e-1, -0.000e0, 5.000e-1, 0.0},
        {8.682e-2, 9.848e-1, -1.504e-1, 0.0},
        {-4.924e-1, 1.736e-1, 8.529e-1, 0.0},
        {0.0, 0.0, 0.0, 1.0}
    }};
    
    cam->cam_pos = (Vec3){-2.231e-1, 8.794e-2, 3.976e-1};
    cam->roi_center = (Vec3){5.000e-3, 7.500e-3, 2.500e-3};
}

static Vec3 apply_displacement(Vec3 pos, Field *field_x, Field *field_y, Field *field_z, int node_idx) {
    double dx = field_x->values[node_idx][FRAME_INDEX];
    double dy = field_y->values[node_idx][FRAME_INDEX];
    double dz = field_z->values[node_idx][FRAME_INDEX];
    return (Vec3){pos.x + dx, pos.y + dy, pos.z + dz};
}

static Vec3 world_to_image(Camera *cam, Vec3 world_pos) {
    Vec3 rel_pos = vec3_sub(world_pos, cam->cam_pos);
    
    Vec3 cam_coord_3d;
    cam_coord_3d.x = cam->world_to_cam.m[0][0] * rel_pos.x + cam->world_to_cam.m[0][1] * rel_pos.y + cam->world_to_cam.m[0][2] * rel_pos.z;
    cam_coord_3d.y = cam->world_to_cam.m[1][0] * rel_pos.x + cam->world_to_cam.m[1][1] * rel_pos.y + cam->world_to_cam.m[1][2] * rel_pos.z;
    cam_coord_3d.z = cam->world_to_cam.m[2][0] * rel_pos.x + cam->world_to_cam.m[2][1] * rel_pos.y + cam->world_to_cam.m[2][2] * rel_pos.z;
    
    double x_img = cam_coord_3d.x / (-cam_coord_3d.z) * cam->focal_length;
    double y_img = cam_coord_3d.y / (-cam_coord_3d.z) * cam->focal_length;
    
    double u = x_img / cam->pixel_size[0] + (cam->width / 2.0);
    double v = y_img / cam->pixel_size[1] + (cam->height / 2.0);
    
    return (Vec3){u, v, -cam_coord_3d.z};
}

static int point_in_triangle(Vec2 p, Vec2 v0, Vec2 v1, Vec2 v2) {
    double d00 = (v0.x - v2.x) * (v0.x - v2.x) + (v0.y - v2.y) * (v0.y - v2.y);
    double d01 = (v0.x - v2.x) * (v1.x - v2.x) + (v0.y - v2.y) * (v1.y - v2.y);
    double d11 = (v1.x - v2.x) * (v1.x - v2.x) + (v1.y - v2.y) * (v1.y - v2.y);
    double d20 = (p.x - v2.x) * (v0.x - v2.x) + (p.y - v2.y) * (v0.y - v2.y);
    double d21 = (p.x - v2.x) * (v1.x - v2.x) + (p.y - v2.y) * (v1.y - v2.y);
    
    double denom = d00 * d11 - d01 * d01;
    if (fabs(denom) < 1e-12) return 0;
    
    double v = (d11 * d20 - d01 * d21) / denom;
    double w = (d00 * d21 - d01 * d20) / denom;
    double u = 1.0 - v - w;
    
    return (u >= 0.0 && v >= 0.0 && w >= 0.0);
}

static double edge_function(Vec2 a, Vec2 b, Vec2 c) {
    return (c.x - a.x) * (b.y - a.y) - (c.y - a.y) * (b.x - a.x);
}

static void barycentric_coords(Vec2 p, Vec2 v0, Vec2 v1, Vec2 v2, double *u, double *v, double *w) {
    double denom = edge_function(v0, v1, v2);
    if (fabs(denom) < 1e-12) {
        *u = *v = *w = 0.0;
        return;
    }
    *u = edge_function(v1, v2, p) / denom;
    *v = edge_function(v2, v0, p) / denom;
    *w = 1.0 - *u - *v;
}

static void render_triangle(double *z_buffer, double *color_buffer,
                            int width, int height,
                            Vec2 v0, Vec2 v1, Vec2 v2,
                            double z0, double z1, double z2,
                            double c0, double c1, double c2) {
    int min_x = (int)floor(fmin(fmin(v0.x, v1.x), v2.x));
    int max_x = (int)ceil(fmax(fmax(v0.x, v1.x), v2.x));
    int min_y = (int)floor(fmin(fmin(v0.y, v1.y), v2.y));
    int max_y = (int)ceil(fmax(fmax(v0.y, v1.y), v2.y));
    
    min_x = fmax(0, min_x);
    max_x = fmin(width - 1, max_x);
    min_y = fmax(0, min_y);
    max_y = fmin(height - 1, max_y);
    
    double aa_offsets[4][2] = {
        {0.25, 0.25},
        {0.25, 0.75},
        {0.75, 0.25},
        {0.75, 0.75}
    };
    
    min_x = fmax(0, min_x);
    max_x = fmin(width - 1, max_x);
    min_y = fmax(0, min_y);
    max_y = fmin(height - 1, max_y);
    
    for (int y = min_y; y <= max_y; y++) {
        for (int x = min_x; x <= max_x; x++) {
            double total_color = 0.0;
            int sample_count = 0;
            double closest_z = 1e100;
            
            for (int s = 0; s < AA_SAMPLES; s++) {
                double px = x + aa_offsets[s][0];
                double py = y + aa_offsets[s][1];
                Vec2 p = (Vec2){px, py};
                
                double area = edge_function(v0, v1, v2);
                if (fabs(area) < 1e-12) continue;
                
                double w0 = edge_function(v1, v2, p) / area;
                double w1 = edge_function(v2, v0, p) / area;
                double w2 = edge_function(v0, v1, p) / area;
                
                if (w0 >= 0.0 && w1 >= 0.0 && w2 >= 0.0) {
                    double z = w0 * z0 + w1 * z1 + w2 * z2;
                    double c = w0 * c0 + w1 * c1 + w2 * c2;
                    
                    total_color += c;
                    sample_count++;
                    if (z < closest_z) {
                        closest_z = z;
                    }
                }
            }
            
            if (sample_count > 0) {
                int idx = y * width + x;
                if (closest_z < z_buffer[idx]) {
                    z_buffer[idx] = closest_z;
                    color_buffer[idx] = total_color / (double)sample_count;
                }
            }
        }
    }
}

static void render_mesh(Mesh *mesh, Connectivity *conn, 
                        Field *field_x, Field *field_y, Field *field_z,
                        Camera *cam, double *z_buffer, double *color_buffer, int field_idx) {
    Field *field;
    if (field_idx == 0) field = field_x;
    else if (field_idx == 1) field = field_y;
    else field = field_z;
    
    for (int e = 0; e < NUM_ELEMENTS; e++) {
        int i0 = conn->elements[e][0];
        int i1 = conn->elements[e][1];
        int i2 = conn->elements[e][2];
        
        Vec3 p0 = {mesh->coords[i0][0], mesh->coords[i0][1], mesh->coords[i0][2]};
        Vec3 p1 = {mesh->coords[i1][0], mesh->coords[i1][1], mesh->coords[i1][2]};
        Vec3 p2 = {mesh->coords[i2][0], mesh->coords[i2][1], mesh->coords[i2][2]};
        
        p0 = apply_displacement(p0, field_x, field_y, field_z, i0);
        p1 = apply_displacement(p1, field_x, field_y, field_z, i1);
        p2 = apply_displacement(p2, field_x, field_y, field_z, i2);
        
        Vec3 screen0 = world_to_image(cam, p0);
        Vec3 screen1 = world_to_image(cam, p1);
        Vec3 screen2 = world_to_image(cam, p2);
        
        if (screen0.z <= 0.0 || screen1.z <= 0.0 || screen2.z <= 0.0) {
            continue;
        }
        
        double area = edge_function((Vec2){screen0.x, screen0.y}, 
                                    (Vec2){screen1.x, screen1.y}, 
                                    (Vec2){screen2.x, screen2.y});
        if (area > 0.0) {
            continue;
        }
        
        Vec2 v0 = {screen0.x, screen0.y};
        Vec2 v1 = {screen1.x, screen1.y};
        Vec2 v2 = {screen2.x, screen2.y};
        
        double c0 = field->values[i0][FRAME_INDEX];
        double c1 = field->values[i1][FRAME_INDEX];
        double c2 = field->values[i2][FRAME_INDEX];
        
        render_triangle(z_buffer, color_buffer, cam->width, cam->height,
                        v0, v1, v2,
                        screen0.z, screen1.z, screen2.z,
                        c0, c1, c2);
    }
}

static void save_ppm(const char *filename, double *buffer, int width, int height) {
    FILE *fp = fopen(filename, "w");
    if (!fp) {
        fprintf(stderr, "Cannot open %s for writing\n", filename);
        return;
    }
    
    double min_val = 1e100;
    double max_val = -1e100;
    for (int i = 0; i < width * height; i++) {
        if (buffer[i] < min_val && buffer[i] < 1e99) min_val = buffer[i];
        if (buffer[i] > max_val && buffer[i] < 1e99) max_val = buffer[i];
    }
    
    double range = max_val - min_val;
    if (range < 1e-12) range = 1.0;
    
    fprintf(fp, "P3\n%d %d\n255\n", width, height);
    
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int idx = y * width + x;
            double val = buffer[idx];
            if (val > 1e99) {
                val = 0.0;
            } else {
                val = (val - min_val) / range * 255.0;
            }
            int ival = (int)(val + 0.5);
            ival = fmax(0, fmin(255, ival));
            fprintf(fp, "%d %d %d", ival, ival, ival);
            if (x < width - 1 || y < height - 1) fprintf(fp, "\n");
        }
    }
    
    fclose(fp);
}

static void save_csv(const char *filename, double *buffer, int width, int height) {
    FILE *fp = fopen(filename, "w");
    if (!fp) {
        fprintf(stderr, "Cannot open %s for writing\n", filename);
        return;
    }
    
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int idx = y * width + x;
            double val = buffer[idx];
            if (val > 1e99) val = 0.0;
            if (val == 0.0) {
                fprintf(fp, "0");
            } else {
                fprintf(fp, "%.6e", val);
            }
            fprintf(fp, ",");
        }
        fprintf(fp, "\n");
    }
    
    fclose(fp);
}

int main(int argc, char **argv) {
    Mesh mesh;
    Connectivity conn;
    Field field_x, field_y, field_z;
    Camera cam;
    
    printf("Loading mesh and field data...\n");
    
    if (load_mesh("../input-data/coords.csv", &mesh) != 0) return 1;
    if (load_connectivity("../input-data/connectivity.csv", &conn) != 0) return 1;
    if (load_field("../input-data/field_disp_x.csv", &field_x) != 0) return 1;
    if (load_field("../input-data/field_disp_y.csv", &field_y) != 0) return 1;
    if (load_field("../input-data/field_disp_z.csv", &field_z) != 0) return 1;
    
    printf("Initializing camera...\n");
    init_camera(&cam);
    
    int width = cam.width;
    int height = cam.height;
    int num_pixels = width * height;
    
    printf("Rendering field 0 (disp_x)...\n");
    double *z_buffer_x = malloc(num_pixels * sizeof(double));
    double *color_buffer_x = malloc(num_pixels * sizeof(double));
    for (int i = 0; i < num_pixels; i++) {
        z_buffer_x[i] = 1e100;
        color_buffer_x[i] = 0.0;
    }
    render_mesh(&mesh, &conn, &field_x, &field_y, &field_z, &cam, z_buffer_x, color_buffer_x, 0);
    save_ppm("raster-output/raster_one_field0_frame8.ppm", color_buffer_x, width, height);
    save_csv("raster-output/raster_one_field0_frame8.csv", color_buffer_x, width, height);
    free(z_buffer_x);
    free(color_buffer_x);
    
    printf("Rendering field 1 (disp_y)...\n");
    double *z_buffer_y = malloc(num_pixels * sizeof(double));
    double *color_buffer_y = malloc(num_pixels * sizeof(double));
    for (int i = 0; i < num_pixels; i++) {
        z_buffer_y[i] = 1e100;
        color_buffer_y[i] = 0.0;
    }
    render_mesh(&mesh, &conn, &field_x, &field_y, &field_z, &cam, z_buffer_y, color_buffer_y, 1);
    save_ppm("raster-output/raster_one_field1_frame8.ppm", color_buffer_y, width, height);
    save_csv("raster-output/raster_one_field1_frame8.csv", color_buffer_y, width, height);
    free(z_buffer_y);
    free(color_buffer_y);
    
    printf("Rendering field 2 (disp_z)...\n");
    double *z_buffer_z = malloc(num_pixels * sizeof(double));
    double *color_buffer_z = malloc(num_pixels * sizeof(double));
    for (int i = 0; i < num_pixels; i++) {
        z_buffer_z[i] = 1e100;
        color_buffer_z[i] = 0.0;
    }
    render_mesh(&mesh, &conn, &field_x, &field_y, &field_z, &cam, z_buffer_z, color_buffer_z, 2);
    save_ppm("raster-output/raster_one_field2_frame8.ppm", color_buffer_z, width, height);
    save_csv("raster-output/raster_one_field2_frame8.csv", color_buffer_z, width, height);
    free(z_buffer_z);
    free(color_buffer_z);
    
    printf("Done!\n");
    return 0;
}
