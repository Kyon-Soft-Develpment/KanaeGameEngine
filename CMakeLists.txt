cmake_minimum_required(VERSION 3.20)

project(KanaeGameEngine)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Compiler-specific options
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang" OR CMAKE_CXX_COMPILER_ID MATCHES "GNU")
    add_compile_options(-Wno-c++98-compat -Wno-c++98-compat-pedantic -Wno-poison-system-directories)
elseif(MSVC)
    # Windows-specific MSVC flags
    add_compile_options(/W3)
    add_compile_definitions(
        WIN32_LEAN_AND_MEAN
        NOMINMAX
        _CRT_SECURE_NO_WARNINGS
        VK_USE_PLATFORM_WIN32_KHR
    )
endif()

# Options
option(BUILD_SHARED_LIBS "Build shared libraries" OFF)
option(KANAE_BUILD_EXAMPLES "Build example projects" OFF)

# Dependencies
include(FetchContent)

# Set timeout and retry for FetchContent operations
set(FETCHCONTENT_QUIET OFF)
set(FETCHCONTENT_UPDATES_DISCONNECTED ON)

# JSON for Modern C++
find_package(nlohmann_json QUIET)
if(NOT nlohmann_json_FOUND)
    FetchContent_Declare(
        json
        GIT_REPOSITORY https://github.com/nlohmann/json.git
        GIT_TAG v3.11.3
        TIMEOUT 30
        GIT_SHALLOW TRUE
    )
    set(JSON_BuildTests OFF CACHE INTERNAL "")
    set(JSON_Install OFF CACHE INTERNAL "")
    FetchContent_MakeAvailable(json)
endif()

# Find Vulkan first
set(VULKAN_SDK "C:/VulkanSDK/1.4.321.1")
set(ENV{VULKAN_SDK} "C:/VulkanSDK/1.4.321.1")
find_package(Vulkan REQUIRED)

# GLFW for window management with Vulkan support
FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.4
    TIMEOUT 30
    GIT_SHALLOW TRUE
)

# Configure GLFW build options
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(glfw)

# GLM for math operations
FetchContent_Declare(
    glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.1
    TIMEOUT 30
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(glm)

# ImGui
FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.89.9
    TIMEOUT 30
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(imgui)

# Native File Dialog
FetchContent_Declare(
    nativefiledialog
    GIT_REPOSITORY https://github.com/mlabbe/nativefiledialog.git
    GIT_TAG master
    TIMEOUT 30
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(nativefiledialog)

# Vulkan was already found above

# Create ImGui implementation library
add_library(imgui_impl STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_demo.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_vulkan.cpp
)
target_include_directories(imgui_impl PUBLIC
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
)
target_link_libraries(imgui_impl PUBLIC
    glfw
    Vulkan::Vulkan
)

# Create Native File Dialog library
if(WIN32)
    add_library(nfd STATIC
        ${nativefiledialog_SOURCE_DIR}/src/nfd_common.c
        ${nativefiledialog_SOURCE_DIR}/src/nfd_win.cpp
    )
    target_include_directories(nfd PUBLIC
        ${nativefiledialog_SOURCE_DIR}/src/include
    )
    target_link_libraries(nfd PRIVATE
        ole32 oleaut32 uuid shell32
    )
elseif(APPLE)
    add_library(nfd STATIC
        ${nativefiledialog_SOURCE_DIR}/src/nfd_common.c
        ${nativefiledialog_SOURCE_DIR}/src/nfd_cocoa.m
    )
    target_include_directories(nfd PUBLIC
        ${nativefiledialog_SOURCE_DIR}/src/include
    )
    target_link_libraries(nfd PRIVATE
        "-framework AppKit"
    )
elseif(UNIX)
    add_library(nfd STATIC
        ${nativefiledialog_SOURCE_DIR}/src/nfd_common.c
        ${nativefiledialog_SOURCE_DIR}/src/nfd_gtk.c
    )
    target_include_directories(nfd PUBLIC
        ${nativefiledialog_SOURCE_DIR}/src/include
    )
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(GTK3 REQUIRED gtk+-3.0)
    target_include_directories(nfd PRIVATE ${GTK3_INCLUDE_DIRS})
    target_link_libraries(nfd PRIVATE ${GTK3_LIBRARIES})
endif()

# Create engine library
add_library(KanaeEngine STATIC
    CoreEngine/Graphics/VulkanContext.cpp
    CoreEngine/Graphics/GraphicsDevice.cpp
    CoreEngine/Graphics/Material.cpp
    CoreEngine/Graphics/VulkanMesh.cpp
    CoreEngine/Graphics/PrimitiveMeshGenerator.cpp
    CoreEngine/Graphics/CubeMap.cpp
    CoreEngine/Engine.cpp
    CoreEngine/Renderer/VulkanRenderer.cpp
    CoreEngine/Resource/VulkanResourceManager.cpp
    CoreEngine/Launcher/Launcher.cpp
    CoreEngine/Scene/Scene.cpp
    CoreEngine/Scene/Entity.cpp
    CoreEngine/Scene/Components/Transform.cpp
    CoreEngine/Scene/Components/MeshComponent.cpp
    CoreEngine/Scene/Components/CameraComponent.cpp
    CoreEngine/Scene/Components/CameraController.cpp
    CoreEngine/Scene/Components/LightComponent.cpp
    CoreEngine/Scene/Components/ReflectionProbeComponent.cpp
    CoreEngine/Input/Input.cpp
    CoreEngine/UI/EditorUI.cpp
)
target_include_directories(KanaeEngine PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${glm_SOURCE_DIR}
)
target_compile_definitions(KanaeEngine PUBLIC
    GLM_ENABLE_EXPERIMENTAL
)
target_link_libraries(KanaeEngine PUBLIC
    glfw
    Vulkan::Vulkan
    imgui_impl
    nlohmann_json::nlohmann_json
    nfd
    glm
)

# Copy icon file to build directory
configure_file(${CMAKE_SOURCE_DIR}/Logos/kanae_new.ico ${CMAKE_BINARY_DIR}/kanae.ICO COPYONLY)

# Copy shaders to build directory
file(COPY ${CMAKE_SOURCE_DIR}/shaders DESTINATION ${CMAKE_BINARY_DIR}/Release)
file(COPY ${CMAKE_SOURCE_DIR}/shaders DESTINATION ${CMAKE_BINARY_DIR}/Debug)

# Create launcher executable
add_executable(KanaeLauncher
    CoreEngine/Launcher/main.cpp
    KanaeLauncher.rc
)
target_link_libraries(KanaeLauncher PRIVATE
    KanaeEngine
)

# Build examples
if(KANAE_BUILD_EXAMPLES)
    add_subdirectory(Examples)
endif()