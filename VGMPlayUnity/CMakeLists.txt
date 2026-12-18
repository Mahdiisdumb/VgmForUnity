cmake_minimum_required(VERSION 3.20)

project(VGMPlayUnity LANGUAGES C CXX)

set(LIBVGM_ROOT "${CMAKE_CURRENT_LIST_DIR}/../libvgm" CACHE PATH
    "Path to the libvgm source/build directory")

set(LIBVGM_BIN "${LIBVGM_ROOT}/build-unity/bin/Release")

foreach(required_file
    "${LIBVGM_BIN}/vgm-utils_Win64.lib"
    "${LIBVGM_BIN}/vgm-utils_Win64.dll"
    "${LIBVGM_BIN}/vgm-emu_Win64.lib"
    "${LIBVGM_BIN}/vgm-emu_Win64.dll"
    "${LIBVGM_BIN}/vgm-player_Win64.lib"
    "${LIBVGM_BIN}/vgm-player_Win64.dll")
    if(NOT EXISTS "${required_file}")
        message(FATAL_ERROR
            "Missing libvgm build output: ${required_file}\n"
            "Build vgm-utils, vgm-emu, and vgm-player in Release x64 first.")
    endif()
endforeach()

add_library(vgm_utils SHARED IMPORTED GLOBAL)
set_target_properties(vgm_utils PROPERTIES
    IMPORTED_IMPLIB "${LIBVGM_BIN}/vgm-utils_Win64.lib"
    IMPORTED_LOCATION "${LIBVGM_BIN}/vgm-utils_Win64.dll")

add_library(vgm_emu SHARED IMPORTED GLOBAL)
set_target_properties(vgm_emu PROPERTIES
    IMPORTED_IMPLIB "${LIBVGM_BIN}/vgm-emu_Win64.lib"
    IMPORTED_LOCATION "${LIBVGM_BIN}/vgm-emu_Win64.dll")

add_library(vgm_player SHARED IMPORTED GLOBAL)
set_target_properties(vgm_player PROPERTIES
    IMPORTED_IMPLIB "${LIBVGM_BIN}/vgm-player_Win64.lib"
    IMPORTED_LOCATION "${LIBVGM_BIN}/vgm-player_Win64.dll")

add_library(VGMPlayUnity SHARED
    VGMPlayUnity.cpp
    VGMPlayUnity.h)

target_compile_features(VGMPlayUnity PRIVATE cxx_std_14)
target_compile_definitions(VGMPlayUnity PRIVATE VGMPLAYUNITY_EXPORTS)
target_include_directories(VGMPlayUnity PRIVATE "${LIBVGM_ROOT}")
target_link_libraries(VGMPlayUnity PRIVATE
    vgm_player
    vgm_emu
    vgm_utils)

set_target_properties(VGMPlayUnity PROPERTIES
    OUTPUT_NAME "VGMPlayUnity"
    WINDOWS_EXPORT_ALL_SYMBOLS OFF
    CXX_VISIBILITY_PRESET default
    VISIBILITY_INLINES_HIDDEN OFF)

add_custom_command(TARGET VGMPlayUnity POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${LIBVGM_BIN}/vgm-utils_Win64.dll"
        "$<TARGET_FILE_DIR:VGMPlayUnity>"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${LIBVGM_BIN}/vgm-emu_Win64.dll"
        "$<TARGET_FILE_DIR:VGMPlayUnity>"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${LIBVGM_BIN}/vgm-player_Win64.dll"
        "$<TARGET_FILE_DIR:VGMPlayUnity>"
    VERBATIM)
