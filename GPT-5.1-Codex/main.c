#include <errno.h>
#include <float.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>

#define IMAGE_WIDTH 250
#define IMAGE_HEIGHT 400
#define SUBSAMPLE_COUNT 4
#define NODE_COUNT 24
#define TRI_COUNT 44
#define FIELD_COUNT 3
#define TIMESTEPS 9
#define TARGET_FRAME 8

#define INPUT_DIR "../input-data"
#define OUTPUT_DIR "./raster-output"

typedef struct {
    double x;
    double y;
    double z;
} Vec3;

typedef struct {
    double m[3][3];
} Mat3;

typedef struct {
    double x;
    double y;
    double depth;
    double inv_z;
    double value_over_z;
} ProjectedVertex;

static const double kSampleOffsets[SUBSAMPLE_COUNT][2] = {
    {0.25, 0.25},
    {0.75, 0.25},
    {0.25, 0.75},
    {0.75, 0.75},
};

static const double kPixelSizeX = 5.3e-6;
static const double kPixelSizeY = 5.3e-6;
static const double kFocalLength = 50.0e-3;

static const Mat3 kWorldToCam = {
    .m = {
        {8.660e-1, -0.000e0, 5.000e-1},
        {8.682e-2, 9.848e-1, -1.504e-1},
        {-4.924e-1, 1.736e-1, 8.529e-1},
    },
};

static const Vec3 kCameraPosition = {
    -2.231e-1,
    8.794e-2,
    3.976e-1,
};

static double elapsed_ms(struct timespec start, struct timespec end) {
    double seconds = (double)(end.tv_sec - start.tv_sec);
    seconds += (double)(end.tv_nsec - start.tv_nsec) * 1e-9;
    return seconds * 1000.0;
}

static Vec3 vec3_sub(Vec3 a, Vec3 b) {
    Vec3 r = {a.x - b.x, a.y - b.y, a.z - b.z};
    return r;
}

static Vec3 mat3_mul_vec3(const Mat3 *m, Vec3 v) {
    Vec3 out;
    out.x = m->m[0][0] * v.x + m->m[0][1] * v.y + m->m[0][2] * v.z;
    out.y = m->m[1][0] * v.x + m->m[1][1] * v.y + m->m[1][2] * v.z;
    out.z = m->m[2][0] * v.x + m->m[2][1] * v.y + m->m[2][2] * v.z;
    return out;
}

static double edge_func(double ax, double ay, double bx, double by, double px, double py) {
    return (px - ax) * (by - ay) - (py - ay) * (bx - ax);
}

static bool project_vertex(const Vec3 *world, double value, ProjectedVertex *out) {
    Vec3 rel = vec3_sub(*world, kCameraPosition);
    Vec3 cam = mat3_mul_vec3(&kWorldToCam, rel);
    if (cam.z >= -1e-9) {
        return false;
    }
    double inv_z = -1.0 / cam.z;
    double scale = kFocalLength * inv_z;
    double cx = (double)IMAGE_WIDTH * 0.5;
    double cy = (double)IMAGE_HEIGHT * 0.5;
    out->x = (cam.x * scale) / kPixelSizeX + cx;
    out->y = cy - (cam.y * scale) / kPixelSizeY;
    out->depth = -cam.z;
    out->inv_z = inv_z;
    out->value_over_z = value * inv_z;
    return true;
}

static bool ensure_output_dir(void) {
    struct stat st;
    if (stat(OUTPUT_DIR, &st) == 0) {
        return S_ISDIR(st.st_mode);
    }
    if (errno != ENOENT) {
        perror("stat output dir");
        return false;
    }
    if (mkdir(OUTPUT_DIR, 0755) != 0) {
        perror("mkdir output dir");
        return false;
    }
    return true;
}

static bool read_csv_doubles(const char *path, double *data, size_t rows, size_t cols) {
    FILE *f = fopen(path, "r");
    if (!f) {
        perror(path);
        return false;
    }
    char *line = NULL;
    size_t cap = 0;
    for (size_t r = 0; r < rows; ++r) {
        ssize_t len = getline(&line, &cap, f);
        if (len < 0) {
            fprintf(stderr, "Unexpected EOF in %s at row %zu\n", path, r);
            free(line);
            fclose(f);
            return false;
        }
        size_t c = 0;
        char *ctx = NULL;
        char *tok = strtok_r(line, ",\n\r", &ctx);
        while (tok && c < cols) {
            data[r * cols + c] = strtod(tok, NULL);
            ++c;
            tok = strtok_r(NULL, ",\n\r", &ctx);
        }
        if (c != cols) {
            fprintf(stderr, "Row %zu in %s has %zu columns, expected %zu\n", r, path, c, cols);
            free(line);
            fclose(f);
            return false;
        }
    }
    free(line);
    fclose(f);
    return true;
}

static bool load_coords(Vec3 *coords) {
    double raw[NODE_COUNT * 4];
    char path[256];
    snprintf(path, sizeof(path), "%s/coords.csv", INPUT_DIR);
    if (!read_csv_doubles(path, raw, NODE_COUNT, 4)) {
        return false;
    }
    for (size_t i = 0; i < NODE_COUNT; ++i) {
        coords[i].x = raw[i * 4 + 0];
        coords[i].y = raw[i * 4 + 1];
        coords[i].z = raw[i * 4 + 2];
    }
    return true;
}

static bool load_connectivity(int (*tris)[3]) {
    double raw[TRI_COUNT * 3];
    char path[256];
    snprintf(path, sizeof(path), "%s/connectivity.csv", INPUT_DIR);
    if (!read_csv_doubles(path, raw, TRI_COUNT, 3)) {
        return false;
    }
    for (size_t i = 0; i < TRI_COUNT; ++i) {
        for (size_t j = 0; j < 3; ++j) {
            int idx = (int)llround(raw[i * 3 + j]);
            if (idx < 0 || idx >= NODE_COUNT) {
                fprintf(stderr, "Connectivity index %d out of range\n", idx);
                return false;
            }
            tris[i][j] = idx;
        }
    }
    return true;
}

static bool load_field(const char *name, double *out_values) {
    double raw[NODE_COUNT * TIMESTEPS];
    char path[256];
    snprintf(path, sizeof(path), "%s/%s", INPUT_DIR, name);
    if (!read_csv_doubles(path, raw, NODE_COUNT, TIMESTEPS)) {
        return false;
    }
    for (size_t i = 0; i < NODE_COUNT; ++i) {
        out_values[i] = raw[i * TIMESTEPS + TARGET_FRAME];
    }
    return true;
}

static void finalize_image(const double *sample_values, const double *sample_depths, double *image) {
    size_t pixels = (size_t)IMAGE_WIDTH * IMAGE_HEIGHT;
    for (size_t p = 0; p < pixels; ++p) {
        double accum = 0.0;
        for (int s = 0; s < SUBSAMPLE_COUNT; ++s) {
            size_t idx = p * SUBSAMPLE_COUNT + s;
            if (sample_depths[idx] < DBL_MAX) {
                accum += sample_values[idx];
            }
        }
        image[p] = accum / (double)SUBSAMPLE_COUNT;
    }
}

static void write_csv(const char *path, const double *image) {
    FILE *f = fopen(path, "w");
    if (!f) {
        perror(path);
        exit(1);
    }
    for (int y = 0; y < IMAGE_HEIGHT; ++y) {
        for (int x = 0; x < IMAGE_WIDTH; ++x) {
            size_t idx = (size_t)y * IMAGE_WIDTH + x;
            fprintf(f, "%.15g", image[idx]);
            if (x + 1 < IMAGE_WIDTH) {
                fputc(',', f);
            }
        }
        fputc('\n', f);
    }
    fclose(f);
}

static void write_ppm(const char *path, const double *image) {
    double min_v = DBL_MAX;
    double max_v = -DBL_MAX;
    size_t pixels = (size_t)IMAGE_WIDTH * IMAGE_HEIGHT;
    for (size_t i = 0; i < pixels; ++i) {
        if (image[i] < min_v) min_v = image[i];
        if (image[i] > max_v) max_v = image[i];
    }
    double range = max_v - min_v;
    FILE *f = fopen(path, "w");
    if (!f) {
        perror(path);
        exit(1);
    }
    fprintf(f, "P3\n%d %d\n255\n", IMAGE_WIDTH, IMAGE_HEIGHT);
    for (int y = 0; y < IMAGE_HEIGHT; ++y) {
        for (int x = 0; x < IMAGE_WIDTH; ++x) {
            size_t idx = (size_t)y * IMAGE_WIDTH + x;
            double val = image[idx];
            double scaled = (range > 0.0) ? ((val - min_v) / range) : 0.0;
            if (scaled < 0.0) scaled = 0.0;
            if (scaled > 1.0) scaled = 1.0;
            int byte = (int)lround(scaled * 255.0);
            fprintf(f, "%d %d %d", byte, byte, byte);
            if (x + 1 < IMAGE_WIDTH) {
                fputc(' ', f);
            }
        }
        fputc('\n', f);
    }
    fclose(f);
}

static double *render_field(const Vec3 *coords, const int (*tris)[3], const double *field_values) {
    size_t pixels = (size_t)IMAGE_WIDTH * IMAGE_HEIGHT;
    double *sample_values = calloc(pixels * SUBSAMPLE_COUNT, sizeof(double));
    double *sample_depths = malloc(pixels * SUBSAMPLE_COUNT * sizeof(double));
    if (!sample_values || !sample_depths) {
        fprintf(stderr, "Failed to allocate buffers\n");
        exit(1);
    }
    for (size_t i = 0; i < pixels * SUBSAMPLE_COUNT; ++i) {
        sample_depths[i] = DBL_MAX;
    }

    for (int t = 0; t < TRI_COUNT; ++t) {
        ProjectedVertex pv[3];
        bool ok = true;
        for (int v = 0; v < 3; ++v) {
            int idx = tris[t][v];
            double val = field_values[idx];
            if (!project_vertex(&coords[idx], val, &pv[v])) {
                ok = false;
                break;
            }
        }
        if (!ok) {
            continue;
        }
        double area = edge_func(pv[0].x, pv[0].y, pv[1].x, pv[1].y, pv[2].x, pv[2].y);
        if (fabs(area) < 1e-20) {
            continue;
        }
        double min_x = fmin(pv[0].x, fmin(pv[1].x, pv[2].x));
        double max_x = fmax(pv[0].x, fmax(pv[1].x, pv[2].x));
        double min_y = fmin(pv[0].y, fmin(pv[1].y, pv[2].y));
        double max_y = fmax(pv[0].y, fmax(pv[1].y, pv[2].y));
        int x0 = (int)floor(min_x - 1.0);
        int x1 = (int)ceil(max_x + 1.0);
        int y0 = (int)floor(min_y - 1.0);
        int y1 = (int)ceil(max_y + 1.0);
        if (x0 < 0) x0 = 0;
        if (y0 < 0) y0 = 0;
        if (x1 >= IMAGE_WIDTH) x1 = IMAGE_WIDTH - 1;
        if (y1 >= IMAGE_HEIGHT) y1 = IMAGE_HEIGHT - 1;

        for (int py = y0; py <= y1; ++py) {
            for (int px = x0; px <= x1; ++px) {
                size_t pixel_index = ((size_t)py * IMAGE_WIDTH + px) * SUBSAMPLE_COUNT;
                for (int s = 0; s < SUBSAMPLE_COUNT; ++s) {
                    double sx = (double)px + kSampleOffsets[s][0];
                    double sy = (double)py + kSampleOffsets[s][1];
                    double w0 = edge_func(pv[1].x, pv[1].y, pv[2].x, pv[2].y, sx, sy);
                    double w1 = edge_func(pv[2].x, pv[2].y, pv[0].x, pv[0].y, sx, sy);
                    double w2 = edge_func(pv[0].x, pv[0].y, pv[1].x, pv[1].y, sx, sy);
                    bool has_pos = (w0 >= 0.0) && (w1 >= 0.0) && (w2 >= 0.0);
                    bool has_neg = (w0 <= 0.0) && (w1 <= 0.0) && (w2 <= 0.0);
                    if (!(has_pos || has_neg)) {
                        continue;
                    }
                    w0 /= area;
                    w1 /= area;
                    w2 /= area;
                    double depth = w0 * pv[0].depth + w1 * pv[1].depth + w2 * pv[2].depth;
                    size_t sample_idx = pixel_index + s;
                    if (depth >= sample_depths[sample_idx]) {
                        continue;
                    }
                    double denom = w0 * pv[0].inv_z + w1 * pv[1].inv_z + w2 * pv[2].inv_z;
                    if (denom <= 0.0) {
                        continue;
                    }
                    double numer = w0 * pv[0].value_over_z + w1 * pv[1].value_over_z + w2 * pv[2].value_over_z;
                    double value = numer / denom;
                    sample_depths[sample_idx] = depth;
                    sample_values[sample_idx] = value;
                }
            }
        }
    }

    double *image = calloc(pixels, sizeof(double));
    if (!image) {
        fprintf(stderr, "Failed to allocate image buffer\n");
        exit(1);
    }
    finalize_image(sample_values, sample_depths, image);

    free(sample_values);
    free(sample_depths);

    return image;
}

static void save_field_outputs(const char *basename, const double *image) {
    char csv_path[256];
    char ppm_path[256];
    snprintf(csv_path, sizeof(csv_path), "%s/%s.csv", OUTPUT_DIR, basename);
    snprintf(ppm_path, sizeof(ppm_path), "%s/%s.ppm", OUTPUT_DIR, basename);
    write_csv(csv_path, image);
    write_ppm(ppm_path, image);
}

int main(void) {
    if (!ensure_output_dir()) {
        return 1;
    }

    Vec3 coords[NODE_COUNT];
    int tris[TRI_COUNT][3];
    double fields[FIELD_COUNT][NODE_COUNT];

    if (!load_coords(coords)) return 1;
    if (!load_connectivity(tris)) return 1;
    if (!load_field("field_disp_x.csv", fields[0])) return 1;
    if (!load_field("field_disp_y.csv", fields[1])) return 1;
    if (!load_field("field_disp_z.csv", fields[2])) return 1;

    const char *names[FIELD_COUNT] = {
        "raster_one_field0_frame8",
        "raster_one_field1_frame8",
        "raster_one_field2_frame8",
    };

    double *rendered_images[FIELD_COUNT] = {0};
    double render_times_ms[FIELD_COUNT] = {0};
    double save_times_ms[FIELD_COUNT] = {0};

    for (int i = 0; i < FIELD_COUNT; ++i) {
        struct timespec render_start;
        struct timespec render_end;
        clock_gettime(CLOCK_MONOTONIC, &render_start);
        rendered_images[i] = render_field(coords, tris, fields[i]);
        clock_gettime(CLOCK_MONOTONIC, &render_end);
        render_times_ms[i] = elapsed_ms(render_start, render_end);
    }

    for (int i = 0; i < FIELD_COUNT; ++i) {
        struct timespec save_start;
        struct timespec save_end;
        clock_gettime(CLOCK_MONOTONIC, &save_start);
        save_field_outputs(names[i], rendered_images[i]);
        clock_gettime(CLOCK_MONOTONIC, &save_end);
        save_times_ms[i] = elapsed_ms(save_start, save_end);
        free(rendered_images[i]);
    }

    double total_render = 0.0;
    double total_save = 0.0;
    printf("\nTiming summary (ms):\n");
    printf("%-28s %12s %12s\n", "Field", "Render", "Save");
    for (int i = 0; i < FIELD_COUNT; ++i) {
        printf("%-28s %12.3f %12.3f\n", names[i], render_times_ms[i], save_times_ms[i]);
        total_render += render_times_ms[i];
        total_save += save_times_ms[i];
    }
    printf("%-28s %12.3f %12.3f\n", "TOTAL", total_render, total_save);

    return 0;
}
