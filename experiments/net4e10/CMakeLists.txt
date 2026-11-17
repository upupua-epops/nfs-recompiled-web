cmake_minimum_required(VERSION 3.20)
project(net4e10_main_harness LANGUAGES C CXX)
if(NOT EMSCRIPTEN)
 message(FATAL_ERROR "Ready diagnostic requires existing Emscripten")
endif()
get_filename_component(NFS_ROOT "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)

set(NET4D2B_FIXTURE "${NFS_ROOT}/build/net4d2b-frontend-fixture-v3")
set(NET4D2B_CORE "${NFS_ROOT}/build/web-net4e10-v1/libnfs_core.a")
add_executable(net4e10_main "${NFS_ROOT}/tests/net4e10_main_init.cpp")
target_compile_features(net4e10_main PRIVATE cxx_std_17)
target_include_directories(net4e10_main PRIVATE "${NFS_ROOT}/include" "${NFS_ROOT}/experiments/net1" "${NFS_ROOT}/experiments/net4d2b" "${NET4D2B_FIXTURE}")
target_compile_definitions(net4e10_main PRIVATE NFS_NET1_TEST=1 NFS_NET3_AUTOMATIC_ROLE=1 NFS_NET4B_THREE_LOBBY=1 NFS_WEB_PERFORMANCE=1 WITH_MMX)
target_compile_options(net4e10_main PRIVATE -O2 -g2 -Wall -Wextra -Werror -pthread -msimd128 -msse2 -sUSE_SDL=3)
target_link_libraries(net4e10_main PRIVATE "${NET4D2B_CORE}")
target_link_options(net4e10_main PRIVATE -O2 -g2 -pthread -msimd128 -msse2 -sUSE_SDL=3 -lwebsocket.js -lidbfs.js
 -sPROXY_TO_PTHREAD=1 -sPTHREAD_POOL_SIZE=4 -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=268435456
 -sSTACK_SIZE=4194304 -sDEFAULT_PTHREAD_STACK_SIZE=4194304 -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2
 -sGL_ENABLE_GET_PROC_ADDRESS=1 -sOFFSCREEN_FRAMEBUFFER=1 -sASSERTIONS=1 -sINVOKE_RUN=0 -sEXIT_RUNTIME=1
 "-sEXPORTED_FUNCTIONS=_main,_malloc,_free,_net4e10_main_setup,_net4e10_main_state"
 "-sEXPORTED_RUNTIME_METHODS=callMain,FS,HEAPU8,HEAPU32,UTF8ToString"
 -Wl,--wrap=emscripten_wait_for_call_v -Wl,--wrap=emscripten_async_run_in_main_thread)
set_target_properties(net4e10_main PROPERTIES SUFFIX ".js")
