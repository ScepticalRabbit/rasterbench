#ifndef RASTER_H
#define RASTER_H

#include "camera.h"
#include "mesh.h"

#define SS_FACTOR 2

typedef struct {
    int width;
    int height;
    double *color;   // size width*height
    double *zbuf;    // size width*height*SS_FACTOR*SS_FACTOR
} RasterImage;

int raster_image_init(RasterImage *img, int w, int h);
void raster_image_free(RasterImage *img);

void raster_clear(RasterImage *img);

void raster_mesh_field(const Camera *cam, const Mesh *mesh, const double *field, RasterImage *img);

#endif
