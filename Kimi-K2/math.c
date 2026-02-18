#include "math.h"

// Vec3 operations
Vec3 vec3_create(double x, double y, double z) {
    Vec3 v = {x, y, z};
    return v;
}

Vec3 vec3_add(Vec3 a, Vec3 b) {
    return vec3_create(a.x + b.x, a.y + b.y, a.z + b.z);
}

Vec3 vec3_sub(Vec3 a, Vec3 b) {
    return vec3_create(a.x - b.x, a.y - b.y, a.z - b.z);
}

Vec3 vec3_scale(Vec3 v, double s) {
    return vec3_create(v.x * s, v.y * s, v.z * s);
}

double vec3_dot(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 vec3_cross(Vec3 a, Vec3 b) {
    return vec3_create(
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    );
}

double vec3_length(Vec3 v) {
    return sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}

Vec3 vec3_normalize(Vec3 v) {
    double len = vec3_length(v);
    if (len > 0) {
        return vec3_scale(v, 1.0 / len);
    }
    return v;
}

// Vec4 operations
Vec4 vec4_create(double x, double y, double z, double w) {
    Vec4 v = {x, y, z, w};
    return v;
}

Vec4 vec4_add(Vec4 a, Vec4 b) {
    return vec4_create(a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w);
}

Vec4 vec4_scale(Vec4 v, double s) {
    return vec4_create(v.x * s, v.y * s, v.z * s, v.w * s);
}

// Matrix operations
Mat4 mat4_identity() {
    Mat4 m = {{{0}}};
    m.m[0][0] = m.m[1][1] = m.m[2][2] = m.m[3][3] = 1.0;
    return m;
}

Mat4 mat4_multiply(Mat4 a, Mat4 b) {
    Mat4 result = {{{0}}};
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            for (int k = 0; k < 4; k++) {
                result.m[i][j] += a.m[i][k] * b.m[k][j];
            }
        }
    }
    return result;
}

Vec4 mat4_multiply_vec4(Mat4 m, Vec4 v) {
    Vec4 result;
    result.x = m.m[0][0] * v.x + m.m[0][1] * v.y + m.m[0][2] * v.z + m.m[0][3] * v.w;
    result.y = m.m[1][0] * v.x + m.m[1][1] * v.y + m.m[1][2] * v.z + m.m[1][3] * v.w;
    result.z = m.m[2][0] * v.x + m.m[2][1] * v.y + m.m[2][2] * v.z + m.m[2][3] * v.w;
    result.w = m.m[3][0] * v.x + m.m[3][1] * v.y + m.m[3][2] * v.z + m.m[3][3] * v.w;
    return result;
}

// Camera transformation
Vec3 world_to_camera(Vec3 world_pos, Mat4 world_to_cam) {
    Vec4 world_vec4 = vec4_create(world_pos.x, world_pos.y, world_pos.z, 1.0);
    Vec4 camera_vec4 = mat4_multiply_vec4(world_to_cam, world_vec4);
    return vec3_create(camera_vec4.x, camera_vec4.y, camera_vec4.z);
}

Vec2 project_to_screen(Vec3 camera_pos, double focal_length, int width, int height) {
    if (camera_pos.z <= 0) {
        return (Vec2){-1, -1}; // Behind camera
    }
    
    double x = (camera_pos.x * focal_length) / camera_pos.z;
    double y = (camera_pos.y * focal_length) / camera_pos.z;
    
    // Convert to screen coordinates
    int screen_x = (int)((x / (width * 5.3e-6)) * width + width / 2);
    int screen_y = (int)((y / (height * 5.3e-6)) * height + height / 2);
    
    return (Vec2){screen_x, screen_y};
}
