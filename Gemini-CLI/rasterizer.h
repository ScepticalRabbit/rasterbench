#ifndef RASTERIZER_H
#define RASTERIZER_H

#include "camera.h"
#include "mesh_loader.h"

typedef struct {
    int width;
    int height;
    double* value_buffer; // width * height
    double* z_buffer;     // width * height * 4
    double* sub_value_buffer; // width * height * 4
} Rasterizer;

void rasterizer_init(Rasterizer* r, int width, int height);
void rasterizer_clear(Rasterizer* r);
void rasterizer_render(Rasterizer* r, const Camera* cam, const Mesh* mesh, const ScalarField* field);
void rasterizer_free(Rasterizer* r);

#endif
