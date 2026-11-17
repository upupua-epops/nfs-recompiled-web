cmake_minimum_required(VERSION 3.20)
project(net4s2_harness LANGUAGES C CXX)
if(NOT EMSCRIPTEN)
 message(FATAL_ERROR "NET-4D3 requires Node/WASM")
endif()
get_filename_component(NFS_ROOT "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
set(NET4S2_CORE "" CACHE FILEPATH "Existing unchanged nfs_core archive")
set(NET4S2_FIXTURE "" CACHE PATH "Pinned ignored original-function fixture")
if(NOT EXISTS "${NET4S2_FIXTURE}/net2h_fixture.h" OR NOT EXISTS "${NET4S2_CORE}")
 message(FATAL_ERROR "Generate fixture and supply existing core")
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
 "${NET4S2_FIXTURE}/net2h_fixture.h" "${NET4S2_FIXTURE}/net4d4a_control.h" "${NET4S2_CORE}" "${NFS_ROOT}/experiments/net4d3/admission.h" "${NFS_ROOT}/experiments/net4d2/admission.h" "${NFS_ROOT}/experiments/net4d4b/admission.h" "${NFS_ROOT}/experiments/net4d5b/admission.h" "${NFS_ROOT}/experiments/net4d5b/harness_observer.h")
file(SHA256 "${NET4S2_FIXTURE}/net2h_fixture.h" FIXTURE_SHA)
file(SHA256 "${NET4S2_CORE}" CORE_SHA)
file(SHA256 "${NFS_ROOT}/experiments/net4d3/admission.h" POLICY_SHA)
file(SHA256 "${NFS_ROOT}/experiments/net4d3/admission.h" HOST_POLICY_SHA)
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/net4d1-inputs.json"
 "{\"fixtureSHA256\":\"${FIXTURE_SHA}\",\"coreSHA256\":\"${CORE_SHA}\",\"hostPolicySHA256\":\"${HOST_POLICY_SHA}\",\"policySHA256\":\"${POLICY_SHA}\"}\n")
foreach(component loading guards baseline_guards)
set(target net4s2_${component})
add_executable(${target} "${NFS_ROOT}/tests/net4s2_${component}.cpp")
set(extra_exports "")
if(component STREQUAL "loading")
 set(extra_exports ",_net4d1_command")
endif()
target_compile_features(${target} PRIVATE cxx_std_17)
target_include_directories(${target} PRIVATE "${NFS_ROOT}/include" "${NFS_ROOT}/experiments/net1" "${NFS_ROOT}/experiments/net4d3" "${NFS_ROOT}/experiments" "${NET4S2_FIXTURE}")
target_compile_definitions(${target} PRIVATE NFS_NET4S2_HOST_MENU=1 NFS_NET4S2_HARNESS=1 NFS_NET4E12R_FINISH7=1 NFS_NET4E12R_HARNESS=1 NFS_NET4E12P_PASSIVE=1 NFS_NET4E12N_HOST_MENU=1 NFS_NET4E12L_RUNTIME8_RETIREMENT=1 NFS_NET4E12J_DIAGNOSTICS=1 NFS_NET4E12G_HOST1_RETIREMENT=1 NFS_NET4E12E_HOST9_RETIREMENT=1 NFS_NET4E12C_DIAGNOSTICS=1 NFS_NET4E13B_HOST11=1 NFS_NET4E8_HOST1=1 NFS_NET4E6_CLIENT1=1 NFS_NET4E4_HOST9=1 NFS_NET4E2B_RUNTIME8=1 NFS_NET1_TEST=1 NFS_NET4D3_HARNESS=1 NFS_NET4D4B_HARNESS=1 NFS_NET4D5B_HARNESS=1 NFS_NET4D3_READINESS=1 NFS_NET3_AUTOMATIC_ROLE=1 NFS_NET4B_THREE_LOBBY=1 NFS_WEB_PERFORMANCE=1 WITH_MMX)
target_compile_options(${target} PRIVATE -O2 -g2 -Wall -Wextra -Werror -pthread -msimd128 -msse2 -sUSE_SDL=3)
target_link_libraries(${target} PRIVATE "${NET4S2_CORE}")
target_link_options(${target} PRIVATE -O2 -g2 -pthread -msimd128 -msse2 -sUSE_SDL=3 -lwebsocket.js -lidbfs.js
 -sPROXY_TO_PTHREAD=1 -sPTHREAD_POOL_SIZE=4 -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=268435456
 -sSTACK_SIZE=4194304 -sDEFAULT_PTHREAD_STACK_SIZE=4194304 -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2
 -sGL_ENABLE_GET_PROC_ADDRESS=1 -sOFFSCREEN_FRAMEBUFFER=1 -sASSERTIONS=1 -sINVOKE_RUN=0 -sEXIT_RUNTIME=1
 "-sEXPORTED_FUNCTIONS=_main,_malloc,_free,_net4s2_snapshot${extra_exports}" "-sEXPORTED_RUNTIME_METHODS=callMain,FS,HEAPU8,HEAPU32,UTF8ToString"
 -Wl,--wrap=emscripten_wait_for_call_v -Wl,--wrap=emscripten_async_run_in_main_thread)
if(NOT component STREQUAL "loading")
 target_link_options(${target} PRIVATE -sINVOKE_RUN=1)
endif()
set_target_properties(${target} PROPERTIES SUFFIX ".js")

endforeach()
