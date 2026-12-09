#include "editor.h"

#define EPSILON 0.0001f
#define TOTAL_NUMBER_PLANE_VERTICES 12

bool _intersect_three_planes(plane_t p1, plane_t p2, plane_t p3, vec3_f* point) {
    vec3_f bc = calculate_cross_product(p2.normal, p3.normal);
    vec3_f ca = calculate_cross_product(p3.normal, p1.normal);
    vec3_f ab = calculate_cross_product(p1.normal, p2.normal);

    float_t denominator = calculate_dot_product(p1.normal, bc);

    if (fabsf(denominator) < EPSILON) {
        return false;
    }

    vec3_f bca = mul_vector(bc, p1.distance);
    vec3_f cab = mul_vector(ca, p2.distance);
    vec3_f abc = mul_vector(ab, p3.distance);

    vec3_f added_vecs = add_vectors(add_vectors(bca, cab), abc);
    vec3_f final = div_vector(added_vecs, denominator);

    *point = final;

    return true;

}

bool is_point_inside_brush(const brush_t brush, const vec3_f point) {

    for (uint16_t i = 0; i < brush.curr_num_b_faces; i++) {
        plane_t side = brush.b_faces[i].p;

        float_t distance = calculate_dot_product(side.normal, point) - side.distance;

        if (distance > EPSILON) {
            return false;
        }

    }

    return true;

}

vec3_f _get_plane_center(vertex_t vertices[], uint8_t vertices_count) {
    vec3_f center = {0.0f};

    for (uint8_t i = 0; i < vertices_count; i++) {
        center = add_vectors(vertices[i].pos, center);
    }

    return div_vector(center, (float_t)vertices_count);

}

void _sort_vertices_around_plane(vertex_t vertices[], uint8_t vertex_count, plane_t plane) {

    vec3_f helper = {0.0f};

    if (fabs(plane.normal.z) < 0.9f) {
        helper = (vec3_f){0.0f, 0.0f, 1.0f};
    } else {
        helper = (vec3_f){0.0f, 1.0f, 0.0f};
    }

    vec3_f u = normalize(calculate_cross_product(helper, plane.normal));
    vec3_f v = calculate_cross_product(plane.normal, u);

    vec3_f plane_center = _get_plane_center(vertices, vertex_count);

    for (uint8_t i = 0; i < vertex_count - 1; i++) {

        for (uint8_t j = 0; j < vertex_count - i - 1; j++) {

            vertex_t a = vertices[j];
            vertex_t b = vertices[j + 1];

            vec3_f da = sub_vectors(a.pos, plane_center);
            vec3_f db = sub_vectors(b.pos, plane_center);

            float_t angle_a = atan2f(calculate_dot_product(da, v), calculate_dot_product(da, u));
            float_t angle_b = atan2f(calculate_dot_product(db, v), calculate_dot_product(db, u));

            if (angle_a < angle_b) {
                vertex_t temp = vertices[j];
                vertices[j] = vertices[j + 1];
                vertices[j + 1] = temp;
            }

        }

    }

}

void _add_face_ver_to_brush(brush_t* brush, vertex_t face_ver[], uint16_t count_vertices, uint8_t face_idx) {

    brush_face_t* face = &brush->b_faces[face_idx];

    for (uint8_t f = 0; f < count_vertices; f++) {

        uint8_t ver_idx = brush->curr_num_vertices;

        brush->vertices[ver_idx] = face_ver[f];
        face->ver_indices[face->curr_idx++] = ver_idx;

        brush->curr_num_vertices++;

    }

    for (uint8_t i = 1; i < count_vertices - 1; i++) {

        brush->faces[brush->curr_num_faces++] = face->ver_indices[0];
        brush->faces[brush->curr_num_faces++] = face->ver_indices[i];
        brush->faces[brush->curr_num_faces++] = face->ver_indices[i + 1];

    }

}

void _generate_face_vertices(brush_t* brush, vertex_t vertices[], uint16_t count_vertices) {

    for (uint16_t i = 0; i < brush->curr_num_b_faces; i++) {
        plane_t plane = brush->b_faces[i].p;
        vertex_t plane_vertices[TOTAL_NUMBER_PLANE_VERTICES] = {0.0f};
        uint8_t curr_plane_vertex = 0;

        for (uint16_t j = 0; j < count_vertices; j++) {
            vertex_t ver = vertices[j];

            float_t distance = calculate_dot_product(plane.normal, ver.pos) - plane.distance;

            if (fabs(distance) < EPSILON) {
                plane_vertices[curr_plane_vertex++] = ver;
                if (curr_plane_vertex >= TOTAL_NUMBER_PLANE_VERTICES) {
                    perror("Buffer overflow at _generate_face_vertices.\n");
                    return;
                }
            }

        }

        _sort_vertices_around_plane(plane_vertices, curr_plane_vertex, plane);
        _add_face_ver_to_brush(brush, plane_vertices, curr_plane_vertex, i);

    }

}

void _generate_brush_vertices(editor_t* editor, brush_t* brush) {

    vertex_t vertices[TOTAL_NUMBER_VERTICES] = {0.0f};
    uint16_t curr_vertices = 0;

    for (uint16_t i = 0; i < brush->curr_num_b_faces; i++) {

        for (uint16_t j = i + 1; j < brush->curr_num_b_faces; j++) {

            for (uint16_t k = j + 1; k < brush->curr_num_b_faces; k++) {
                vec3_f point = {0.0f};

                plane_t p1 = brush->b_faces[i].p;
                plane_t p2 = brush->b_faces[j].p;
                plane_t p3 = brush->b_faces[k].p;

                if (!_intersect_three_planes(p1, p2, p3, &point)) {
                    continue;
                }
                if (!is_point_inside_brush(*brush, point)) {
                    continue;
                }

                vertices[curr_vertices++] = (vertex_t){point, (vec3_f){0.0f, 0.0f, 0.0f}, (vec3_f){0.0f, 0.0f, 0.0f}};

            }
        }

    }

    _generate_face_vertices(brush, vertices, curr_vertices);

    mesh_t* mesh = load_mesh_from_vertices(brush->vertices, brush->faces, brush->curr_num_vertices, brush->curr_num_faces);
    editor_add_mesh(editor, *mesh);

}

void _draw_brush_face(vertex_t brush_vertices[], brush_face_t b_face, pixel_data color, screen_buffer* buffer, 
                      vec3_f camera_pos, vec3_f camera_front, mat4x4_f proj) 
{

    vertex_t curr_vertices[TOTAL_NUMBER_BF_VER_INDICES] = {0};
    uint8_t  curr_indices[12] = {0};
    uint8_t curr_ver_num = 0;
    uint8_t curr_idx_num = 0;

    for (uint8_t i = 0; i < b_face.curr_idx; i++) {
        curr_vertices[curr_ver_num++] = brush_vertices[b_face.ver_indices[i]];
    }

    for (uint8_t i = 1; i < b_face.curr_idx - 1; i++) {
        curr_indices[curr_idx_num++] = b_face.ver_indices[0];
        curr_indices[curr_idx_num++] = b_face.ver_indices[i];
        curr_indices[curr_idx_num++] = b_face.ver_indices[i + 1];
    }

    //printf("1\n");

    mesh_t m = {0};
    //m.vertices = curr_vertices;
    //m.indices = curr_indices;
    // memcpy(m.vertices, curr_vertices, curr_ver_num);
    // memcpy(m.indices, curr_indices, curr_idx_num);
    // m.vertex_count = curr_ver_num;
    // m.index_count = curr_idx_num;

    // printf("b_face.curr_idx : %d\n", b_face.curr_idx);
    // printf("Indices:\n");
    // for (uint8_t i = 0; i < m.index_count; i++) {
    //     printf("idx %d : %d\n", i, m.indices[i]);
    // }

    //printf("2\n");

    //draw_mesh(buffer, &m, 0.0f, (vec3_f){0.0f, 0.0f, 0.0f}, proj, camera_pos, camera_front, color);

    //printf("1\n");

}

editor_t* init_editor() {
    editor_t* e = malloc(sizeof(editor_t));

    e->curr_num_meshes = 0;
    e->curr_num_brushes = 0;

    return e;
}

void update_editor(editor_t* editor, screen_buffer* buffer, vec3_f camera_pos, vec3_f camera_front, mat4x4_f proj) {

    // vec3_f trans = {0.0f, 0.0f, 0.0f};

    // for (uint16_t i = 0; i < editor->curr_num_meshes; i++) {
    //     draw_mesh(buffer, &editor->meshes[i], 0.0f, trans, proj, camera_pos, camera_front, WHITE);
    // }

    //printf("3\n");

    for (uint16_t i = 0; i < editor->curr_num_brushes; i++) {
        brush_t curr_brush = editor->brushes[i];
        //printf("4\n");

        for (uint8_t j = 0; j < curr_brush.curr_num_b_faces; j++) {
            brush_face_t curr_brush_face = curr_brush.b_faces[j];
            _draw_brush_face(curr_brush.vertices, curr_brush_face, curr_brush_face.color, buffer, camera_pos, camera_front, proj);
        }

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

bool editor_add_brush(editor_t* editor, brush_face_t faces[], uint16_t face_count) {

    brush_t brush = { 0 };

    for (uint16_t i = 0; i < face_count; i++) {
        brush.b_faces[brush.curr_num_b_faces++] = faces[i];

        if (brush.curr_num_b_faces > TOTAL_NUMBER_BRUSH_FACES) {
            perror("Cannot exceed maximum number of brush faces.\n");
            return false;
        }

    }

    _generate_brush_vertices(editor, &brush);
    editor->brushes[editor->curr_num_brushes++] = brush;

}
