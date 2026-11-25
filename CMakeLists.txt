cmake_minimum_required(VERSION 3.5)
project(snowy_forest_gi)

set(CMAKE_CXX_STANDARD 17)
find_package(OpenGL REQUIRED)
find_package(Threads REQUIRED)

add_subdirectory(external)

include_directories(
    external/tinygltf-2.9.3/
    external/glfw-3.1.2/include/
    external/glm-0.9.7.1/
    external/glad-opengl-3.3/include/
    external/stb/
    src/
)

file(GLOB_RECURSE PROJECT_SOURCES "src/*.cpp")

add_executable(snowy_forest_gi ${PROJECT_SOURCES})
target_link_libraries(snowy_forest_gi ${OPENGL_LIBRARY} glfw glad Threads::Threads)