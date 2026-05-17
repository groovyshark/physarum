cmake_minimum_required(VERSION 3.14.0)

set(PROJECT_NAME physarum)
project(${PROJECT_NAME} VERSION 0.1.0 LANGUAGES C CXX)

file(GLOB_RECURSE SOURCES 
    "src/*.cpp" "src/*.hpp" 
    "src/*.cc" "src/*.h"
)

add_executable(${PROJECT_NAME} ${SOURCES})

set_target_properties(${PROJECT_NAME} PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
    # COMPILE_WARNING_AS_ERROR ON
)

if (MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4)
else()
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -pedantic)
endif()

if (XCODE)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        XCODE_GENERATE_SCHEME ON
        XCODE_SCHEME_ENABLE_GPU_FRAME_CAPTURE_MODE "Metal"
    )
endif()

if (EMSCRIPTEN)
    set_target_properties(${PROJECT_NAME} PROPERTIES SUFFIX ".html")
    target_link_options(${PROJECT_NAME} PRIVATE -sASYNCIFY)
endif()

if (NOT EMSCRIPTEN)
    add_subdirectory(external/glfw)
else()
    add_library(glfw INTERFACE)
    target_link_options(glfw INTERFACE -sUSE_GLFW=3)
endif()

add_subdirectory(external/webgpu)
add_subdirectory(external/glfw3webgpu)

include(FetchContent)
FetchContent_Declare(
    spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog
    GIT_TAG        v1.15.3
)
FetchContent_MakeAvailable(spdlog)

target_include_directories(${PROJECT_NAME} PRIVATE 
    "${CMAKE_SOURCE_DIR}/src"
)

target_link_libraries(${PROJECT_NAME} PRIVATE 
    webgpu
    glfw
    glfw3webgpu
    spdlog::spdlog_header_only
)

target_copy_webgpu_binaries(${PROJECT_NAME})

file(GLOB_RECURSE SHADER_FILES "shaders/*.wgsl")

target_sources(${PROJECT_NAME} PRIVATE ${SHADER_FILES})

add_custom_command(
    TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/shaders"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders"
    COMMENT "Synchronizing shaders to build directory..."
)