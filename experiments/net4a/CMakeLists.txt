cmake_minimum_required(VERSION 3.20)
project(net4a_transport LANGUAGES C CXX)
if(NOT EMSCRIPTEN)
 message(FATAL_ERROR "NET-4A is an isolated Node/WASM transport test")
endif()
get_filename_component(NFS_ROOT "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
set(NET4A_CORE "" CACHE FILEPATH "Unchanged existing nfs_core archive")
if(NOT EXISTS "${NET4A_CORE}")
 message(FATAL_ERROR "Provide the existing core archive; no game build is changed")
endif()
add_executable(net4a_transport "${NFS_ROOT}/tests/net4a_transport.cpp")
target_compile_features(net4a_transport PRIVATE cxx_std_17)
target_include_directories(net4a_transport PRIVATE "${NFS_ROOT}/include")
target_compile_definitions(net4a_transport PRIVATE NFS_NET1_TEST=1 NFS_NET3_AUTOMATIC_ROLE=1 NFS_WEB_PERFORMANCE=1 WITH_MMX)
target_compile_options(net4a_transport PRIVATE -O3 -g2 -Wall -Wextra -Werror -pthread -msimd128 -msse2 -sUSE_SDL=3)
target_link_libraries(net4a_transport PRIVATE "${NET4A_CORE}")
target_link_options(net4a_transport PRIVATE -O3 -g2 -pthread -msimd128 -msse2 -sUSE_SDL=3
 -lwebsocket.js -lidbfs.js -sPROXY_TO_PTHREAD=1 -sPTHREAD_POOL_SIZE=2 -sALLOW_MEMORY_GROWTH=1
 -sINITIAL_MEMORY=134217728 -sSTACK_SIZE=4194304 -sDEFAULT_PTHREAD_STACK_SIZE=4194304
 -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2 -sGL_ENABLE_GET_PROC_ADDRESS=1 -sOFFSCREEN_FRAMEBUFFER=1
 -sASSERTIONS=1 -sINVOKE_RUN=0 -sEXIT_RUNTIME=1
 "-sEXPORTED_FUNCTIONS=_main,_malloc,_free,_net4a_init,_net4a_receive,_net4a_take,_net4a_command"
 "-sEXPORTED_RUNTIME_METHODS=callMain,HEAPU8,HEAPU32"
 -Wl,--wrap=emscripten_wait_for_call_v -Wl,--wrap=emscripten_async_run_in_main_thread)
set_target_properties(net4a_transport PROPERTIES SUFFIX ".js")
