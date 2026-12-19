cmake_minimum_required(VERSION 3.20)
project(VGMPlayUnity LANGUAGES C CXX)

set(LIBVGM_ROOT "${CMAKE_CURRENT_LIST_DIR}/libvgm" CACHE PATH "libvgm source directory")
if(NOT EXISTS "${LIBVGM_ROOT}/CMakeLists.txt")
    message(FATAL_ERROR "LIBVGM_ROOT does not contain CMakeLists.txt: ${LIBVGM_ROOT}")
endif()

# Only force libvgm build options when building standalone
if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    set(BUILD_LIBAUDIO OFF CACHE BOOL "" FORCE)
    set(BUILD_LIBEMU ON CACHE BOOL "" FORCE)
    set(BUILD_LIBPLAYER ON CACHE BOOL "" FORCE)
    set(BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(BUILD_PLAYER OFF CACHE BOOL "" FORCE)
    set(BUILD_VGM2WAV OFF CACHE BOOL "" FORCE)
    set(LIBRARY_TYPE STATIC CACHE STRING "" FORCE)
    set(USE_SANITIZERS OFF CACHE BOOL "" FORCE)
    if(WIN32 OR ANDROID OR EMSCRIPTEN)
        set(UTIL_CHARCNV_ICONV OFF CACHE BOOL "" FORCE)
    endif()
endif()

# Prevent libvgm's WIN32 block from binding the bundled x86 libiconv.lib on x64/Win32
if(WIN32 AND NOT UTIL_CHARCNV_ICONV)
    set(Iconv_INCLUDE_DIR "" CACHE PATH "" FORCE)
    set(Iconv_LIBRARY "" CACHE FILEPATH "" FORCE)
endif()

set(CMAKE_POSITION_INDEPENDENT_CODE ON)
add_subdirectory("${LIBVGM_ROOT}" "${CMAKE_BINARY_DIR}/libvgm" EXCLUDE_FROM_ALL)

find_package(Threads REQUIRED)

set(VGM_WRAPPER_SOURCES VGMPlayUnity.cpp VGMPlayUnity.h)

if((APPLE AND CMAKE_SYSTEM_NAME STREQUAL "iOS") OR EMSCRIPTEN)
    add_library(VGMPlayUnity STATIC ${VGM_WRAPPER_SOURCES})
else()
    add_library(VGMPlayUnity SHARED ${VGM_WRAPPER_SOURCES})
endif()

target_compile_features(VGMPlayUnity PRIVATE cxx_std_17)
target_compile_definitions(VGMPlayUnity PRIVATE VGMPLAYUNITY_EXPORTS)

target_include_directories(VGMPlayUnity PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}"
    "${LIBVGM_ROOT}"
    "${CMAKE_BINARY_DIR}/libvgm"
)

if(ANDROID OR EMSCRIPTEN)
    if(NOT UTIL_CHARCNV_ICONV)
        set(CPCONV_STUB_C "${CMAKE_BINARY_DIR}/cpconv_stub.c")
        file(WRITE "${CPCONV_STUB_C}"
            "#include <stddef.h>\n"
            "#include <stdlib.h>\n"
            "#include <string.h>\n"
            "typedef struct _codepage_conv CPCONV;\n"
            "int CPConv_Init(CPCONV** retCPConv, const char* cpName) {\n"
            "    if (retCPConv) { *retCPConv = NULL; }\n"
            "    (void)cpName;\n"
            "    return 0;\n"
            "}\n"
            "void CPConv_Deinit(CPCONV* cpc) {\n"
            "    (void)cpc;\n"
            "}\n"
            "void CPConv_StrConvert(CPCONV* cpc, char** dstStr, const char* srcStr) {\n"
            "    (void)cpc;\n"
            "    if (!dstStr) { return; }\n"
            "    if (!srcStr) { *dstStr = NULL; return; }\n"
            "    size_t len = strlen(srcStr) + 1;\n"
            "    char* copy = (char*)malloc(len);\n"
            "    if (copy) { memcpy(copy, srcStr, len); }\n"
            "    *dstStr = copy;\n"
            "}\n"
        )
        target_sources(VGMPlayUnity PRIVATE "${CPCONV_STUB_C}")
    endif()
endif()

if(ANDROID)
    get_filename_component(NDK_LLVM_BIN "${CMAKE_CXX_COMPILER}" DIRECTORY)
    set(NDK_LIB_CANDIDATES
        "${CMAKE_SYSROOT}/usr/lib/aarch64-linux-android"
        "${NDK_LLVM_BIN}/../lib/aarch64-linux-android"
    )

    set(NDK_CXX_LIBS "")
    foreach(dir IN LISTS NDK_LIB_CANDIDATES)
        foreach(lib IN ITEMS libc++_static.a libc++abi.a libunwind.a)
            if(EXISTS "${dir}/${lib}" AND NOT "${dir}/${lib}" IN_LIST NDK_CXX_LIBS)
                list(APPEND NDK_CXX_LIBS "${dir}/${lib}")
            endif()
        endforeach()
    endforeach()

    if(NOT NDK_CXX_LIBS)
        message(FATAL_ERROR "Could not locate NDK libc++_static.a under: ${NDK_LIB_CANDIDATES}")
    endif()

    target_link_libraries(VGMPlayUnity PRIVATE
        "-Wl,--start-group"
        vgm-player
        vgm-emu
        vgm-utils
        ${NDK_CXX_LIBS}
        "-Wl,--end-group"
        Threads::Threads
        log
    )
    target_link_options(VGMPlayUnity PRIVATE "-Wl,--no-undefined")
else()
    target_link_libraries(VGMPlayUnity PRIVATE
        vgm-player
        vgm-emu
        vgm-utils
        Threads::Threads
    )
endif()

set_target_properties(VGMPlayUnity PROPERTIES
    OUTPUT_NAME "VGMPlayUnity"
    POSITION_INDEPENDENT_CODE ON
)

if(EMSCRIPTEN)
    target_compile_options(VGMPlayUnity PRIVATE -fexceptions)
elseif(APPLE)
    set_target_properties(VGMPlayUnity PROPERTIES
        INSTALL_NAME_DIR "@rpath"
        BUILD_WITH_INSTALL_RPATH ON
    )
endif()