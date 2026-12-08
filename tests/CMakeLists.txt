add_executable(raytracer_tests
    colour/test_colour.cpp
    geometry/test_plane.cpp
    geometry/test_ray.cpp
    geometry/test_sphere.cpp
    geometry/test_triangle.cpp
    geometry/test_triangle_mesh.cpp
    image/test_image.cpp
    input/test_obj_loader.cpp
    input/test_scene_loader.cpp
    material/test_material.cpp
    math/test_vector.cpp
    network/test_handshake.cpp
    output/test_jpeg_saver.cpp
    output/test_png_saver.cpp
    render/test_camera.cpp
    render/test_trace.cpp
    scene/test_scene.cpp
    test_helpers.cpp
)
target_include_directories(raytracer_tests PRIVATE
    "${PROJECT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}"
)
target_compile_definitions(raytracer_tests PRIVATE
    RAYTRACER_SOURCE_DIR="${PROJECT_SOURCE_DIR}"
)
target_link_libraries(raytracer_tests PRIVATE raytracer_core Catch2::Catch2WithMain lodepng stb_headers)

add_test(NAME raytracer_tests COMMAND raytracer_tests)
