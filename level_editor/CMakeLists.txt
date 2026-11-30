add_library(cc_level_editor STATIC editor.c)

target_include_directories(cc_level_editor PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(cc_level_editor PUBLIC cc_draw_static cc_h_math_static)