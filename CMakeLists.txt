cmake_minimum_required(VERSION 3.20)

project(RealEngine VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Dependencies
include(FetchContent)

set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 5.5
    GIT_SHALLOW TRUE
    GIT_SUBMODULES ""
)

FetchContent_MakeAvailable(raylib)
target_compile_definitions(raylib PRIVATE SUPPORT_FILEFORMAT_JPG=1)

# Dear ImGui
FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.92.7-docking
    GIT_SHALLOW TRUE
    GIT_SUBMODULES ""
)

FetchContent_MakeAvailable(imgui)

# rlImGui
FetchContent_Declare(
    rlimgui
    GIT_REPOSITORY https://github.com/raylib-extras/rlImGui.git
    GIT_TAG Raylib_5_5
    GIT_SHALLOW TRUE
    GIT_SUBMODULES ""
)

FetchContent_MakeAvailable(rlimgui)

# GUI library
add_library(engine_gui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/misc/cpp/imgui_stdlib.cpp
    ${rlimgui_SOURCE_DIR}/rlImGui.cpp
)

target_include_directories(engine_gui PUBLIC
    ${imgui_SOURCE_DIR}
    ${rlimgui_SOURCE_DIR}
)

target_link_libraries(engine_gui PUBLIC raylib)

# Engine executable
add_executable(RealEngine
    src/main.cpp
    src/core/Engine.cpp
    src/editor/Editor.cpp
    src/editor/panels/EditorPanel.cpp
    src/editor/panels/HierarchyPanel.cpp
    src/editor/panels/ViewportPanel.cpp
    src/editor/panels/InspectorPanel.cpp
    src/editor/panels/ProjectPanel.cpp
    src/editor/panels/ConsolePanel.cpp
)

add_library(engine_scene STATIC src/scene/Entity.cpp src/scene/Scene.cpp)
target_include_directories(engine_scene PUBLIC src)
target_link_libraries(engine_scene PUBLIC raylib)
add_library(engine_graphics STATIC
    src/graphics/Renderer2D.cpp
    src/graphics/ResourceManager.cpp
)
target_link_libraries(engine_graphics PUBLIC engine_scene)
target_link_libraries(RealEngine PRIVATE engine_gui engine_graphics)

include(CTest)
if(BUILD_TESTING)
    add_executable(SceneTests tests/SceneTests.cpp)
    target_link_libraries(SceneTests PRIVATE engine_scene)
    add_test(NAME SceneTests COMMAND SceneTests)
    add_executable(GraphicsTests tests/GraphicsTests.cpp)
    target_link_libraries(GraphicsTests PRIVATE engine_graphics)
    add_test(NAME GraphicsTests COMMAND GraphicsTests)
endif()
