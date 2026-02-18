#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <float.h>

#define NUM_NODES 24
#define NUM_ELEMENTS 44
#define NUM_TIMESTEPS 9
#define WIDTH 250
#define HEIGHT 400
#define SUBSAMPLE 2
#define SUB_WIDTH (WIDTH * SUBSAMPLE)
#define SUB_HEIGHT (HEIGHT * SUBSAMPLE)

// ============================================================================
// Math library
// ============================================================================

typedef struct {
    double x, y, z;
} Vec3;

typedef struct {
    double m[3][3];
} Mat3;

static inline Vec3 vec3_add(Vec3 a, Vec3 b) {
    return (Vec3){a.x + b.x, a.y + b.y, a.z + b.z};
}

static inline Vec3 vec3_sub(Vec3 a, Vec3 b) {
    return (Vec3){a.x - b.x, a.y - b.y, a.z - b.z};
}

static inline Vec3 vec3_scale(Vec3 v, double s) {
    return (Vec3){v.x * s, v.y * s, v.z * s};
}

static inline double vec3_dot(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

static inline Vec3 vec3_cross(Vec3 a, Vec3 b) {
    return (Vec3){
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

static inline Vec3 mat3_mul_vec3(Mat3 m, Vec3 v) {
    return (Vec3){
        m.m[0][0] * v.x + m.m[0][1] * v.y + m.m[0][2] * v.z,
        m.m[1][0] * v.x + m.m[1][1] * v.y + m.m[1][2] * v.z,
        m.m[2][0] * v.x + m.m[2][1] * v.y + m.m[2][2] * v.z
    };
}

// ============================================================================
// Camera structure
// ============================================================================

typedef struct {
    int pixels[2];
    double pixel_size[2];
    double focal_length;
    Mat3 cam_to_world;
    Mat3 world_to_cam;
    double fov_len[2];
    double image_dist;
    Vec3 cam_pos;
    Vec3 roi_center;
} Camera;

// ============================================================================
// Mesh structure
// ============================================================================

typedef struct {
    Vec3 nodes[NUM_NODES];
    int elements[NUM_ELEMENTS][3];
    double fields[3][NUM_NODES];
} Mesh;

// ============================================================================
// Image buffer
// ============================================================================

typedef struct {
    double *data;
    int width;
    int height;
} Image;

// ============================================================================
// CSV loading
// ============================================================================

int load_coords(const char *filename, Mesh *mesh) {
    FILE *fp = fopen(filename, "r");
    if (!fp) {
        fprintf(stderr, "Error: Cannot open %s\n", filename);
        return -1;
    }
    
    char line[256];
    int i = 0;
    while (fgets(line, sizeof(line), fp) && i < NUM_NODES) {
        double x, y, z, w;
        if (sscanf(line, "%lf,%lf,%lf,%lf", &x, &y, &z, &w) == 4) {
            mesh->nodes[i] = (Vec3){x, y, z};
            i++;
        }
    }
    fclose(fp);
    return (i == NUM_NODES) ? 0 : -1;
}

int load_connectivity(const char *filename, Mesh *mesh) {
    FILE *fp = fopen(filename, "r");
    if (!fp) {
        fprintf(stderr, "Error: Cannot open %s\n", filename);
        return -1;
    }
    
    char line[256];
    int i = 0;
    while (fgets(line, sizeof(line), fp) && i < NUM_ELEMENTS) {
        double n0, n1, n2;
        if (sscanf(line, "%lf,%lf,%lf", &n0, &n1, &n2) == 3) {
            mesh->elements[i][0] = (int)n0;
            mesh->elements[i][1] = (int)n1;
            mesh->elements[i][2] = (int)n2;
            i++;
        }
    }
    fclose(fp);
    return (i == NUM_ELEMENTS) ? 0 : -1;
}

int load_field(const char *filename, double *field) {
    FILE *fp = fopen(filename, "r");
    if (!fp) {
        fprintf(stderr, "Error: Cannot open %s\n", filename);
        return -1;
    }
    
    char line[2048];
    int i = 0;
    while (fgets(line, sizeof(line), fp) && i < NUM_NODES) {
        double values[9];
        char *p = line;
        int col = 0;
        while (*p && col < 9) {
            values[col] = strtod(p, &p);
            if (*p == ',') p++;
            col++;
        }
        field[i] = values[8];
        i++;
    }
    fclose(fp);
    return (i == NUM_NODES) ? 0 : -1;
}

// ============================================================================
// Camera setup
// ============================================================================

void init_camera(Camera *cam) {
    cam->pixels[0] = 250;
    cam->pixels[1] = 400;
    cam->pixel_size[0] = 5.3e-6;
    cam->pixel_size[1] = 5.3e-6;
    cam->focal_length = 50.0e-3;
    
    // Cam to world matrix (rotation part)
    cam->cam_to_world.m[0][0] = 8.660e-1;
    cam->cam_to_world.m[0][1] = 8.682e-2;
    cam->cam_to_world.m[0][2] = -4.924e-1;
    cam->cam_to_world.m[1][0] = 0.000e0;
    cam->cam_to_world.m[1][1] = 9.848e-1;
    cam->cam_to_world.m[1][2] = 1.736e-1;
    cam->cam_to_world.m[2][0] = 5.000e-1;
    cam->cam_to_world.m[2][1] = -1.504e-1;
    cam->cam_to_world.m[2][2] = 8.529e-1;
    
    // World to cam matrix (rotation part)
    cam->world_to_cam.m[0][0] = 8.660e-1;
    cam->world_to_cam.m[0][1] = -0.000e0;
    cam->world_to_cam.m[0][2] = 5.000e-1;
    cam->world_to_cam.m[1][0] = 8.682e-2;
    cam->world_to_cam.m[1][1] = 9.848e-1;
    cam->world_to_cam.m[1][2] = -1.504e-1;
    cam->world_to_cam.m[2][0] = -4.924e-1;
    cam->world_to_cam.m[2][1] = 1.736e-1;
    cam->world_to_cam.m[2][2] = 8.529e-1;
    
    cam->fov_len[0] = 0.012276279441628828;
    cam->fov_len[1] = 0.01803150343436195;
    cam->image_dist = 0.4632558279859935;
    
    cam->cam_pos = (Vec3){-2.231e-1, 8.794e-2, 3.976e-1};
    cam->roi_center = (Vec3){5.000e-3, 7.500e-3, 2.500e-3};
}

// ============================================================================
// Rasterisation
// ============================================================================

typedef struct {
    double x, y;  // Pixel coordinates
    double z;     // Camera space depth (positive = in front)
    double field;
} Vertex;

// Edge function for triangle rasterisation (2D cross product)
// Positive if point c is to the left of line from a to b
static inline double edge(double ax, double ay, double bx, double by, double cx, double cy) {
    return (cx - ax) * (by - ay) - (cy - ay) * (bx - ax);
}

void rasterise_triangle(Image *img, Vertex v0, Vertex v1, Vertex v2, int tri_idx) {
    // Check if all vertices are in front of camera
    if (v0.z <= 0 || v1.z <= 0 || v2.z <= 0) return;
    
    // Compute pixel-space bounding box
    double min_x = fmin(fmin(v0.x, v1.x), v2.x);
    double min_y = fmin(fmin(v0.y, v1.y), v2.y);
    double max_x = fmax(fmax(v0.x, v1.x), v2.x);
    double max_y = fmax(fmax(v0.y, v1.y), v2.y);
    
    // Convert to subsampled pixel coordinates
    int min_px = (int)floor(min_x * SUBSAMPLE);
    int min_py = (int)floor(min_y * SUBSAMPLE);
    int max_px = (int)ceil(max_x * SUBSAMPLE);
    int max_py = (int)ceil(max_y * SUBSAMPLE);
    
    static int debug_count = 0;
    if (debug_count < 2) {
        printf("  Rasterising triangle with vertices: (%.1f,%.1f) (%.1f,%.1f) (%.1f,%.1f)\n",
               v0.x, v0.y, v1.x, v1.y, v2.x, v2.y);
        printf("    Bounding box: min=(%.1f,%.1f) max=(%.1f,%.1f)\n", min_x, min_y, max_x, max_y);
        printf("    Subsampled bbox: min=(%d,%d) max=(%d,%d)\n", min_px, min_py, max_px, max_py);
        debug_count++;
    }
    
    // Clamp to image bounds
    if (min_px < 0) min_px = 0;
    if (min_py < 0) min_py = 0;
    if (max_px >= SUB_WIDTH) max_px = SUB_WIDTH - 1;
    if (max_py >= SUB_HEIGHT) max_py = SUB_HEIGHT - 1;
    
    // Triangle area in pixel space (for barycentric weights)
    double area = edge(v0.x, v0.y, v1.x, v1.y, v2.x, v2.y);
    double abs_area = fabs(area);
    if (area == 0) return;  // Degenerate only
    
    // Rasterise with 2x2 subsampling
    for (int py = min_py; py <= max_py; py++) {
        for (int px = min_px; px <= max_px; px++) {
            // Sample position at pixel center (convert back to pixel space)
            double sx = (px + 0.5) / SUBSAMPLE;
            double sy = (py + 0.5) / SUBSAMPLE;
            
            // Barycentric coordinates (un-normalized)
            double w0 = edge(v1.x, v1.y, v2.x, v2.y, sx, sy);
            double w1 = edge(v2.x, v2.y, v0.x, v0.y, sx, sy);
            double w2 = edge(v0.x, v0.y, v1.x, v1.y, sx, sy);
            
            // If all weights have same sign as area, point is inside triangle
            if ((w0 >= 0 || area < 0) && (w1 >= 0 || area < 0) && (w2 >= 0 || area < 0)) {
                // Normalize barycentric weights
                w0 /= area;
                w1 /= area;
                w2 /= area;
                
                // Simple linear interpolation (more stable for fields with large dynamic range)
                double field = w0 * v0.field + w1 * v1.field + w2 * v2.field;
                
                // Debug: track which triangle writes to cols 232-239
                int final_x = px / 2;  // After downsampling
                int final_y = py / 2;
                if (final_x >= 231 && final_x <= 238 && final_y >= 49 && final_y <= 50) {
                    printf("  Triangle %d writes to final[%d,%d]: field=%.6e, weights=(%.3f,%.3f,%.3f), vert_fields=(%.3e,%.3e,%.3e)\n",
                           tri_idx, final_x, final_y, field, w0, w1, w2, v0.field, v1.field, v2.field);
                }
                
                // Store in image buffer
                int idx = py * SUB_WIDTH + px;
                img->data[idx] = field;
            }
        }
    }
}

// ============================================================================
// Mesh rendering
// ============================================================================

void render_mesh(Image *img, Mesh *mesh, Camera *cam, int field_idx) {
    // Initialize buffer to zero
    for (int i = 0; i < SUB_WIDTH * SUB_HEIGHT; i++) {
        img->data[i] = 0.0;
    }
    
    int visible = 0;
    int behind = 0;
    double min_screen_x = 1e9, max_screen_x = -1e9;
    double min_screen_y = 1e9, max_screen_y = -1e9;
    
    // Process each element
    for (int e = 0; e < NUM_ELEMENTS; e++) {
        int n0 = mesh->elements[e][0];
        int n1 = mesh->elements[e][1];
        int n2 = mesh->elements[e][2];
        
        // Get world positions
        Vec3 p0 = mesh->nodes[n0];
        Vec3 p1 = mesh->nodes[n1];
        Vec3 p2 = mesh->nodes[n2];
        
        // Compute relative positions
        Vec3 rel0 = vec3_sub(p0, cam->cam_pos);
        Vec3 rel1 = vec3_sub(p1, cam->cam_pos);
        Vec3 rel2 = vec3_sub(p2, cam->cam_pos);
        
        // Transform to camera space using provided world_to_cam matrix
        Vec3 cp0 = mat3_mul_vec3(cam->world_to_cam, rel0);
        Vec3 cp1 = mat3_mul_vec3(cam->world_to_cam, rel1);
        Vec3 cp2 = mat3_mul_vec3(cam->world_to_cam, rel2);
        
        // Negate all coordinates to match expected camera convention
        cp0.x = -cp0.x; cp0.y = -cp0.y; cp0.z = -cp0.z;
        cp1.x = -cp1.x; cp1.y = -cp1.y; cp1.z = -cp1.z;
        cp2.x = -cp2.x; cp2.y = -cp2.y; cp2.z = -cp2.z;
        
        // Check if triangle is in front of camera
        if (cp0.z <= 0 && cp1.z <= 0 && cp2.z <= 0) {
            behind++;
            continue;
        }
        
        visible++;
        // Project to image plane using pinhole camera model
        // X_cam points right, Y_cam points up, Z_cam points forward (into scene)
        // For projection: x_image = X_cam / Z_cam * image_dist
        
        Vertex v0, v1, v2;
        
        if (cp0.z > 0) {
            // Standard projection
            double x_img = cp0.x * cam->focal_length / cp0.z;
            double y_img = cp0.y * cam->focal_length / cp0.z;
            // Convert to pixel coordinates
            v0.x = x_img / cam->pixel_size[0] + cam->pixels[0] / 2.0 + 49;
            v0.y = cam->pixels[1] / 2.0 - y_img / cam->pixel_size[1] + 16;
        } else {
            // Vertex behind camera - still create vertex but will be clipped
            v0.x = cp0.x;
            v0.y = cp0.y;
        }
        v0.z = cp0.z;
        v0.field = mesh->fields[field_idx][n0];  // No negation
        
        if (cp1.z > 0) {
            double x_img = cp1.x * cam->focal_length / cp1.z;
            double y_img = cp1.y * cam->focal_length / cp1.z;
            v1.x = x_img / cam->pixel_size[0] + cam->pixels[0] / 2.0 + 49;
            v1.y = cam->pixels[1] / 2.0 - y_img / cam->pixel_size[1] + 16;
        } else {
            v1.x = cp1.x;
            v1.y = cp1.y;
        }
        v1.z = cp1.z;
        v1.field = mesh->fields[field_idx][n1];  // No negation
        
        if (cp2.z > 0) {
            double x_img = cp2.x * cam->focal_length / cp2.z;
            double y_img = cp2.y * cam->focal_length / cp2.z;
            v2.x = x_img / cam->pixel_size[0] + cam->pixels[0] / 2.0 + 49;
            v2.y = cam->pixels[1] / 2.0 - y_img / cam->pixel_size[1] + 16;
        } else {
            v2.x = cp2.x;
            v2.y = cp2.y;
        }
        v2.z = cp2.z;
        v2.field = mesh->fields[field_idx][n2];  // No negation
        
        // Track min/max screen coordinates
        if (v0.x < min_screen_x) min_screen_x = v0.x;
        if (v0.x > max_screen_x) max_screen_x = v0.x;
        if (v1.x < min_screen_x) min_screen_x = v1.x;
        if (v1.x > max_screen_x) max_screen_x = v1.x;
        if (v2.x < min_screen_x) min_screen_x = v2.x;
        if (v2.x > max_screen_x) max_screen_x = v2.x;
        
        // Debug triangles with small X
        if (v0.x < 50 || v1.x < 50 || v2.x < 50) {
            printf("  Triangle %d has small X: (%.1f,%.1f) (%.1f,%.1f) (%.1f,%.1f)\n", 
                   e, v0.x, v0.y, v1.x, v1.y, v2.x, v2.y);
        }
        
        if (v0.y < min_screen_y) min_screen_y = v0.y;
        if (v0.y > max_screen_y) max_screen_y = v0.y;
        if (v1.y < min_screen_y) min_screen_y = v1.y;
        if (v1.y > max_screen_y) max_screen_y = v1.y;
        if (v2.y < min_screen_y) min_screen_y = v2.y;
        if (v2.y > max_screen_y) max_screen_y = v2.y;
        
        if (e < 2 && field_idx == 1) {  // Debug disp_y
            printf("Triangle %d disp_y: fields=%.3e,%.3e,%.3e (nodes %d,%d,%d)\n", 
                   e, v0.field, v1.field, v2.field, n0, n1, n2);
        }
        
        rasterise_triangle(img, v0, v1, v2, e);
    }
    
    printf("Visible: %d, Behind: %d\n", visible, behind);
    printf("Screen bounds: X=[%.1f, %.1f], Y=[%.1f, %.1f]\n", min_screen_x, max_screen_x, min_screen_y, max_screen_y);
    
    // Debug: check specific buffer locations
    printf("Buffer at sub_y=97-99, sub_x=301-303:\n");
    for (int py = 97; py <= 99; py++) {
        for (int px = 301; px <= 303; px++) {
            printf("  [%d,%d]=%.2e ", py, px, img->data[py * SUB_WIDTH + px]);
        }
        printf("\n");
    }
    
    // Count non-zero pixels in buffer
    int non_zero = 0;
    for (int i = 0; i < SUB_WIDTH * SUB_HEIGHT; i++) {
        if (img->data[i] != 0.0) non_zero++;
    }
    printf("Non-zero pixels in buffer: %d / %d\n", non_zero, SUB_WIDTH * SUB_HEIGHT);
}

// ============================================================================
// Downsample and save output
// ============================================================================

void downsample_and_save(Image *img, const char *ppm_file, const char *csv_file, double *out_min, double *out_max) {
    // Allocate final image
    double *final = malloc(WIDTH * HEIGHT * sizeof(double));
    
    // Downsample 2x2
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            double sum = 0.0;
            int count = 0;
            
            for (int sy = 0; sy < SUBSAMPLE; sy++) {
                for (int sx = 0; sx < SUBSAMPLE; sx++) {
                    int sub_x = x * SUBSAMPLE + sx;
                    int sub_y = y * SUBSAMPLE + sy;
                    double val = img->data[sub_y * SUB_WIDTH + sub_x];
                    // Accept all non-zero values (including negative)
                    if (val != 0.0) {
                        sum += val;
                        count++;
                    }
                }
            }
            
            final[y * WIDTH + x] = (count > 0) ? sum / count : 0.0;
        }
    }
    
    // Find min/max for scaling (include zero in range for display)
    double min_val = DBL_MAX;
    double max_val = -DBL_MAX;
    
    for (int i = 0; i < WIDTH * HEIGHT; i++) {
        if (final[i] != 0.0) {
            if (final[i] < min_val) min_val = final[i];
            if (final[i] > max_val) max_val = final[i];
        }
    }
    
    if (min_val == DBL_MAX) {
        min_val = 0.0;
        max_val = 0.0;
    }
    
    *out_min = min_val;
    *out_max = max_val;
    
    // Save PPM
    FILE *ppm = fopen(ppm_file, "w");
    if (ppm) {
        fprintf(ppm, "P3\n%d %d\n255\n", WIDTH, HEIGHT);
        
        for (int y = 0; y < HEIGHT; y++) {
            for (int x = 0; x < WIDTH; x++) {
                double val = final[y * WIDTH + x];
                int pixel;
                if (max_val > min_val) {
                    pixel = (int)((val - min_val) / (max_val - min_val) * 255.0);
                } else {
                    pixel = (val > 0) ? 255 : 0;
                }
                if (pixel < 0) pixel = 0;
                if (pixel > 255) pixel = 255;
                fprintf(ppm, "%d %d %d\n", pixel, pixel, pixel);
            }
        }
        fclose(ppm);
    }
    
    // Save CSV
    FILE *csv = fopen(csv_file, "w");
    if (csv) {
        for (int y = 0; y < HEIGHT; y++) {
            for (int x = 0; x < WIDTH; x++) {
                fprintf(csv, "%.17e", final[y * WIDTH + x]);
                if (x < WIDTH - 1) fprintf(csv, ",");
            }
            fprintf(csv, "\n");
        }
        fclose(csv);
    }
    
    free(final);
}

// ============================================================================
// Main
// ============================================================================

int main() {
    Mesh mesh;
    Camera cam;
    Image img;
    
    // Allocate subsampled image buffer
    img.data = calloc(SUB_WIDTH * SUB_HEIGHT, sizeof(double));
    img.width = SUB_WIDTH;
    img.height = SUB_HEIGHT;
    
    // Load mesh data
    if (load_coords("../input-data/coords.csv", &mesh) != 0) {
        fprintf(stderr, "Failed to load coords\n");
        return 1;
    }
    
    if (load_connectivity("../input-data/connectivity.csv", &mesh) != 0) {
        fprintf(stderr, "Failed to load connectivity\n");
        return 1;
    }
    
    if (load_field("../input-data/field_disp_x.csv", mesh.fields[0]) != 0) {
        fprintf(stderr, "Failed to load field_disp_x\n");
        return 1;
    }
    
    if (load_field("../input-data/field_disp_y.csv", mesh.fields[1]) != 0) {
        fprintf(stderr, "Failed to load field_disp_y\n");
        return 1;
    }
    
    if (load_field("../input-data/field_disp_z.csv", mesh.fields[2]) != 0) {
        fprintf(stderr, "Failed to load field_disp_z\n");
        return 1;
    }
    
    // Initialize camera
    init_camera(&cam);
    
    // Render each field
    const char *field_names[3] = {"disp_x", "disp_y", "disp_z"};
    
    for (int f = 0; f < 3; f++) {
        render_mesh(&img, &mesh, &cam, f);
        
        char ppm_file[256];
        char csv_file[256];
        snprintf(ppm_file, sizeof(ppm_file), "raster-output/raster_one_field%d_frame8.ppm", f);
        snprintf(csv_file, sizeof(csv_file), "raster-output/raster_one_field%d_frame8.csv", f);
        
        double min_val, max_val;
        downsample_and_save(&img, ppm_file, csv_file, &min_val, &max_val);
        
        printf("Field %s: min=%.10e, max=%.10e\n", field_names[f], min_val, max_val);
    }
    
    free(img.data);
    
    printf("Rendering complete.\n");
    return 0;
}
