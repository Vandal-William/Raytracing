include(FetchContent)
FetchContent_Declare(
  Catch2
  GIT_REPOSITORY https://github.com/catchorg/Catch2.git
  GIT_TAG v3.5.2
)
FetchContent_MakeAvailable(Catch2)

add_executable(raytracer_tests
  test_helpers.cpp
  math/test_vector.cpp
  colour/test_colour.cpp
  material/test_material.cpp
  geometry/test_ray.cpp
  geometry/test_sphere.cpp
  geometry/test_plane.cpp
  geometry/test_triangle.cpp
  scene/test_scene.cpp
  scene/test_scene_loader.cpp
  render/test_camera.cpp
  render/test_trace.cpp
  image/test_image.cpp
  output/test_png_saver.cpp
  output/test_jpeg_saver.cpp
  geometry/test_mesh.cpp
  encoding/test_base64.cpp
  encoding/test_sha256.cpp
  protocol/test_messages.cpp
  net/test_tcp.cpp
  worker/fake_connection.cpp
  worker/test_worker.cpp
)
target_include_directories(raytracer_tests PRIVATE ${CMAKE_SOURCE_DIR}/tests)
target_compile_definitions(raytracer_tests PRIVATE FIXTURES_DIR="${CMAKE_SOURCE_DIR}/tests/fixtures")
target_link_libraries(raytracer_tests PRIVATE raytracer_core lodepng stb_image_write nlohmann_json::nlohmann_json Catch2::Catch2WithMain)

list(APPEND CMAKE_MODULE_PATH "${catch2_SOURCE_DIR}/extras")
include(Catch)
catch_discover_tests(raytracer_tests)
