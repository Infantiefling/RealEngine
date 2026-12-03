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

# nlohmann/json распространяется по лицензии MIT (LICENSE.MIT в исходниках).
FetchContent_Declare(nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.12.0
    GIT_SHALLOW TRUE
    GIT_SUBMODULES ""
)
FetchContent_MakeAvailable(nlohmann_json)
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
    src/editor/EditorStyle.cpp
    src/editor/Editor.cpp
    src/editor/EditorFiles.cpp
    src/editor/panels/GamePanel.cpp
    src/editor/panels/EditorPanel.cpp
    src/editor/panels/HierarchyPanel.cpp
    src/editor/panels/ViewportPanel.cpp
    src/editor/panels/InspectorPanel.cpp
    src/editor/panels/ProjectPanel.cpp
    src/editor/panels/ConsolePanel.cpp
)

add_library(engine_scene STATIC src/scene/Entity.cpp src/scene/Scene.cpp
    src/scene/Geometry2D.cpp src/physics/PhysicsSystem.cpp src/physics/SpatialQuery.cpp)
target_include_directories(engine_scene PUBLIC src)
target_link_libraries(engine_scene PUBLIC raylib)
add_library(engine_graphics STATIC
    src/graphics/Renderer2D.cpp
    src/graphics/ResourceManager.cpp
)
target_link_libraries(engine_graphics PUBLIC engine_scene)
add_library(engine_serialization STATIC src/serialization/SceneSerializer.cpp)
target_link_libraries(engine_serialization PUBLIC engine_scene PRIVATE nlohmann_json::nlohmann_json)
add_library(engine_runtime STATIC
    src/scene/SceneSession.cpp
    src/audio/AudioBank.cpp
    src/graphics/HudCanvas.cpp
    src/scripting/Input.cpp
    src/scripting/ScriptRegistry.cpp
    src/scripting/ScriptContext.cpp
    src/scripting/ScriptSystem.cpp
)
target_link_libraries(engine_runtime PUBLIC engine_serialization)
add_library(platformer_scripts STATIC examples/platformer/scripts/RegisterPlatformer.cpp)
target_include_directories(platformer_scripts PUBLIC examples/platformer/scripts)
target_link_libraries(platformer_scripts PUBLIC engine_runtime)
add_library(realdash_scripts STATIC examples/realdash/scripts/RegisterRealDash.cpp)
target_include_directories(realdash_scripts PUBLIC examples/realdash/scripts)
target_link_libraries(realdash_scripts PUBLIC engine_runtime)
target_link_libraries(RealEngine PRIVATE engine_gui engine_graphics platformer_scripts realdash_scripts)
add_custom_target(editor_fonts
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:RealEngine>/editor-fonts"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/src/editor/fonts/NotoSans-Regular.ttf"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/editor/fonts/OFL.txt"
            "$<TARGET_FILE_DIR:RealEngine>/editor-fonts"
    VERBATIM
)
add_dependencies(RealEngine editor_fonts)
add_custom_command(TARGET RealEngine POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:RealEngine>/licenses"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${nlohmann_json_SOURCE_DIR}/LICENSE.MIT"
            "$<TARGET_FILE_DIR:RealEngine>/licenses/nlohmann-json.txt"
    VERBATIM
)

include(CTest)
if(BUILD_TESTING)
    add_executable(RealDashTests tests/RealDashTests.cpp)
    target_link_libraries(RealDashTests PRIVATE realdash_scripts)
    add_test(NAME RealDashTests COMMAND RealDashTests "${CMAKE_CURRENT_SOURCE_DIR}/assets")

    add_executable(ScriptTests tests/ScriptTests.cpp)
    target_link_libraries(ScriptTests PRIVATE platformer_scripts)
    add_test(NAME ScriptTests COMMAND ScriptTests "${CMAKE_CURRENT_SOURCE_DIR}/assets")

    add_executable(PhysicsTests tests/PhysicsTests.cpp)
    target_link_libraries(PhysicsTests PRIVATE engine_runtime)
    add_test(NAME PhysicsTests COMMAND PhysicsTests "${CMAKE_CURRENT_SOURCE_DIR}/assets/scenes/PhysicsLab.scene.json")
    add_executable(SceneTests tests/SceneTests.cpp)
    target_link_libraries(SceneTests PRIVATE engine_scene)
    add_test(NAME SceneTests COMMAND SceneTests)
    add_executable(GraphicsTests tests/GraphicsTests.cpp)
    target_link_libraries(GraphicsTests PRIVATE engine_graphics)
    add_test(NAME GraphicsTests COMMAND GraphicsTests)
    add_executable(SerializationTests tests/SerializationTests.cpp)
    target_link_libraries(SerializationTests PRIVATE engine_runtime nlohmann_json::nlohmann_json)
    add_test(NAME SerializationTests COMMAND SerializationTests)
endif()
