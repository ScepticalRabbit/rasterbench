#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "math_lib.h"

#define WIDTH 400
#define HEIGHT 250
#define NUM_NODES 24
#define NUM_ELEMENTS 44
#define NUM_TIMESTEPS 9

typedef struct { double x, y; } Vec2;

typedef struct {
    Vec3 coords[NUM_NODES];
    int connectivity[NUM_ELEMENTS][3];
    double field_x[NUM_NODES][NUM_TIMESTEPS];
    double field_y[NUM_NODES][NUM_TIMESTEPS];
    double field_z[NUM_NODES][NUM_TIMESTEPS];
} MeshData;

void load_csv(const char* filename, double* data, int rows, int cols) {
    FILE* fp = fopen(filename, "r");
    if (!fp) {
        fprintf(stderr, "Failed to open %s\n", filename);
        exit(1);
    }
    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < cols; j++) {
            if (fscanf(fp, "%lf%*[, \n]", &data[i * cols + j]) != 1) {
                // Handle potential trailing commas or spaces
            }
        }
    }
    fclose(fp);
}

void load_connectivity(const char* filename, int data[NUM_ELEMENTS][3]) {
    FILE* fp = fopen(filename, "r");
    if (!fp) {
        fprintf(stderr, "Failed to open %s\n", filename);
        exit(1);
    }
    for (int i = 0; i < NUM_ELEMENTS; i++) {
        double v[3];
        if (fscanf(fp, "%lf,%lf,%lf\n", &v[0], &v[1], &v[2]) == 3) {
            data[i][0] = (int)v[0];
            data[i][1] = (int)v[1];
            data[i][2] = (int)v[2];
        }
    }
    fclose(fp);
}

int main() {
    MeshData mesh;
    double coords_raw[NUM_NODES * 4];
    load_csv("/home/lloydf/rasterbench-wd3/input-data/coords.csv", coords_raw, NUM_NODES, 4);
    for (int i = 0; i < NUM_NODES; i++) {
        mesh.coords[i] = (Vec3){coords_raw[i * 4 + 0], coords_raw[i * 4 + 1], coords_raw[i * 4 + 2]};
    }

    load_connectivity("/home/lloydf/rasterbench-wd3/input-data/connectivity.csv", mesh.connectivity);
    load_csv("/home/lloydf/rasterbench-wd3/input-data/field_disp_x.csv", (double*)mesh.field_x, NUM_NODES, NUM_TIMESTEPS);
    load_csv("/home/lloydf/rasterbench-wd3/input-data/field_disp_y.csv", (double*)mesh.field_y, NUM_NODES, NUM_TIMESTEPS);
    load_csv("/home/lloydf/rasterbench-wd3/input-data/field_disp_z.csv", (double*)mesh.field_z, NUM_NODES, NUM_TIMESTEPS);

    // Camera parameters
    double pixel_size = 5.3e-6;
    double focal_length = 50.0e-3;
    Vec3 cam_pos = {-2.231e-1, 8.794e-2, 3.976e-1};
    Mat3 world_to_cam = {{
        {8.660e-1, -0.000e0, 5.000e-1},
        {8.682e-2, 9.848e-1, -1.504e-1},
        {-4.924e-1, 1.736e-1, 8.529e-1}
    }};

    double* buffers[3];
    for(int f=0; f<3; f++) {
        buffers[f] = (double*)calloc(WIDTH * HEIGHT, sizeof(double));
    }

    // Rasterization logic will go here...
    // For each field (x, y, z)
    for (int field_idx = 0; field_idx < 3; field_idx++) {
        double* field_data;
        if (field_idx == 0) field_data = (double*)mesh.field_x;
        else if (field_idx == 1) field_data = (double*)mesh.field_y;
        else field_data = (double*)mesh.field_z;

        double* image = buffers[field_idx];
        double* z_buffer = (double*)malloc(WIDTH * HEIGHT * 4 * sizeof(double)); // 4x for 2x2 MSAA
        double* msaa_buffer = (double*)calloc(WIDTH * HEIGHT * 4, sizeof(double));
        
        for(int i=0; i<WIDTH*HEIGHT*4; i++) z_buffer[i] = 1e30;

        for (int e = 0; e < NUM_ELEMENTS; e++) {
            Vec3 v[3];
            double val[3];
            for (int i = 0; i < 3; i++) {
                int node_idx = mesh.connectivity[e][i];
                v[i] = mesh.coords[node_idx];
                val[i] = field_data[node_idx * NUM_TIMESTEPS + 8]; // Frame 8
            }

            // Transform to camera space
            Vec3 v_cam[3];
            for (int i = 0; i < 3; i++) {
                Vec3 rel = vec3_sub(v[i], cam_pos);
                v_cam[i] = mat3_mul_vec3(world_to_cam, rel);
            }

            // Camera parameters from instructions
            double image_dist = 0.4632558279859935;
            double fov_w = 0.01803150343436195;
            double fov_h = 0.012276279441628828;
            
            Vec2 p[3];
            double inv_z[3];
            double val_over_z[3];
            int skip = 0;
            for(int i=0; i<3; i++) {
                if(v_cam[i].z >= 0) { skip=1; break; }
                
                inv_z[i] = 1.0 / fabs(v_cam[i].z);
                val_over_z[i] = val[i] * inv_z[i];

                double px_world = (v_cam[i].x / fabs(v_cam[i].z)) * image_dist;
                double py_world = (v_cam[i].y / fabs(v_cam[i].z)) * image_dist;
                
                p[i].x = (px_world / fov_w + 0.5) * WIDTH;
                p[i].y = (0.5 - py_world / fov_h) * HEIGHT;
            }
            if(skip) continue;

            // Simple BBox rasterization with 2x2 MSAA
            int min_x = (int)fmax(0, floor(fmin(p[0].x, fmin(p[1].x, p[2].x))));
            int max_x = (int)fmin(WIDTH-1, ceil(fmax(p[0].x, fmax(p[1].x, p[2].x))));
            int min_y = (int)fmax(0, floor(fmin(p[0].y, fmin(p[1].y, p[2].y))));
            int max_y = (int)fmin(HEIGHT-1, ceil(fmax(p[0].y, fmax(p[1].y, p[2].y))));

            double area = (p[1].x - p[0].x) * (p[2].y - p[0].y) - (p[1].y - p[0].y) * (p[2].x - p[0].x);
            if (fabs(area) < 1e-12) continue;
            double inv_area = 1.0 / area;

            for (int y = min_y; y <= max_y; y++) {
                for (int x = min_x; x <= max_x; x++) {
                    for (int sy = 0; sy < 2; sy++) {
                        for (int sx = 0; sx < 2; sx++) {
                            double px = x + (sx + 0.5) * 0.5;
                            double py = y + (sy + 0.5) * 0.5;
                            
                            double w0 = ((p[1].x - px) * (p[2].y - py) - (p[1].y - py) * (p[2].x - px)) * inv_area;
                            double w1 = ((p[2].x - px) * (p[0].y - py) - (p[2].y - py) * (p[0].x - px)) * inv_area;
                            double w2 = 1.0 - w0 - w1;

                            if (w0 >= 0 && w1 >= 0 && w2 >= 0) {
                                // Perspective correct interpolation
                                double interp_inv_z = w0 * inv_z[0] + w1 * inv_z[1] + w2 * inv_z[2];
                                double z = 1.0 / interp_inv_z;
                                double interp_val = (w0 * val_over_z[0] + w1 * val_over_z[1] + w2 * val_over_z[2]) * z;

                                int msaa_idx = (y * WIDTH + x) * 4 + (sy * 2 + sx);
                                if (z < z_buffer[msaa_idx]) {
                                    z_buffer[msaa_idx] = z;
                                    msaa_buffer[msaa_idx] = interp_val;
                                }
                            }
                        }
                    }
                }
            }
        }

        // Resolve MSAA
        for (int i = 0; i < WIDTH * HEIGHT; i++) {
            image[i] = (msaa_buffer[i * 4 + 0] + msaa_buffer[i * 4 + 1] + 
                        msaa_buffer[i * 4 + 2] + msaa_buffer[i * 4 + 3]) / 4.0;
        }

        // Save CSV: 400 rows (X), 250 columns (Y)
        char csv_name[256];
        sprintf(csv_name, "/home/lloydf/rasterbench-wd3/Gemini-3-Flash-Med/raster-output/raster_one_field%d_frame8.csv", field_idx);
        FILE* csv_fp = fopen(csv_name, "w");
        for (int x = 0; x < WIDTH; x++) {
            for (int y = 0; y < HEIGHT; y++) {
                fprintf(csv_fp, "%.18g%s", image[y * WIDTH + x], (y == HEIGHT - 1 ? "" : ","));
            }
            fprintf(csv_fp, "\n");
        }
        fclose(csv_fp);

        // Save PPM
        double min_val = 1e30, max_val = -1e30;
        for (int i = 0; i < WIDTH * HEIGHT; i++) {
            if (image[i] < min_val) min_val = image[i];
            if (image[i] > max_val) max_val = image[i];
        }
        char ppm_name[256];
        sprintf(ppm_name, "/home/lloydf/rasterbench-wd3/Gemini-3-Flash-Med/raster-output/raster_one_field%d_frame8.ppm", field_idx);
        FILE* ppm_fp = fopen(ppm_name, "wb");
        fprintf(ppm_fp, "P6\n%d %d\n255\n", WIDTH, HEIGHT);
        for (int i = 0; i < WIDTH * HEIGHT; i++) {
            unsigned char c = (unsigned char)(255.0 * (image[i] - min_val) / (max_val - min_val + 1e-15));
            fputc(c, ppm_fp);
            fputc(c, ppm_fp);
            fputc(c, ppm_fp);
        }
        fclose(ppm_fp);

        free(z_buffer);
        free(msaa_buffer);
    }

    return 0;
}
