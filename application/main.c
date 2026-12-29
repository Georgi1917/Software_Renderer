#include <SDL3/SDL.h>

#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <malloc.h>
#include <math.h>
#include <stdlib.h>
#include <time.h>

#include "draw.h"
#include "mesh.h"
#include "texture_t.h"
#include "colors.h"
#include "struct_utils.h"
#include "editor.h"

float_t get_time() {
    return (float_t)SDL_GetTicks() / 1000.0f + (float_t)SDL_GetTicksNS() * 1e-9;
}

int main(void)
{
    screen_buffer *back_buffer = init_screen_buffer(800, 800);
    editor_t* editor = init_editor();
    bool editor_mode = false;

    if (back_buffer == NULL) {
        fprintf(stderr, "Could not create screen buffer\n");
        return 1;
    }

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        free_screen_buffer(back_buffer);
        return 1;
    }

    SDL_Window *window = SDL_CreateWindow(
        "Software Renderer",
        back_buffer->width,
        back_buffer->height,
        SDL_WINDOW_RESIZABLE
    );

    if (window == NULL) {
        fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        free_screen_buffer(back_buffer);
        return 1;
    }

    SDL_Renderer *renderer = SDL_CreateRenderer(window, "software");
    printf("Using rendering backend : %s\n", SDL_GetRendererName(renderer));

    if (renderer == NULL) {
        fprintf(stderr, "SDL_CreateRenderer failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        free_screen_buffer(back_buffer);
        return 1;
    }

    SDL_Texture *texture = SDL_CreateTexture(
        renderer,
        SDL_PIXELFORMAT_BGRA32,
        SDL_TEXTUREACCESS_STREAMING,
        back_buffer->width,
        back_buffer->height
    );

    if (texture == NULL) {
        fprintf(stderr, "SDL_CreateTexture failed: %s\n", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        free_screen_buffer(back_buffer);
        return 1;
    }

    SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_NONE);

    bool running = true;
    SDL_Event event;

    mat4x4_f proj = perspective(convert_to_radians(90.0f), (float)back_buffer->width / (float)back_buffer->height, 1.0f, 1000.0f);

    vec3_f camera = {0.0f, 0.0f, 0.0f};
    vec3_f camera_front = {0.0f, 0.0f, 1.0f};
    vec3_f direction = {0.0f};

    float_t f_yaw = 90.0f;
    float_t f_pitch = 0.0f;

    float_t prev = get_time();
    texture_t* tex = load_texture("assets/diamond_ore.jpg");

    brush_face_t b_faces[] = {
        (brush_face_t){(vec3_f){1.0f, 0.0f, 0.0f}, 7.0f, WHITE, 0, 0},
        (brush_face_t){(vec3_f){-1.0f, 0.0f, 0.0f}, 7.0f, DARKGREEN, 0, 0},
        (brush_face_t){(vec3_f){0.0f, 1.0f, 0.0f}, 5.0f, VIOLET, 0, 0},
        (brush_face_t){(vec3_f){0.0f, -1.0f, 0.0f}, 5.0f, MAGENTA, 0, 0},
        (brush_face_t){(vec3_f){0.0f, 0.0f, 1.0f}, 7.0f, GOLD, 0, 0},
        (brush_face_t){(vec3_f){0.0f, 0.0f, -1.0f}, 7.0f, DARKBLUE, 0, 0},
    };

    editor_add_brush(editor, b_faces, 6);

    bool editor_translation_mode_brush =  false;
    bool editor_translation_mode_b_face = false;
    uint8_t curr_rot_axis = 0;

    while (running) {

        float_t curr = get_time();
        float_t dt = curr - prev;
        prev = curr;

        while (SDL_PollEvent(&event)) {

            switch (event.type) {

            case SDL_EVENT_QUIT:
                running = false;
                break;

            case SDL_EVENT_KEY_DOWN:
                if (event.key.key == SDLK_ESCAPE) {
                    running = false;
                }
                break;

            case SDL_EVENT_MOUSE_BUTTON_DOWN: {
                if (event.button.button == SDL_BUTTON_LEFT) {
                    ray_t ray = cast_ray(event.button.x, event.button.y, back_buffer->width, back_buffer->height, 
                                         camera, camera_front, proj);
                    editor_check_for_mousepick(editor, ray);
                }
            }

            default:
                break;
            }
        }

        if (!running) {
            break;
        }

        const bool *keys = SDL_GetKeyboardState(NULL);

        direction.x = cosf(convert_to_radians(f_yaw)) * cosf(convert_to_radians(f_pitch));

        direction.y = sinf(convert_to_radians(f_pitch));

        direction.z = sinf(convert_to_radians(f_yaw)) * cosf(convert_to_radians(f_pitch));

        camera_front = normalize(direction);

        if (keys[SDL_SCANCODE_Q]) {
            camera.y += 10.0f * dt;
        }

        if (keys[SDL_SCANCODE_Z]) {
            camera.y -= 10.0f * dt;
        }

        if (keys[SDL_SCANCODE_W]) {
            camera = add_vectors(
                camera,
                mul_vector(camera_front, 5.0f * dt)
            );
        }

        if (keys[SDL_SCANCODE_S]) {
            camera = sub_vectors(
                camera,
                mul_vector(camera_front, 5.0f * dt)
            );
        }

        if (keys[SDL_SCANCODE_A]) {
            vec3_f up = {0.0f, 1.0f, 0.0f};
            camera = sub_vectors(
                camera, 
                mul_vector(normalize(
                    calculate_cross_product(camera_front, up)), -10.0f * dt)
            );
        }

        if (keys[SDL_SCANCODE_D]) {
            vec3_f up = {0.0f, 1.0f, 0.0f};
            camera = add_vectors(
                camera, 
                mul_vector(normalize(
                    calculate_cross_product(camera_front, up)), -10.0f * dt)
            );
        }

        if (!editor_translation_mode_b_face && 
            !editor_translation_mode_brush)
        {
            if (keys[SDL_SCANCODE_LEFT]) {
                f_yaw += 60.0f * dt;
            }

            if (keys[SDL_SCANCODE_RIGHT]) {
                f_yaw -= 60.0f * dt;
            }

            if (keys[SDL_SCANCODE_UP]) {
                f_pitch += 60.0f * dt;

                if (f_pitch > 89.0f) {
                    f_pitch = 89.0f;
                }
            }

            if (keys[SDL_SCANCODE_DOWN]) {
                f_pitch -= 60.0f * dt;

                if (f_pitch < -89.0f) {
                    f_pitch = -89.0f;
                }
            }   
        }

        static bool is_key_pressed_last_frame = false;
        bool is_key_pressed = keys[SDL_SCANCODE_E];

        if (is_key_pressed && !is_key_pressed_last_frame) {
            editor_mode = editor_mode ? false : true;
        }

        is_key_pressed_last_frame = is_key_pressed;

        clear_buffer(DARKGRAY, back_buffer);

        if (!editor_mode) {
            draw_cube(back_buffer, dt, (vec3_f){-6.0f, 0.0f, 5.0f}, proj, camera, camera_front);
            draw_cube(back_buffer, dt, (vec3_f){6.0f, 0.0f, 5.0f}, proj, camera, camera_front);
            draw_cube_tex(back_buffer, tex, (vec3_f){0.0f, 0.0f, 10.0f}, proj, camera, camera_front);
        }
        else {
            update_editor(editor, back_buffer, camera, camera_front, proj);

            static bool is_key_pressed_last_frame2 = false;

            if (keys[SDL_SCANCODE_R] && !is_key_pressed_last_frame2) {
                editor_rotate_brush(editor, curr_rot_axis, editor->selected.brush_idx);
            }

            if (keys[SDL_SCANCODE_T] && !is_key_pressed_last_frame2) {
                editor_translation_mode_brush = editor_translation_mode_brush ? false : true;
                editor_translation_mode_b_face = false;
            }

            if (keys[SDL_SCANCODE_Y] && !is_key_pressed_last_frame2) {
                editor_translation_mode_b_face = editor_translation_mode_b_face ? false : true;
                editor_translation_mode_brush = false;
            }

            if (editor_translation_mode_brush) {
                if (keys[SDL_SCANCODE_UP] && !is_key_pressed_last_frame2 && keys[SDL_SCANCODE_LCTRL]) {
                    editor_translate_brush(editor, (vec3_f){0.0f, 1.0f, 0.0f}, editor->selected.brush_idx);
                }
                if (keys[SDL_SCANCODE_DOWN] && !is_key_pressed_last_frame2 && keys[SDL_SCANCODE_LCTRL]) {
                    editor_translate_brush(editor, (vec3_f){0.0f, -1.0f, 0.0f}, editor->selected.brush_idx);
                }
                if (keys[SDL_SCANCODE_UP] && !is_key_pressed_last_frame2 && !keys[SDL_SCANCODE_LCTRL]) {
                    editor_translate_brush(editor, (vec3_f){0.0f, 0.0f, 1.0f}, editor->selected.brush_idx);
                }
                if (keys[SDL_SCANCODE_DOWN] && !is_key_pressed_last_frame2 && !keys[SDL_SCANCODE_LCTRL]) {
                    editor_translate_brush(editor, (vec3_f){0.0f, 0.0f, -1.0f}, editor->selected.brush_idx);
                }
                if (keys[SDL_SCANCODE_RIGHT] && !is_key_pressed_last_frame2) {
                    editor_translate_brush(editor, (vec3_f){1.0f, 0.0f, 0.0f}, editor->selected.brush_idx);
                }
                if (keys[SDL_SCANCODE_LEFT] && !is_key_pressed_last_frame2) {
                    editor_translate_brush(editor, (vec3_f){-1.0f, 0.0f, 0.0f}, editor->selected.brush_idx);
                }
            }

            if (editor_translation_mode_b_face) {
                if (keys[SDL_SCANCODE_RIGHT] && !is_key_pressed_last_frame2) {
                    editor_translate_brush_face(editor, editor->selected.brush_idx, editor->selected.brush_face_idx, false);
                }
                if (keys[SDL_SCANCODE_LEFT] && !is_key_pressed_last_frame2) {
                    editor_translate_brush_face(editor, editor->selected.brush_idx, editor->selected.brush_face_idx, true);
                }
            }

            if (keys[SDL_SCANCODE_U] && !is_key_pressed_last_frame2) {
                curr_rot_axis = (curr_rot_axis + 1) % 3;
            }

            is_key_pressed_last_frame2 = keys[SDL_SCANCODE_R] || keys[SDL_SCANCODE_T] || 
                                         keys[SDL_SCANCODE_Y] || keys[SDL_SCANCODE_U] ||
                                         keys[SDL_SCANCODE_RIGHT] || keys[SDL_SCANCODE_LEFT] ||
                                         keys[SDL_SCANCODE_UP] || keys[SDL_SCANCODE_DOWN];

        }

        //printf("Time : %f\r", dt);

        if (!SDL_UpdateTexture(
                texture,
                NULL,
                back_buffer->mem,
                back_buffer->width * 4)) {

            fprintf(stderr, "SDL_UpdateTexture failed: %s\n",
                    SDL_GetError());
            running = false;
            break;
        }

        SDL_RenderClear(renderer);
        SDL_RenderTexture(renderer, texture, NULL, NULL);
        SDL_RenderPresent(renderer);
    }

    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    free_texture(tex);
    free_screen_buffer(back_buffer);

    return 0;
}