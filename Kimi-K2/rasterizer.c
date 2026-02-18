#include "rasterizer.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

// Image buffer management
ImageBuffer* create_image_buffer(int width, int height) {
    ImageBuffer* buffer = (ImageBuffer*)malloc(sizeof(ImageBuffer));
    if (!buffer) return NULL;
    
    buffer->width = width;
    buffer->height = height;
    buffer->buffer = (double*)calloc(width * height, sizeof(double));
    buffer->min_val = 0.0;
    buffer->max_val = 0.0;
    
    if (!buffer->buffer) {
        free(buffer);
        return NULL;
    }
    
    return buffer;
}

void free_image_buffer(ImageBuffer* buffer) {
    if (buffer) {
        free(buffer->buffer);
        free(buffer);
    }
}

void clear_buffer(ImageBuffer* buffer) {
    memset(buffer->buffer, 0, buffer->width * buffer->height * sizeof(double));
    buffer->min_val = 0.0;
    buffer->max_val = 0.0;
}

// Edge function for triangle rasterization
double edge_function(Vec2 a, Vec2 b, Vec2 c) {
    return (c.x - a.x) * (b.y - a.y) - (c.y - a.y) * (b.x - a.x);
}

// Check if point is inside triangle using barycentric coordinates
int point_in_triangle(Vec2 p, Vec2 v0, Vec2 v1, Vec2 v2, double* u, double* v, double* w) {
    double area = edge_function(v0, v1, v2);
    if (fabs(area) < 1e-10) return 0;
    
    *w = edge_function(v1, v2, p) / area;
    *u = edge_function(v2, v0, p) / area;
    *v = edge_function(v0, v1, p) / area;
    
    return (*u >= 0 && *v >= 0 && *w >= 0);
}

// 2x2 subsample anti-aliasing
double sample_pixel(ImageBuffer* buffer, int x, int y, Triangle2D* tri) {
    if (x < 0 || x >= buffer->width || y < 0 || y >= buffer->height) {
        return 0.0;
    }
    
    // 2x2 subsampling pattern
    double sub_samples[4];
    double sub_offset = 0.25;
    double total_samples = 0;
    int valid_samples = 0;
    
    for (int sy = 0; sy < 2; sy++) {
        for (int sx = 0; sx < 2; sx++) {
            // Subsample position
            Vec2 sub_pos = {
                x + sub_offset + sx * 0.5,
                y + sub_offset + sy * 0.5
            };
            
            double u, v, w;
            if (point_in_triangle(sub_pos, tri->v0, tri->v1, tri->v2, &u, &v, &w)) {
                // Interpolate field value using barycentric coordinates
                sub_samples[sy * 2 + sx] = u * tri->field0 + v * tri->field1 + w * tri->field2;
                valid_samples++;
            } else {
                sub_samples[sy * 2 + sx] = 0.0;
            }
            total_samples += sub_samples[sy * 2 + sx];
        }
    }
    
    // Return average of valid samples
    return valid_samples > 0 ? total_samples / valid_samples : 0.0;
}

void rasterize_triangle(ImageBuffer* buffer, Triangle2D* tri) {
    // Calculate bounding box
    int min_x = (int)fmax(0, floor(fmin(fmin(tri->v0.x, tri->v1.x), tri->v2.x)));
    int max_x = (int)fmin(buffer->width - 1, ceil(fmax(fmax(tri->v0.x, tri->v1.x), tri->v2.x)));
    int min_y = (int)fmax(0, floor(fmin(fmin(tri->v0.y, tri->v1.y), tri->v2.y)));
    int max_y = (int)fmin(buffer->height - 1, ceil(fmax(fmax(tri->v0.y, tri->v1.y), tri->v2.y)));
    
    for (int y = min_y; y <= max_y; y++) {
        for (int x = min_x; x <= max_x; x++) {
            double sample_value = sample_pixel(buffer, x, y, tri);
            if (sample_value != 0.0) {
                int idx = y * buffer->width + x;
                buffer->buffer[idx] = sample_value; // Overwrite with new value (no depth buffering needed)
                
                // Update min/max for scaling
                if (sample_value < buffer->min_val) buffer->min_val = sample_value;
                if (sample_value > buffer->max_val) buffer->max_val = sample_value;
            }
        }
    }
}

void rasterize_mesh(ImageBuffer* buffer, Mesh* mesh, Camera* cam, int field_index, int time_step) {
    clear_buffer(buffer);
    
    int visible_triangles = 0;
    int total_triangles = 0;
    
    for (int i = 0; i < mesh->num_triangles; i++) {
        Triangle* tri = &mesh->triangles[i];
        total_triangles++;
        
        // Get world positions of triangle vertices
        Vec3 v0_world = mesh->vertices[tri->node1];
        Vec3 v1_world = mesh->vertices[tri->node2];
        Vec3 v2_world = mesh->vertices[tri->node3];
        
        // Check if triangle is visible (all vertices in front of camera)
        if (!is_visible(cam, v0_world) || !is_visible(cam, v1_world) || !is_visible(cam, v2_world)) {
            continue;
        }
        
        visible_triangles++;
        
        // Project vertices to screen space
        Vec2 v0_screen = project_vertex(cam, v0_world);
        Vec2 v1_screen = project_vertex(cam, v1_world);
        Vec2 v2_screen = project_vertex(cam, v2_world);
        
        // Debug: print first few triangles
        if (i < 3) {
            printf("Triangle %d: vertices (%d,%d,%d) -> screen (%.1f,%.1f), (%.1f,%.1f), (%.1f,%.1f)\n",
                   i, tri->node1, tri->node2, tri->node3,
                   v0_screen.x, v0_screen.y, v1_screen.x, v1_screen.y, v2_screen.x, v2_screen.y);
        }
        
        // Skip if any vertex is off-screen
        if (v0_screen.x < 0 || v0_screen.y < 0 || 
            v1_screen.x < 0 || v1_screen.y < 0 || 
            v2_screen.x < 0 || v2_screen.y < 0) {
            continue;
        }
        
        // Get field values at vertices (using last time step - index 8)
        double field0 = get_field_value(mesh, field_index, tri->node1, time_step);
        double field1 = get_field_value(mesh, field_index, tri->node2, time_step);
        double field2 = get_field_value(mesh, field_index, tri->node3, time_step);
        
        // Debug: print field values for first triangle
        if (i == 0) {
            printf("Field values: %.6e, %.6e, %.6e\n", field0, field1, field2);
        }
        
        // Create 2D triangle for rasterization
        Triangle2D tri2d = {
            .v0 = v0_screen,
            .v1 = v1_screen,
            .v2 = v2_screen,
            .field0 = field0,
            .field1 = field1,
            .field2 = field2
        };
        
        rasterize_triangle(buffer, &tri2d);
    }
    
    printf("Visible triangles: %d/%d\n", visible_triangles, total_triangles);
}

// Save as PPM image (scaled to 0-255 range)
int save_ppm(const char* filename, ImageBuffer* buffer) {
    FILE* file = fopen(filename, "w");
    if (!file) return 0;
    
    fprintf(file, "P3\n%d %d\n255\n", buffer->width, buffer->height);
    
    double range = buffer->max_val - buffer->min_val;
    if (range < 1e-10) range = 1.0; // Avoid division by zero
    
    for (int y = 0; y < buffer->height; y++) {
        for (int x = 0; x < buffer->width; x++) {
            double value = buffer->buffer[y * buffer->width + x];
            int pixel = (int)((value - buffer->min_val) / range * 255.0);
            if (pixel < 0) pixel = 0;
            if (pixel > 255) pixel = 255;
            
            // Grayscale image
            fprintf(file, "%d %d %d ", pixel, pixel, pixel);
        }
        fprintf(file, "\n");
    }
    
    fclose(file);
    return 1;
}

// Save as CSV with raw double values
int save_csv(const char* filename, ImageBuffer* buffer) {
    FILE* file = fopen(filename, "w");
    if (!file) return 0;
    
    for (int y = 0; y < buffer->height; y++) {
        for (int x = 0; x < buffer->width; x++) {
            double value = buffer->buffer[y * buffer->width + x];
            fprintf(file, "%.15e", value);
            if (x < buffer->width - 1) fprintf(file, ",");
        }
        fprintf(file, "\n");
    }
    
    fclose(file);
    return 1;
}
