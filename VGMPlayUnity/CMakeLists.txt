cmake_minimum_required(VERSION 3.20)
project(VGMPlayUnity LANGUAGES C CXX)

# Build libvgm from source for the active target. Do not link the Windows
# prebuilt DLLs that were used by the original project.
set(LIBVGM_ROOT "${CMAKE_CURRENT_LIST_DIR}/../libvgm" CACHE PATH "libvgm source directory")

set(BUILD_LIBAUDIO OFF CACHE BOOL "" FORCE)
set(BUILD_LIBEMU ON CACHE BOOL "" FORCE)
set(BUILD_LIBPLAYER ON CACHE BOOL "" FORCE)
set(BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(BUILD_PLAYER OFF CACHE BOOL "" FORCE)
set(BUILD_VGM2WAV OFF CACHE BOOL "" FORCE)
set(LIBRARY_TYPE STATIC CACHE STRING "" FORCE)
set(USE_SANITIZERS OFF CACHE BOOL "" FORCE)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

add_subdirectory("${LIBVGM_ROOT}" "${CMAKE_BINARY_DIR}/libvgm")
find_package(Threads REQUIRED)

if((APPLE AND CMAKE_SYSTEM_NAME STREQUAL "iOS") OR EMSCRIPTEN)
    # Unity iOS plugins are linked into the application executable.
    add_library(VGMPlayUnity STATIC VGMPlayUnity.cpp VGMPlayUnity.h)
else()
    add_library(VGMPlayUnity SHARED VGMPlayUnity.cpp VGMPlayUnity.h)
endif()

target_compile_features(VGMPlayUnity PRIVATE cxx_std_14)
if(EMSCRIPTEN)
    # Unity consumes this archive as a WebGL native plugin. Keep C++ exceptions
    # enabled because libvgm and the wrapper use exception-safe cleanup paths.
    target_compile_options(VGMPlayUnity PRIVATE -fexceptions)
endif()
target_compile_definitions(VGMPlayUnity PRIVATE VGMPLAYUNITY_EXPORTS)
target_include_directories(VGMPlayUnity PRIVATE "${LIBVGM_ROOT}")
target_link_libraries(VGMPlayUnity PRIVATE vgm-player vgm-emu vgm-utils Threads::Threads)
set_target_properties(VGMPlayUnity PROPERTIES
    OUTPUT_NAME "VGMPlayUnity"
    POSITION_INDEPENDENT_CODE ON
    CXX_VISIBILITY_PRESET default
    VISIBILITY_INLINES_HIDDEN OFF
)

if(ANDROID)
    # Android's NDK supplies the C/C++ runtime. Keep all libvgm code in this
    # one .so so Unity only has one plugin to load.
    target_link_options(VGMPlayUnity PRIVATE "-Wl,--no-undefined")
endif()

if(APPLE)
    set_target_properties(VGMPlayUnity PROPERTIES
        INSTALL_NAME_DIR "@rpath"
        BUILD_WITH_INSTALL_RPATH ON
    )
endif()
