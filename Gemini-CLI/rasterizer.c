#include "rasterizer.h"
#include <stdlib.h>
#include <float.h>

void rasterizer_init(Rasterizer* r, int width, int height) {
    r->width = width;
    r->height = height;
    r->value_buffer = (double*)malloc(width * height * sizeof(double));
    r->z_buffer = (double*)malloc(width * height * 4 * sizeof(double));
    r->sub_value_buffer = (double*)malloc(width * height * 4 * sizeof(double));
}

void rasterizer_clear(Rasterizer* r) {
    for (int i = 0; i < r->width * r->height; i++) {
        r->value_buffer[i] = 0.0;
    }
    for (int i = 0; i < r->width * r->height * 4; i++) {
        r->z_buffer[i] = DBL_MAX;
        r->sub_value_buffer[i] = 0.0;
    }
}

void rasterizer_free(Rasterizer* r) {
    free(r->value_buffer);
    free(r->z_buffer);
    free(r->sub_value_buffer);
}

// Edge function for barycentric coordinates
static double edge_func(double ax, double ay, double bx, double by, double cx, double cy) {
    return (cx - ax) * (by - ay) - (cy - ay) * (bx - ax);
}

void rasterizer_render(Rasterizer* r, const Camera* cam, const Mesh* mesh, const ScalarField* field) {
    rasterizer_clear(r);

    for (int t = 0; t < mesh->num_triangles; t++) {
        int i0 = mesh->indices[t * 3 + 0];
        int i1 = mesh->indices[t * 3 + 1];
        int i2 = mesh->indices[t * 3 + 2];

        Vec3 v0w = mesh->vertices[i0];
        Vec3 v1w = mesh->vertices[i1];
        Vec3 v2w = mesh->vertices[i2];

        double px0, py0, pz0;
        double px1, py1, pz1;
        double px2, py2, pz2;

        if (!camera_project(cam, v0w, &px0, &py0, &pz0)) continue;
        if (!camera_project(cam, v1w, &px1, &py1, &pz1)) continue;
        if (!camera_project(cam, v2w, &px2, &py2, &pz2)) continue;

        // Bounding box in pixels
        int min_x = (int)floor(min_double(px0, min_double(px1, px2)));
        int max_x = (int)ceil(max_double(px0, max_double(px1, px2)));
        int min_y = (int)floor(min_double(py0, min_double(py1, py2)));
        int max_y = (int)ceil(max_double(py0, max_double(py1, py2)));

        min_x = (int)max_double(0, min_x);
        max_x = (int)min_double(r->width - 1, max_x);
        min_y = (int)max_double(0, min_y);
        max_y = (int)min_double(r->height - 1, max_y);

        double area = edge_func(px0, py0, px1, py1, px2, py2);
        if (area == 0) continue;
        double inv_area = 1.0 / area;

        double f0 = field->values[i0];
        double f1 = field->values[i1];
        double f2 = field->values[i2];

        for (int y = min_y; y <= max_y; y++) {
            for (int x = min_x; x <= max_x; x++) {
                // 2x2 Sub-pixels
                for (int sy = 0; sy < 2; sy++) {
                    for (int sx = 0; sx < 2; sx++) {
                        double spx = (double)x + (sx + 0.5) * 0.5;
                        double spy = (double)y + (sy + 0.5) * 0.5;

                        double w0 = edge_func(px1, py1, px2, py2, spx, spy) * inv_area;
                        double w1 = edge_func(px2, py2, px0, py0, spx, spy) * inv_area;
                        double w2 = edge_func(px0, py0, px1, py1, spx, spy) * inv_area;

                        if (w0 >= 0 && w1 >= 0 && w2 >= 0) {
                            // Interpolate depth
                            // 1/Z is linear in screen space
                            double inv_z = w0 * (1.0 / pz0) + w1 * (1.0 / pz1) + w2 * (1.0 / pz2);
                            double z = 1.0 / inv_z;

                            int sub_idx = (y * r->width + x) * 4 + (sy * 2 + sx);
                            if (z < r->z_buffer[sub_idx]) {
                                r->z_buffer[sub_idx] = z;
                                // Perspective correct interpolation: (sum w_i * f_i / z_i) / (sum w_i / z_i)
                                double val = (w0 * f0 / pz0 + w1 * f1 / pz1 + w2 * f2 / pz2) * z;
                                r->sub_value_buffer[sub_idx] = val;
                            }
                        }
                    }
                }
            }
        }
    }

    // Average sub-pixels
    for (int i = 0; i < r->width * r->height; i++) {
        double sum = 0;
        for (int s = 0; s < 4; s++) {
            sum += r->sub_value_buffer[i * 4 + s];
        }
        r->value_buffer[i] = sum / 4.0;
    }
}
