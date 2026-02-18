#ifndef RASTERIZER_H
#define RASTERIZER_H

#include "math.h"
#include "mesh.h"
#include "camera.h"

typedef struct {
    double* buffer;      // Double precision buffer for displacement values
    int width, height;
    double min_val, max_val; // For scaling to 0-255 range
} ImageBuffer;

typedef struct {
    Vec2 v0, v1, v2;     // Screen coordinates
    double field0, field1, field2; // Field values at vertices
} Triangle2D;

// Image buffer management
ImageBuffer* create_image_buffer(int width, int height);
void free_image_buffer(ImageBuffer* buffer);
void clear_buffer(ImageBuffer* buffer);

// Rasterization
void rasterize_triangle(ImageBuffer* buffer, Triangle2D* tri);
void rasterize_mesh(ImageBuffer* buffer, Mesh* mesh, Camera* cam, int field_index, int time_step);

// Subsample anti-aliasing
double sample_pixel(ImageBuffer* buffer, int x, int y, Triangle2D* tri);

// Output
int save_ppm(const char* filename, ImageBuffer* buffer);
int save_csv(const char* filename, ImageBuffer* buffer);

#endif
