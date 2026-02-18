#ifndef IMAGE_IO_H
#define IMAGE_IO_H

#include "raster.h"

int save_csv(const char *path, const RasterImage *img);
int save_ppm(const char *path, const RasterImage *img);

#endif
