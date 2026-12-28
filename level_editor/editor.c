#include "editor.h"
#include <float.h>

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

vec3_f _get_brush_center(brush_t* brush) {
    
    vec3_f min = brush->b_faces[0].vertices[0].pos;
    vec3_f max = brush->b_faces[0].vertices[0].pos;

    for (uint8_t f = 0; f < brush->curr_num_b_faces; f++) {

        brush_face_t face = brush->b_faces[f];

        for (uint8_t v = 0; v < face.curr_ver; v++) {

            vec3_f vc = face.vertices[v].pos;

            min.x = fminf(min.x, vc.x);
            min.y = fminf(min.y, vc.y);
            min.z = fminf(min.z, vc.z);

            max.x = fmaxf(max.x, vc.x);
            max.y = fmaxf(max.y, vc.y);
            max.z = fmaxf(max.z, vc.z);

        }

    }

    return mul_vector(add_vectors(min, max), 0.5f);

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
    uint8_t temp_idx_array[TOTAL_NUMBER_BF_VER_INDICES] = {0};
    uint8_t temp_idx_count = 0;

    for (uint8_t f = 0; f < count_vertices; f++) {

        face->vertices[face->curr_ver++] = face_ver[f];
        temp_idx_array[temp_idx_count++] = f;

    }

    for (uint8_t i = 1; i < temp_idx_count - 1; i++) {
        face->ver_indices[face->curr_idx++] = temp_idx_array[0];
        face->ver_indices[face->curr_idx++] = temp_idx_array[i];
        face->ver_indices[face->curr_idx++] = temp_idx_array[i + 1];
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

            }
        }

    }

    _generate_face_vertices(brush, vertices, curr_vertices);

}

void _draw_brush_face(brush_face_t b_face, screen_buffer* buffer, 
                      vec3_f camera_pos, vec3_f camera_front, mat4x4_f proj) 
{

    draw_poly_from_ver(buffer, b_face.vertices, b_face.ver_indices, b_face.curr_idx, (vec3_f){0.0f, 0.0f, 0.0f},
                       proj, camera_pos, camera_front, b_face.color);

}

editor_t* init_editor() {
    editor_t* e = malloc(sizeof(editor_t));

    e->curr_num_brushes = 0;
    e->selected.brush_idx = -1;
    e->selected.brush_face_idx = -1;

    return e;
}

void update_editor(editor_t* editor, screen_buffer* buffer, vec3_f camera_pos, vec3_f camera_front, mat4x4_f proj) {

    for (uint16_t i = 0; i < editor->curr_num_brushes; i++) {
        brush_t curr_brush = editor->brushes[i];

        for (uint8_t j = 0; j < curr_brush.curr_num_b_faces; j++) {
            brush_face_t curr_brush_face = curr_brush.b_faces[j];
        
            _draw_brush_face(curr_brush_face, buffer, camera_pos, camera_front, proj);
        }

    }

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
    editor->brushes[editor->curr_num_brushes++] = brush;

}

void editor_translate_brush(editor_t* editor, vec3_f trans_vec, int16_t brush_idx) {

    if (brush_idx < 0 || brush_idx > editor->curr_num_brushes) {
        perror("Invalid brush index.\n");
        return;
    }

    brush_t* brush = &editor->brushes[brush_idx];

    for (uint8_t f = 0; f < brush->curr_num_b_faces; f++) {
        brush_face_t* face = &brush->b_faces[f];

        face->p.distance += calculate_dot_product(face->p.normal, trans_vec);
        face->curr_ver = 0;
        face->curr_idx = 0;

    }

    _generate_brush_vertices(brush);

}

void editor_rotate_brush(editor_t* editor, axis_t axis, int16_t brush_idx) {

    if (brush_idx < 0 || brush_idx > editor->curr_num_brushes) {
        perror("Invalid brush index.\n");
        return;
    }

    mat3x3_f rot_mat = {0.0f};
    float_t angle_rad = convert_to_radians(90.0f);

    switch(axis) {
        case AXIS_X: {
            rot_mat = matrix3_rotation_x(angle_rad);
            break;
        }
        case AXIS_Y: {
            rot_mat = matrix3_rotation_y(angle_rad);
            break;
        }
        case AXIS_Z: {
            rot_mat = matrix3_rotation_z(angle_rad);
            break;
        }
        default: {
            return;
        }
    }

    brush_t* brush = &editor->brushes[brush_idx];
    vec3_f b_center = _get_brush_center(brush);
    printf("center : %f %f %f\n", b_center.x, b_center.y, b_center.z);

    for (uint8_t f = 0; f < brush->curr_num_b_faces; f++) {
        brush_face_t* face = &brush->b_faces[f];

        vec3_f old_normal = face->p.normal;

        //face->p.normal = multiply_vec3_mat3(face->p.normal, rot_mat);

        vec3_f rotated = multiply_vec3_mat3(old_normal, rot_mat);
        
        face->p.distance += calculate_dot_product(sub_vectors(rotated, old_normal), b_center);
        face->p.normal = rotated;

        face->curr_idx = 0;
        face->curr_ver = 0;

    }

    _generate_brush_vertices(brush);

}

void editor_translate_brush_face(editor_t* editor, int16_t brush_idx, int8_t brush_face_idx, bool translate_inward) {

    if (brush_idx < 0 || brush_idx > editor->curr_num_brushes) {
        perror("Invalid brush index.\n");
        return;
    }

    brush_t* brush = &editor->brushes[brush_idx];

    if (brush_face_idx < 0 || brush_face_idx > brush->curr_num_b_faces) {
        perror("Invalid brush face index.\n");
        return;
    }

    brush_face_t* face = &brush->b_faces[brush_face_idx];
    vec3_f t_vec = face->p.normal;

    float_t denom = translate_inward ? -2.0f : 2.0f;

    face->p.distance += calculate_dot_product(face->p.normal, div_vector(t_vec, denom));

    for(uint8_t f = 0; f < brush->curr_num_b_faces; f++) {
        brush_face_t* b_face = &brush->b_faces[f];
        b_face->curr_ver = 0;
        b_face->curr_idx = 0;
    }

    _generate_brush_vertices(brush);

}

bool _check_point_inside_face(brush_face_t face, vec3_f intersection) {

    for (uint8_t v = 0; v < face.curr_ver; v++) {
        
        uint8_t next = (v + 1) % face.curr_ver;

        vertex_t a = face.vertices[v];
        vertex_t b = face.vertices[next];

        vec3_f edge = sub_vectors(b.pos, a.pos);
        vec3_f to_point = sub_vectors(intersection, a.pos);

        vec3_f c = calculate_cross_product(edge, to_point);

        float_t side = calculate_dot_product(c, face.p.normal);

        if (side > -0.0001f) {
            return false;
        }

    }

    return true;

}

void editor_check_for_mousepick(editor_t* editor, ray_t ray) {
    
    float_t closest_t = FLT_MAX;
    int16_t selected_brush = -1;
    int8_t  selected_face =  -1;

    for(uint16_t b = 0; b < editor->curr_num_brushes; b++) {
        brush_t curr_brush = editor->brushes[b];

        for (uint16_t bf = 0; bf < curr_brush.curr_num_b_faces; bf++) {
            brush_face_t b_face = curr_brush.b_faces[bf];
            vec3_f intersection = {0.0f};
            float_t t = 0.0f;

            if (!ray_plane_intersection(ray, b_face.p, &intersection, &t)) {
                continue;
            }

            if(!_check_point_inside_face(b_face, intersection)) {
                continue;
            }

            if (t < closest_t) {
                closest_t = t;
                selected_face = bf;
                selected_brush = b;
            }

        }

    }

    editor->selected.brush_idx = selected_brush;
    editor->selected.brush_face_idx = selected_face;

}
