cmake_minimum_required(VERSION 3.16)
project(Raytracing CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# LodePNG writes our PNG files. It has no CMake project of its own, so we build it here.
include(FetchContent)
FetchContent_Declare(
  lodepng
  GIT_REPOSITORY https://github.com/lvandeve/lodepng.git
  GIT_TAG        7b2893e35891c0c85bee5595caafaf3c2044b409
)
FetchContent_MakeAvailable(lodepng)
add_library(lodepng STATIC ${lodepng_SOURCE_DIR}/lodepng.cpp)
target_include_directories(lodepng PUBLIC ${lodepng_SOURCE_DIR})

# stb_image_write/stb_image write and read our JPEG files. Header-only, so no sources to build.
FetchContent_Declare(
  stb
  GIT_REPOSITORY https://github.com/nothings/stb.git
  GIT_TAG        f0569113c93ad095470c54bf34a17b36646bbbb
)
FetchContent_MakeAvailable(stb)
add_library(stb_image_write INTERFACE)
target_include_directories(stb_image_write INTERFACE ${stb_SOURCE_DIR})

# nlohmann/json reads our scene files. Header-only, and it has releases, so we pin a version tag.
FetchContent_Declare(
  nlohmann_json
  GIT_REPOSITORY https://github.com/nlohmann/json.git
  GIT_TAG        v3.11.3
)
FetchContent_MakeAvailable(nlohmann_json)

add_library(raytracer_core
    src/math/vector.cpp
    src/colour/colour.cpp
    src/material/material.cpp
    src/geometry/ray.cpp
    src/geometry/sphere.cpp
    src/geometry/plane.cpp
    src/geometry/triangle.cpp
    src/scene/scene.cpp
    src/render/camera.cpp
    src/render/trace.cpp
    src/image/image.cpp
    src/output/png_saver.cpp
    src/output/jpeg_saver.cpp
    src/io/obj_loader.cpp
    src/geometry/mesh.cpp
    src/io/scene_loader.cpp
    src/encoding/base64.cpp
    src/encoding/sha256.cpp
    src/protocol/messages.cpp
    src/net/tcp_connection.cpp
    src/net/tcp_listener.cpp
    src/worker/worker.cpp
)
target_include_directories(raytracer_core PUBLIC ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(raytracer_core PRIVATE lodepng stb_image_write nlohmann_json::nlohmann_json)

# The worker receives and renders in separate threads.
find_package(Threads REQUIRED)
target_link_libraries(raytracer_core PUBLIC Threads::Threads)

add_executable(raytracer src/main.cpp)
target_link_libraries(raytracer PRIVATE raytracer_core)

add_executable(worker src/worker_main.cpp)
target_link_libraries(worker PRIVATE raytracer_core)
# On Alpine a thread has a stack of only 128 KB, and trace() calls itself once per reflection.
# This gives threads 8 MB, as on other systems.
target_link_options(worker PRIVATE -Wl,-z,stack-size=8388608)

enable_testing()
add_subdirectory(tests)
