cmake_minimum_required(VERSION 3.20)

project(raytracer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)

configure_file(examples/pyramid.obj examples/pyramid.obj COPYONLY)
configure_file(examples/scene.json examples/scene.json COPYONLY)
file(COPY examples/set-1 DESTINATION "${PROJECT_BINARY_DIR}/examples")

add_library(raytracer_core
    src/colour/colour.cpp
    src/geometry/plane.cpp
    src/geometry/ray.cpp
    src/geometry/sphere.cpp
    src/geometry/triangle.cpp
    src/geometry/triangle_mesh.cpp
    src/image/image.cpp
    src/input/obj_loader.cpp
    src/input/scene_loader.cpp
    src/material/material.cpp
    src/math/vector.cpp
    src/network/controller.cpp
    src/network/protocol.cpp
    src/network/tcp_socket.cpp
    src/network/worker.cpp
    src/output/jpeg_saver.cpp
    src/output/png_saver.cpp
    src/render/camera.cpp
    src/render/trace.cpp
    src/scene/scene.cpp
)
target_include_directories(raytracer_core PUBLIC include src)
target_link_libraries(raytracer_core PUBLIC Threads::Threads)
if(WIN32)
    target_link_libraries(raytracer_core PRIVATE ws2_32)
endif()

include(FetchContent)

FetchContent_Declare(
    lodepng
    GIT_REPOSITORY https://github.com/lvandeve/lodepng.git
    GIT_TAG        7b2893e35891c0c85bee5595caafaf3c2044b409
)
FetchContent_Declare(
    stb
    GIT_REPOSITORY https://github.com/nothings/stb.git
    GIT_TAG        f0569113c93ad095470c54bf34a17b36646bbbb5
)
FetchContent_Declare(
    nlohmann_json
    URL      https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
    URL_HASH SHA256=42f6e95cad6ec532fd372391373363b62a14af6d771056dbfc86160e6dfff7aa
)
FetchContent_MakeAvailable(lodepng stb nlohmann_json)

add_library(lodepng STATIC ${lodepng_SOURCE_DIR}/lodepng.cpp)
target_include_directories(lodepng PUBLIC ${lodepng_SOURCE_DIR})

add_library(stb_headers INTERFACE)
target_include_directories(stb_headers SYSTEM INTERFACE "${stb_SOURCE_DIR}")

target_link_libraries(raytracer_core PRIVATE lodepng stb_headers nlohmann_json::nlohmann_json)

add_executable(raytracer
    src/main.cpp
)
target_link_libraries(raytracer PRIVATE raytracer_core)

add_custom_target(run
    COMMAND $<TARGET_FILE:raytracer>
    DEPENDS raytracer
    WORKING_DIRECTORY ${PROJECT_BINARY_DIR}
    USES_TERMINAL
)

include(CTest)

if(BUILD_TESTING)
    include(FetchContent)

    FetchContent_Declare(
        Catch2
        GIT_REPOSITORY https://github.com/catchorg/Catch2.git
        GIT_TAG v3.8.1
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(Catch2)

    add_subdirectory(tests)
endif()
