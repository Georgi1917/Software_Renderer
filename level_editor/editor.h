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

typedef struct {
    int16_t brush_idx;
    int8_t  brush_face_idx;
} selected_obj_t;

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
    uint8_t  grid_size;
} editor_t;

editor_t* init_editor();
void update_editor(editor_t* editor, screen_buffer* buffer, vec3_f camera_pos, vec3_f camera_front, mat4x4_f proj);
bool editor_add_brush(editor_t* editor, brush_face_t faces[], uint16_t face_count);

void editor_translate_brush(editor_t* editor, vec3_f trans_vec, int16_t brush_idx);
void editor_rotate_brush(editor_t* editor, axis_t axis, int16_t brush_idx);
void editor_translate_brush_face(editor_t* editor, int16_t brush_idx, int8_t brush_face_idx, bool translate_inward);

void editor_check_for_mousepick(editor_t* editor, ray_t ray);

#endif