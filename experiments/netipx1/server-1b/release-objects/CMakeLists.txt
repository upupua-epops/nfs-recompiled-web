cmake_minimum_required(VERSION 3.20)
project(nfs3_host_objects LANGUAGES CXX)

if(NOT EMSCRIPTEN OR NOT EXISTS "${HEADLESS_GENERATION}/headless_bindings.h")
    message(FATAL_ERROR "Use the pinned Emscripten SDK and a fresh prepare-headless-probe.py translation")
endif()

get_filename_component(NFS_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../../.." ABSOLUTE)
file(GLOB translated CONFIGURE_DEPENDS "${HEADLESS_GENERATION}/*.cpp")
add_library(nfs3_headless_objects OBJECT ${translated}
    "${NFS_ROOT}/src/nfs3hp/web_video_modes.cpp"
    "${NFS_ROOT}/src/nfs3hp/web_fog_menu.cpp"
    "${NFS_ROOT}/src/nfs3hp/web_config.cpp"
    "${NFS_ROOT}/src/nfs3hp/web_visibility.cpp")
target_include_directories(nfs3_headless_objects PRIVATE
    "${NFS_ROOT}/include" "${NFS_ROOT}/src/nfs3hp"
    "${NFS_ROOT}/experiments/headless" "${HEADLESS_GENERATION}")
target_compile_features(nfs3_headless_objects PRIVATE cxx_std_17)
target_compile_options(nfs3_headless_objects PRIVATE -O2 -g2 -pthread -msimd128 -msse2 -sUSE_SDL=3)
