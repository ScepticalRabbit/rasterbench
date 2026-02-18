#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "math_lib.h"

#define NUM_NODES 24
#define NUM_ELEMENTS 44
#define NUM_TIMESTEPS 9
#define WIDTH 400
#define HEIGHT 250
#define SSAA 2

typedef struct {
    Vec3 coords[NUM_NODES];
    int connectivity[NUM_ELEMENTS][3];
    double fields[3][NUM_NODES][NUM_TIMESTEPS]; // 0:x, 1:y, 2:z
} Mesh;

void load_csv(const char* filename, double* data, int rows, int cols) {
    FILE* f = fopen(filename, "r");
    if (!f) { perror(filename); exit(1); }
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            if (fscanf(f, "%lf%*c", &data[i * cols + j]) == 0) break;
        }
    }
    fclose(f);
}

void load_mesh(Mesh* mesh) {
    // Coords: 24x4, but we only need first 3
    FILE* f = fopen("/home/lloydf/rasterbench-wd5/input-data/coords.csv", "r");
    for (int i = 0; i < NUM_NODES; i++) {
        double w;
        fscanf(f, "%lf,%lf,%lf,%lf", &mesh->coords[i].x, &mesh->coords[i].y, &mesh->coords[i].z, &w);
    }
    fclose(f);

    // Connectivity: 44x3
    f = fopen("/home/lloydf/rasterbench-wd5/input-data/connectivity.csv", "r");
    for (int i = 0; i < NUM_ELEMENTS; i++) {
        double n0, n1, n2;
        fscanf(f, "%lf,%lf,%lf", &n0, &n1, &n2);
        mesh->connectivity[i][0] = (int)n0;
        mesh->connectivity[i][1] = (int)n1;
        mesh->connectivity[i][2] = (int)n2;
    }
    fclose(f);

    load_csv("/home/lloydf/rasterbench-wd5/input-data/field_disp_x.csv", &mesh->fields[0][0][0], NUM_NODES, NUM_TIMESTEPS);
    load_csv("/home/lloydf/rasterbench-wd5/input-data/field_disp_y.csv", &mesh->fields[1][0][0], NUM_NODES, NUM_TIMESTEPS);
    load_csv("/home/lloydf/rasterbench-wd5/input-data/field_disp_z.csv", &mesh->fields[2][0][0], NUM_NODES, NUM_TIMESTEPS);
}

typedef struct {
    Vec3 pos;
    Mat3 world_to_cam;
    double focal_length;
    double pixel_size;
    double image_dist;
    double fov_leng[2];
} Camera;

Vec3 project(Camera cam, Vec3 world_pos) {
    Vec3 rel = vec3_sub(world_pos, cam.pos);
    Vec3 cam_pos = mat3_mul_vec3(cam.world_to_cam, rel);
    
    // x' = f * (x / z), y' = f * (y / z)
    // where f is image_dist.
    double x_img = cam_pos.x * (cam.image_dist / cam_pos.z);
    double y_img = cam_pos.y * (cam.image_dist / cam_pos.z);
    
    // Map from image plane to pixels
    // fov_leng = [height_m, width_m]
    // The center of the image is (0,0) in image plane.
    // x_pixel = (x_img / width_m + 0.5) * WIDTH
    // y_pixel = (0.5 - y_img / height_m) * HEIGHT
    double px = (x_img / cam.fov_leng[1] + 0.5) * WIDTH - 0.5;
    double py = (0.5 - y_img / cam.fov_leng[0]) * HEIGHT - 0.5;
    
    return (Vec3){px, py, cam_pos.z};
}

double edge_func(Vec3 a, Vec3 b, Vec3 c) {
    return (c.x - a.x) * (b.y - a.y) - (c.y - a.y) * (b.x - a.x);
}

void render_field(Mesh* mesh, Camera cam, int field_idx, double* buffer) {
    double* z_buffer = (double*)malloc(WIDTH * HEIGHT * SSAA * SSAA * sizeof(double));
    for (int i = 0; i < WIDTH * HEIGHT * SSAA * SSAA; i++) z_buffer[i] = 1e30;
    
    double* ssaa_buffer = (double*)malloc(WIDTH * HEIGHT * SSAA * SSAA * sizeof(double));
    memset(ssaa_buffer, 0, WIDTH * HEIGHT * SSAA * SSAA * sizeof(double));

    for (int i = 0; i < NUM_ELEMENTS; i++) {
        Vec3 v[3];
        double f[3];
        for (int j = 0; j < 3; j++) {
            int node_idx = mesh->connectivity[i][j];
            v[j] = project(cam, mesh->coords[node_idx]);
            f[j] = mesh->fields[field_idx][node_idx][8];
        }

        double min_vx = fmin(v[0].x, fmin(v[1].x, v[2].x));
        double max_vx = fmax(v[0].x, fmax(v[1].x, v[2].x));
        double min_vy = fmin(v[0].y, fmin(v[1].y, v[2].y));
        double max_vy = fmax(v[0].y, fmax(v[1].y, v[2].y));

        int min_x = (int)fmax(0, floor(min_vx * SSAA));
        int max_x = (int)fmin(WIDTH * SSAA - 1, ceil(max_vx * SSAA));
        int min_y = (int)fmax(0, floor(min_vy * SSAA));
        int max_y = (int)fmin(HEIGHT * SSAA - 1, ceil(max_vy * SSAA));

        double area = edge_func(v[0], v[1], v[2]);
        if (fabs(area) < 1e-12) continue;

        for (int y = min_y; y <= max_y; y++) {
            for (int x = min_x; x <= max_x; x++) {
                // Pixel center in SSAA grid
                Vec3 p = {(double)x / SSAA, (double)y / SSAA, 0};
                double w0 = edge_func(v[1], v[2], p) / area;
                double w1 = edge_func(v[2], v[0], p) / area;
                double w2 = edge_func(v[0], v[1], p) / area;

                if (w0 >= 0 && w1 >= 0 && w2 >= 0) {
                    double z = w0 * v[0].z + w1 * v[1].z + w2 * v[2].z;
                    int idx = y * WIDTH * SSAA + x;
                    if (z < z_buffer[idx]) {
                        z_buffer[idx] = z;
                        ssaa_buffer[idx] = w0 * f[0] + w1 * f[1] + w2 * f[2];
                    }
                }
            }
        }
    }

    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            double sum = 0;
            for (int sy = 0; sy < SSAA; sy++) {
                for (int sx = 0; sx < SSAA; sx++) {
                    sum += ssaa_buffer[(y * SSAA + sy) * WIDTH * SSAA + (x * SSAA + sx)];
                }
            }
            buffer[y * WIDTH + x] = sum / (SSAA * SSAA);
        }
    }

    free(z_buffer);
    free(ssaa_buffer);
}

void save_outputs(double* buffer, int field_idx) {
    char filename[256];
    sprintf(filename, "Gemini-3-Flash-Low/raster-output/raster_one_field%d_frame8.csv", field_idx);
    FILE* f = fopen(filename, "w");
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            fprintf(f, "%.18e%s", buffer[y * WIDTH + x], (x == WIDTH - 1) ? "" : ",");
        }
        fprintf(f, ",\n");
    }
    fclose(f);

    double min_v = 1e30, max_v = -1e30;
    for (int i = 0; i < WIDTH * HEIGHT; i++) {
        if (buffer[i] < min_v) min_v = buffer[i];
        if (buffer[i] > max_v) max_v = buffer[i];
    }

    sprintf(filename, "Gemini-3-Flash-Low/raster-output/raster_one_field%d_frame8.ppm", field_idx);
    f = fopen(filename, "wb");
    fprintf(f, "P6\n%d %d\n255\n", WIDTH, HEIGHT);
    for (int i = 0; i < WIDTH * HEIGHT; i++) {
        unsigned char val = (unsigned char)((buffer[i] - min_v) / (max_v - min_v) * 255.0);
        unsigned char pix[3] = {val, val, val};
        fwrite(pix, 1, 3, f);
    }
    fclose(f);
}

int main() {
    Mesh mesh;
    load_mesh(&mesh);

    Camera cam = {
        .pos = {-2.231e-1, 8.794e-2, 3.976e-1},
        .world_to_cam = {
            .m = {
                {8.660e-1, -0.000e0, 5.000e-1},
                {8.682e-2, 9.848e-1, -1.504e-1},
                {-4.924e-1, 1.736e-1, 8.529e-1}
            }
        },
        .focal_length = 50.0e-3,
        .pixel_size = 5.3e-6,
        .image_dist = 0.4632558279859935,
        .fov_leng = {0.012276279441628828, 0.01803150343436195}
    };

    double* buffer = (double*)malloc(WIDTH * HEIGHT * sizeof(double));
    for (int i = 0; i < 3; i++) {
        render_field(&mesh, cam, i, buffer);
        save_outputs(buffer, i);
    }
    free(buffer);

    return 0;
}
