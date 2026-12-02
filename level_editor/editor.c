#include "editor.h"

editor_t init_editor() {
    editor_t e = { 0 };

    return e;
}

void update_editor(editor_t editor, screen_buffer* buffer, vec3_f camera_pos, vec3_f camera_front, mat4x4_f proj) {

    vec3_f trans = {0.0f, 0.0f, 5.0f};

    for (uint16_t i = 0; i < editor.curr_num_meshes; i++) {
        draw_mesh(buffer, &editor.meshes[i], 0.0f, trans, proj, camera_pos, camera_front, WHITE);
        trans.x += 2.0f;
    }

}

bool editor_add_mesh(editor_t* editor, mesh_t mesh) {

    if (editor->curr_num_meshes >= TOTAL_NUMBER_MESHES) {
        perror("Cannot exceed maximum number of meshes.\n");
        return false;
    }

    editor->meshes[editor->curr_num_meshes++] = mesh;

    return true;

}
