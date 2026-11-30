#ifndef __LEVEL_EDITOR__
#define __LEVEL_EDITOR__

#define TOTAL_NUMBER_MESHES 1024
#include "mesh.h"

typedef struct {
    mesh_t meshes[TOTAL_NUMBER_MESHES];
    uint16_t curr_num_meshes;
} editor_t;

editor_t init_editor();
void update_editor();

#endif