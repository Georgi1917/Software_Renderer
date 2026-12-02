#ifndef __LEVEL_EDITOR__
#define __LEVEL_EDITOR__

#define TOTAL_NUMBER_MESHES 1024
#include "mesh.h"
#include "draw.h"

typedef struct {
    mesh_t meshes[TOTAL_NUMBER_MESHES];
    uint16_t curr_num_meshes;
} editor_t;

editor_t init_editor();
void update_editor(editor_t editor, screen_buffer* buffer, vec3_f camera_pos, vec3_f camera_front, mat4x4_f proj);
bool editor_add_mesh(editor_t* editor, mesh_t mesh);

#endif