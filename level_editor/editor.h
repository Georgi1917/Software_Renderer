#ifndef __LEVEL_EDITOR__
#define __LEVEL_EDITOR__

#define TOTAL_NUMBER_BRUSHES        512
#define TOTAL_NUMBER_VERTICES       512
#define TOTAL_NUMBER_FACES          512
#define TOTAL_NUMBER_BRUSH_FACES    64
#define TOTAL_NUMBER_BF_VER_INDICES 64

#include "mesh.h"
#include "draw.h"

typedef enum {
    AXIS_X,
    AXIS_Y,
    AXIS_Z
} axis_t;

typedef enum {
    MESH_T,
    ENTITY_T
} selected_type_t;

typedef struct {
    void* data;
    selected_type_t type;
} selected_obj_t;

typedef struct {
    vec3_f normal;
    float_t distance;
} plane_t;

typedef struct {
    plane_t p;
    pixel_data color;

    uint8_t ver_indices[TOTAL_NUMBER_BF_VER_INDICES];
    vertex_t vertices[TOTAL_NUMBER_VERTICES];
    uint8_t curr_ver;
    uint8_t curr_idx;
} brush_face_t;

typedef struct {
    brush_face_t b_faces[TOTAL_NUMBER_BRUSH_FACES];
    uint8_t curr_num_b_faces;
} brush_t;

typedef struct {
    brush_t brushes[TOTAL_NUMBER_BRUSHES];
    selected_obj_t selected;
    uint16_t curr_num_brushes;
} editor_t;

editor_t* init_editor();
void update_editor(editor_t* editor, screen_buffer* buffer, vec3_f camera_pos, vec3_f camera_front, mat4x4_f proj);
bool editor_add_brush(editor_t* editor, brush_face_t faces[], uint16_t face_count);

void editor_translate_brush(brush_t* brush, vec3_f trans_vec);
void editor_rotate_brush(brush_t* brush, axis_t axis);
void editor_translate_brush_face(brush_t* brush, vec3_f trans_vec, uint8_t brush_face_idx);

#endif