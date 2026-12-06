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
                vertex_t temp = vertices[j + 1];
                vertices[j] = vertices[j + 1];
                vertices[j + 1] = temp;
            }

        }

    }

}

void _generate_face_vertices(brush_t* brush, vertex_t vertices[], uint16_t count_vertices) {
    vertex_t vertices_to_sort[TOTAL_NUMBER_VERTICES] = {0.0f};
    uint16_t curr_vertices = 0;

    for (uint16_t i = 0; i < brush->curr_num_b_faces; i++) {
        plane_t plane = brush->b_faces[i].p;
        vertex_t plane_vertices[TOTAL_NUMBER_PLANE_VERTICES] = {0.0f};
        uint8_t curr_plane_vertex = 0;

        for (uint16_t j = 0; j < count_vertices; j++) {
            vertex_t ver = vertices[j];

            float_t distance = calculate_dot_product(plane.normal, ver.pos) - plane.distance;

            if (fabs(distance) < EPSILON) {
                //vertices_to_sort[curr_vertices++] = ver;
                plane_vertices[curr_plane_vertex++] = ver;
                if (curr_plane_vertex >= TOTAL_NUMBER_PLANE_VERTICES) {
                    perror("Buffer overflow at _generate_face_vertices.\n");
                    return;
                }
            }

        }

        //_sort_vertices_around_plane(plane_vertices, curr_plane_vertex, plane);

        printf("Plane %d vertices\n", i);

        for (uint8_t j = 0; j < curr_plane_vertex; j++) {
            printf("Ver : %f %f %f\n", plane_vertices[j].pos.x, plane_vertices[j].pos.y, plane_vertices[j].pos.z);
        }

    }

    // printf("TO SORT : \n");

    // for (uint16_t i = 0; i < curr_vertices; i++) {
    //     printf("Ver to sort %d : %f %f %f\n", i, vertices_to_sort[i].pos.x, vertices_to_sort[i].pos.y, vertices_to_sort[i].pos.z);
    // }

}

void _generate_brush_vertices(brush_t* brush) {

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

                printf("Point %d %d %d : %f %f %f\n", i, j, k, point.x, point.y, point.z);

            }
        }

    }

    for (uint16_t i = 0; i < curr_vertices; i++) {
        printf("Vertex %d : %f %f %f\n", i, vertices[i].pos.x, vertices[i].pos.y, vertices[i].pos.z);
    }

    _generate_face_vertices(brush, vertices, curr_vertices);

}

editor_t* init_editor() {
    editor_t* e = malloc(sizeof(editor_t));

    e->curr_num_meshes = 0;
    e->curr_num_brushes = 0;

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

bool editor_add_brush(editor_t* editor, brush_face_t faces[], uint16_t face_count) {

    brush_t brush = { 0 };

    for (uint16_t i = 0; i < face_count; i++) {
        brush.b_faces[brush.curr_num_b_faces++] = faces[i];

        if (brush.curr_num_b_faces > TOTAL_NUMBER_BRUSH_FACES) {
            perror("Cannot exceed maximum number of brush faces.\n");
            return false;
        }

    }

    _generate_brush_vertices(&brush);

}
