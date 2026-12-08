#ifndef __LEVEL_EDITOR__
#define __LEVEL_EDITOR__

#define TOTAL_NUMBER_MESHES         512
#define TOTAL_NUMBER_BRUSHES        512
#define TOTAL_NUMBER_VERTICES       512
#define TOTAL_NUMBER_FACES          512
#define TOTAL_NUMBER_BRUSH_FACES    64
#define TOTAL_NUMBER_BF_VER_INDICES 64

#include "mesh.h"
#include "draw.h"

typedef struct {
    vec3_f normal;
    float_t distance;
} plane_t;

typedef struct {
    plane_t p;
    pixel_data color;

    uint8_t ver_indices[TOTAL_NUMBER_BF_VER_INDICES];
    uint8_t curr_idx;
} brush_face_t;

typedef struct {
    brush_face_t b_faces[TOTAL_NUMBER_BRUSH_FACES];
    vertex_t vertices[TOTAL_NUMBER_VERTICES];
    uint32_t faces[TOTAL_NUMBER_FACES];

    uint16_t curr_num_b_faces;
    uint16_t curr_num_vertices;
    uint16_t curr_num_faces;
} brush_t;

typedef struct {
    mesh_t  meshes[TOTAL_NUMBER_MESHES];
    brush_t brushes[TOTAL_NUMBER_BRUSHES];

    uint16_t curr_num_meshes;
    uint16_t curr_num_brushes;
} editor_t;

editor_t* init_editor();
void update_editor(editor_t* editor, screen_buffer* buffer, vec3_f camera_pos, vec3_f camera_front, mat4x4_f proj);
bool editor_add_mesh(editor_t* editor, mesh_t mesh);

bool editor_add_brush(editor_t* editor, brush_face_t faces[], uint16_t face_count);

#endif