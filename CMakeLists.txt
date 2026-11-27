
cmake_minimum_required(VERSION 3.15)

project(VulkanEngine)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Windows dùng thư viện trong external.
# Linux dùng thư viện được cài trong hệ thống, ví dụ /usr/local.
if(WIN32)
    list(PREPEND CMAKE_PREFIX_PATH "${CMAKE_SOURCE_DIR}/external")
endif()

find_package(Vulkan REQUIRED)
find_package(SDL3 CONFIG REQUIRED)
find_package(SDL3_image CONFIG REQUIRED)
find_package(SDL3_ttf CONFIG REQUIRED)
find_package(SDL3_mixer CONFIG REQUIRED)

file(GLOB HEADERS CONFIGURE_DEPENDS "include/*.h")
file(GLOB SOURCES CONFIGURE_DEPENDS "source/*.cpp")
file(GLOB IMGUI_BASE CONFIGURE_DEPENDS "external/imgui/*.cpp")

set(ALL_SOURCES
    ${HEADERS}
    ${SOURCES}
)

add_executable(VulkanEngine ${ALL_SOURCES})

target_include_directories(VulkanEngine PRIVATE
    include
    external/tinyobjloader
    external/SDL3/include
    external/SDL3_image/include
    external/SDL3_ttf/include
    external/SDL3_mixer/include
    external/temp_glm
    external/imgui
    external/imgui/backends
)

target_sources(VulkanEngine PRIVATE
    ${IMGUI_BASE}
    external/imgui/backends/imgui_impl_sdl3.cpp
    external/imgui/backends/imgui_impl_vulkan.cpp
    external/imgui/backends/imgui_impl_sdlrenderer3.cpp
    
)

target_link_libraries(VulkanEngine PRIVATE
    SDL3::SDL3
    SDL3_image::SDL3_image
    SDL3_ttf::SDL3_ttf
    SDL3_mixer::SDL3_mixer
    Vulkan::Vulkan
)

# Chỉ sao chép DLL và các tài nguyên cần thiết trên Windows.
if(WIN32)
    file(GLOB DLL_FILES CONFIGURE_DEPENDS
        "${CMAKE_SOURCE_DIR}/external/dll/x64/*.dll"
    )

    add_custom_command(TARGET VulkanEngine POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory
            "$<TARGET_FILE_DIR:VulkanEngine>/shaders"
	COMMAND ${CMAKE_COMMAND} -E make_directory
            "${CMAKE_BINARY_DIR}/shaders"
        COMMAND ${CMAKE_COMMAND} -E make_directory
            "$<TARGET_FILE_DIR:VulkanEngine>/assets"
        COMMAND ${CMAKE_COMMAND} -E make_directory
            "${CMAKE_BINARY_DIR}/assets"
	
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${DLL_FILES}
            "$<TARGET_FILE_DIR:VulkanEngine>"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/shaders"
            "$<TARGET_FILE_DIR:VulkanEngine>/shaders"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/shaders"
            "${CMAKE_BINARY_DIR}/shaders"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/assets"
            "$<TARGET_FILE_DIR:VulkanEngine>/assets"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/assets"
            "${CMAKE_BINARY_DIR}/assets"

        VERBATIM
    )
endif()

# Sao chép tài nguyên cho bản Linux.
if(UNIX AND NOT APPLE)
    add_custom_command(TARGET VulkanEngine POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/shaders"
            "$<TARGET_FILE_DIR:VulkanEngine>/shaders"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_SOURCE_DIR}/assets"
            "$<TARGET_FILE_DIR:VulkanEngine>/assets"
        VERBATIM
    )
endif()