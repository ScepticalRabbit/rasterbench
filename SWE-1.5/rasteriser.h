#ifndef RASTERISER_H
#define RASTERISER_H

#include "math_utils.h"
#include "camera.h"
#include "data_loader.h"

typedef struct {
    double* color_buffer;
    double* depth_buffer;
    int width;
    int height;
} Framebuffer;

Framebuffer* create_framebuffer(int width, int height);
void free_framebuffer(Framebuffer* fb);
void clear_framebuffer(Framebuffer* fb);
void rasterize_triangle(Framebuffer* fb, Camera* camera, Triangle tri, double field_values[3]);
void rasterize_mesh_field(Framebuffer* fb, Camera* camera, MeshData* mesh, int field_index, int timestep);
void save_ppm(Framebuffer* fb, const char* filename, int field_index);
void save_csv(Framebuffer* fb, const char* filename, int field_index);

#endif
