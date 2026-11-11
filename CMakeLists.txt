cmake_minimum_required(VERSION 3.15)
project(nfs_recompiled LANGUAGES C CXX ASM)
option(NFS_GLIDE3_GAME_PREVIEW "Isolated temporary-session Modern Glide3 game preview" OFF)
option(NFS_NET1 "Isolated NET-1 virtual Winsock lobby experiment" OFF)
set(NFS_NET1_ADDRESS_TRACE_SOURCE "" CACHE FILEPATH "Optional verified NET-1 address callback diagnostic translation")
set(NFS_NET1_ADDRESS_PROFILE_DIR "" CACHE PATH "Verified NET-1-only address ABI adapter directory")
set(NFS_NET1_ADDRESS_FIXTURE_DIR "" CACHE PATH "Ignored generated NET-1 address ABI fixture")
set(NFS_NET2B_TRANSITION_FIXTURE_DIR "" CACHE PATH "Ignored pinned NET-2B transition diagnostic fixture")
if(NFS_NET1 AND NOT NFS_GLIDE3_GAME_PREVIEW)
    message(FATAL_ERROR "NET-1 requires a separate Glide3 game preview")
endif()
option(NFS_WEB_VISIBILITY_TRACE "Bounded automatic native visibility diagnostics" OFF)
option(NFS_WEB_TEXTURE_TRACE "Temporary queued-atlas and armed material captures" OFF)

# options
option(WITH_PEDANTIC_FPU "Compile pedantic FPU implementation" OFF)
option(WITH_MMX "Enable MMX support" ON)
set(NFS3_VARIANT "modern" CACHE STRING "Active NFS III executable: Modern Patch 1.6.1")
set_property(CACHE NFS3_VARIANT PROPERTY STRINGS modern)
if(NOT NFS3_VARIANT STREQUAL "modern")
    message(FATAL_ERROR "Modern is the only active NFS III target. Recover the base version from Git history.")
endif()
set(NFS3_MODERN_DISASSEMBLY_DIR "${CMAKE_SOURCE_DIR}/build/modern-active/disassembly_modern"
    CACHE PATH "Locally generated Modern Patch translation; never add to Git")
set(NFS3HP_DISASM_DIR "${NFS3_MODERN_DISASSEMBLY_DIR}")
if(NOT EXISTS "${NFS3HP_DISASM_DIR}/generation-info.json")
    message(FATAL_ERROR "Generate Modern sources first or use scripts/build-web.sh; see docs/modern-active-development.md")
endif()
message(STATUS "Modern Patch sources: ${NFS3HP_DISASM_DIR}")

# add compile definitions based on options
if(WITH_PEDANTIC_FPU)
    add_compile_definitions(WITH_PEDANTIC_FPU)
endif()
if(WITH_MMX)
    add_compile_definitions(WITH_MMX)
endif()

# Detect Windows target: covers native Windows (WIN32/MINGW), an explicit
# -DCMAKE_SYSTEM_NAME=Windows, and cross-compilation via a MinGW toolchain
# supplied directly with -DCMAKE_C_COMPILER=…/x86_64-w64-mingw32-gcc (in
# which case WIN32/MINGW may not yet be set if no toolchain file is used).
if(WIN32 OR MINGW OR CMAKE_SYSTEM_NAME STREQUAL "Windows"
        OR CMAKE_C_COMPILER MATCHES "mingw"
        OR CMAKE_CXX_COMPILER MATCHES "mingw")
    set(TARGET_WINDOWS TRUE)
else()
    set(TARGET_WINDOWS FALSE)
endif()

if (MSVC)
    add_compile_options(/W4 /WX)
else()
    add_compile_options(-Wall -Wextra -Werror -Wstrict-aliasing=2)
endif()

# When building for Windows we have a local copy of SDL3 under the
# `sdl3` subdirectory.  Point CMake at it so find_package() will
# locate the bundled config file automatically.
if(TARGET_WINDOWS)
    message(STATUS "Windows target detected – adding ${CMAKE_SOURCE_DIR}/sdl3/cmake to CMAKE_PREFIX_PATH for SDL3")
    list(APPEND CMAKE_PREFIX_PATH "${CMAKE_SOURCE_DIR}/sdl3/cmake")
    set(SDL3_DIR "${CMAKE_SOURCE_DIR}/sdl3/cmake" CACHE PATH "SDL3 CMake directory")
endif()

if(EMSCRIPTEN)
    include(cmake/Web.cmake)
    set(NFS_GRAPHICS_TARGET nfs_web_platform)
else()
    find_package(SDL3 REQUIRED)
    find_package(OpenGL REQUIRED)
    set(NFS_GRAPHICS_TARGET OpenGL::GL)
endif()

# prefer modern imported targets if available
if(TARGET SDL3::SDL3)
    set(SDL3_LIB_TARGET SDL3::SDL3)
else()
    include_directories(${SDL3_INCLUDE_DIRS})
    set(SDL3_LIB_TARGET ${SDL3_LIBRARIES})
endif()

# SDL3main provides the WinMain→main entry-point shim required on Windows.
# The modern config exposes it as a separate target; the legacy FindSDL3.cmake
# already folds it into SDL3_LIBRARIES, so we only add it on top for the
# imported-target path.
if(TARGET SDL3::SDL3main)
    set(SDL3_MAIN_TARGET SDL3::SDL3main)
else()
    set(SDL3_MAIN_TARGET "")
endif()

file(GLOB NFS2SE_DISASM_SOURCES
     "${CMAKE_SOURCE_DIR}/src/nfs2se/disassembly/*.cpp")
file(GLOB NFS2SE_DISASM_HEADERS
     "${CMAKE_SOURCE_DIR}/src/nfs2se/disassembly/*.h")

file(GLOB NFS3HP_DISASM_SOURCES
     "${NFS3HP_DISASM_DIR}/*.cpp")
file(GLOB NFS3HP_DISASM_HEADERS
     "${NFS3HP_DISASM_DIR}/*.h")

# ---------------------------------------------------------------------------
# core static library
# ---------------------------------------------------------------------------

file(GLOB LIB_CPP_SOURCES
     "${CMAKE_SOURCE_DIR}/src/lib/*.cpp"
     "${CMAKE_SOURCE_DIR}/src/lib/sdl-backend/*.cpp"
     "${CMAKE_SOURCE_DIR}/src/lib/winapi/*.cpp"
     "${CMAKE_SOURCE_DIR}/src/lib/winapi/ddraw/*.cpp"
     "${CMAKE_SOURCE_DIR}/src/lib/winapi/dinput/*.cpp"
     "${CMAKE_SOURCE_DIR}/src/lib/winapi/dsound/*.cpp")

# x87.asm provides 80-bit extended-precision FPU helpers and is only needed
# (and only supported) on Linux with WITH_PEDANTIC_FPU=ON.
if(WITH_PEDANTIC_FPU AND (TARGET_WINDOWS OR EMSCRIPTEN))
    message(FATAL_ERROR
        "WITH_PEDANTIC_FPU is not supported on Windows or WebAssembly: the x87 NASM helper "
        "relies on Linux-specific 80-bit long double ABI conventions.")
endif()

if(WITH_PEDANTIC_FPU AND NOT TARGET_WINDOWS)
    set(X87_OBJ "${CMAKE_CURRENT_BINARY_DIR}/x87.o")
    add_custom_command(
        OUTPUT ${X87_OBJ}
        COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}
        COMMAND nasm -f elf64 -o ${X87_OBJ} ${CMAKE_SOURCE_DIR}/src/lib/x87.asm
        DEPENDS ${CMAKE_SOURCE_DIR}/src/lib/x87.asm
        COMMENT "Assembling x87.asm (elf64, pedantic FPU)"
        VERBATIM
    )
    list(APPEND LIB_CPP_SOURCES ${X87_OBJ})
endif()

add_library(nfs_core STATIC ${LIB_CPP_SOURCES})
target_compile_definitions(nfs_core PRIVATE "$<$<BOOL:${NFS_WEB_TEXTURE_TRACE}>:NFS_WEB_TEXTURE_TRACE=1>")
target_include_directories(nfs_core PRIVATE
    ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(nfs_core PRIVATE ${SDL3_MAIN_TARGET} ${SDL3_LIB_TARGET} ${NFS_GRAPHICS_TARGET})

# helper function for adding the game executables
function(add_game_exe name)
    # script and directories
    set(game_src_dir "${CMAKE_SOURCE_DIR}/src/${name}")

    # collect sources
    file(GLOB GAME_SOURCES "${game_src_dir}/*.cpp")
    if(NFS_GLIDE3_GAME_PREVIEW AND name STREQUAL "nfs3hp")
        list(REMOVE_ITEM GAME_SOURCES "${game_src_dir}/nfs3hp_main.cpp")
        list(APPEND GAME_SOURCES "${CMAKE_SOURCE_DIR}/experiments/modern-glide3/game_preview.cpp")
        file(GLOB PREVIEW_DRIVER_SOURCES "${NFS_GLIDE3_GENERATED_DIR}/src/modern_glide3_probe/disassembly/*.cpp")
        list(LENGTH PREVIEW_DRIVER_SOURCES PREVIEW_DRIVER_COUNT)
        if(NOT PREVIEW_DRIVER_COUNT EQUAL 12 OR NOT EXISTS "${NFS3HP_DISASM_DIR}/glide3-integration.json")
            message(FATAL_ERROR "Generate and verify the separate Glide3 preview profile first")
        endif()
        list(APPEND GAME_SOURCES ${PREVIEW_DRIVER_SOURCES})
        if(NFS_NET1)
            list(APPEND GAME_SOURCES "${CMAKE_SOURCE_DIR}/experiments/net1/guest.cpp")
        endif()
    endif()

    # pick the hardcoded disasm set for this game
    if(name STREQUAL "nfs2se")
        set(DISASM_SOURCES ${NFS2SE_DISASM_SOURCES})
        set(DISASM_HEADERS ${NFS2SE_DISASM_HEADERS})
    elseif(name STREQUAL "nfs3hp")
        set(DISASM_SOURCES ${NFS3HP_DISASM_SOURCES})
        set(DISASM_HEADERS ${NFS3HP_DISASM_HEADERS})
        set(game_disasm_dir "${NFS3HP_DISASM_DIR}")
    else()
        set(DISASM_SOURCES "")
        set(DISASM_HEADERS "")
    endif()
    if(NOT game_disasm_dir)
        set(game_disasm_dir "${game_src_dir}/disassembly")
    endif()
    if(NFS_NET1 AND name STREQUAL "nfs3hp" AND NFS_NET1_ADDRESS_TRACE_SOURCE)
        list(REMOVE_ITEM DISASM_SOURCES "${game_disasm_dir}/nfs3hp.11.cpp")
        list(APPEND DISASM_SOURCES "${NFS_NET1_ADDRESS_TRACE_SOURCE}")
    endif()
    if(NFS_NET1 AND name STREQUAL "nfs3hp" AND NFS_NET1_ADDRESS_PROFILE_DIR)
        if(NFS_NET1_ADDRESS_TRACE_SOURCE)
            message(FATAL_ERROR "Choose the address profile or the legacy read-only trace, not both")
        endif()
        find_package(Python3 COMPONENTS Interpreter REQUIRED)
        execute_process(COMMAND "${Python3_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/scripts/prepare-net1-address-profile.py"
            --verify "${NFS_NET1_ADDRESS_PROFILE_DIR}" RESULT_VARIABLE NET1_ADDRESS_VERIFY)
        if(NOT NET1_ADDRESS_VERIFY EQUAL 0)
            message(FATAL_ERROR "NET-1 address profile verification failed")
        endif()
        file(GLOB NET1_ADDRESS_SOURCES "${NFS_NET1_ADDRESS_PROFILE_DIR}/nfs3hp.*.cpp")
        foreach(NET1_ADDRESS_SOURCE IN LISTS NET1_ADDRESS_SOURCES)
            get_filename_component(NET1_ADDRESS_NAME "${NET1_ADDRESS_SOURCE}" NAME)
            list(REMOVE_ITEM DISASM_SOURCES "${game_disasm_dir}/${NET1_ADDRESS_NAME}")
            list(APPEND DISASM_SOURCES "${NET1_ADDRESS_SOURCE}")
        endforeach()
    endif()

    # adding the headers to the executable source list is what makes CMake
    # aware that the custom command must run before compilation starts.
    add_executable(${name} ${GAME_SOURCES} ${DISASM_SOURCES} ${DISASM_HEADERS})
    set_source_files_properties(${DISASM_HEADERS} PROPERTIES HEADER_FILE_ONLY TRUE)
    target_include_directories(${name} PRIVATE
        ${game_src_dir}
        ${game_disasm_dir}
        ${CMAKE_SOURCE_DIR}/include)
    target_link_libraries(${name} PRIVATE ${SDL3_MAIN_TARGET} nfs_core ${SDL3_LIB_TARGET} ${NFS_GRAPHICS_TARGET})
    if(NFS_NET1 AND name STREQUAL "nfs3hp")
        target_compile_definitions(${name} PRIVATE NFS_NET1=1)
        target_include_directories(${name} PRIVATE "${CMAKE_SOURCE_DIR}/experiments/net1")
        target_link_options(${name} PRIVATE -lwebsocket.js)
    endif()
    if(NFS_GLIDE3_GAME_PREVIEW AND name STREQUAL "nfs3hp")
        target_compile_definitions(${name} PRIVATE NFS_GLIDE3_GAME_PREVIEW=1)
        target_include_directories(${name} PRIVATE "${CMAKE_SOURCE_DIR}/experiments/modern-glide3"
            "${NFS_GLIDE3_GENERATED_DIR}/src/modern_glide3_probe/disassembly")
    endif()
    if(name STREQUAL "nfs3hp" AND NFS3_VARIANT STREQUAL "modern")
        target_compile_definitions(${name} PRIVATE NFS3_MODERN_PATCH=1)
        target_compile_definitions(${name} PRIVATE "$<$<BOOL:${NFS_WEB_VISIBILITY_TRACE}>:NFS_WEB_VISIBILITY_TRACE=1>")
    endif()
    if(EMSCRIPTEN)
        set_target_properties(${name} PROPERTIES SUFFIX ".html")
        target_link_options(${name} PRIVATE
            "--shell-file=${CMAKE_BINARY_DIR}/web-shell.html")
        set_property(TARGET ${name} APPEND PROPERTY LINK_DEPENDS
            "${CMAKE_BINARY_DIR}/web-shell.html")
        if(NFS3_WEB_DATA_DIR)
            if(NOT EXISTS "${NFS3_WEB_DATA_DIR}/install.win")
                message(FATAL_ERROR "NFS3_WEB_DATA_DIR must contain prepared install.win and original assets")
            endif()
            target_link_options(${name} PRIVATE
                "--preload-file=${NFS3_WEB_DATA_DIR}@/game")
            file(GLOB_RECURSE NFS_WEB_DATA_FILES CONFIGURE_DEPENDS
                "${NFS3_WEB_DATA_DIR}/*")
            set_property(TARGET ${name} APPEND PROPERTY LINK_DEPENDS ${NFS_WEB_DATA_FILES})
        endif()
    endif()
    if(WITH_PEDANTIC_FPU)
        target_compile_definitions(${name} PRIVATE WITH_PEDANTIC_FPU)
    endif()
    if(WITH_MMX)
        target_compile_definitions(${name} PRIVATE WITH_MMX)
    endif()
endfunction()

if(NOT EMSCRIPTEN)
    add_game_exe(nfs2se)
endif()
add_game_exe(nfs3hp)

option(NFS_WEB_API_TESTS "Build focused guest WinAPI probes" OFF)
set(NFS_WEB_VIDEO_SELECTION_FIXTURE "" CACHE PATH "Ignored generated isolated menu fixture directory")
if(EMSCRIPTEN AND (NFS_WEB_DIAGNOSTIC_TESTS OR NFS_WEB_API_TESTS))
    if(NFS_NET1)
        add_executable(web_net1_guest_test tests/net1_guest.cpp experiments/net1/guest.cpp)
        target_include_directories(web_net1_guest_test PRIVATE include)
        target_compile_definitions(web_net1_guest_test PRIVATE NFS_NET1_TEST=1)
        target_link_libraries(web_net1_guest_test PRIVATE nfs_core nfs_web_platform)
        target_link_options(web_net1_guest_test PRIVATE -lwebsocket.js)
        add_executable(web_net2a_lobby_test tests/net2a_lobby.cpp experiments/net1/guest.cpp)
        target_include_directories(web_net2a_lobby_test PRIVATE include)
        target_compile_definitions(web_net2a_lobby_test PRIVATE NFS_NET1_TEST=1)
        target_link_libraries(web_net2a_lobby_test PRIVATE nfs_core nfs_web_platform)
        target_link_options(web_net2a_lobby_test PRIVATE -lwebsocket.js)
        if(NFS_NET1_ADDRESS_FIXTURE_DIR)
            add_executable(web_net1_address_test tests/net1_address.cpp experiments/net1/guest.cpp)
            target_include_directories(web_net1_address_test PRIVATE include "${NFS_NET1_ADDRESS_FIXTURE_DIR}")
            target_compile_definitions(web_net1_address_test PRIVATE NFS_NET1_TEST=1)
            target_link_libraries(web_net1_address_test PRIVATE nfs_core nfs_web_platform)
            target_link_options(web_net1_address_test PRIVATE -lwebsocket.js)
            add_executable(web_net1_connect_test tests/net1_connect.cpp experiments/net1/guest.cpp)
            target_include_directories(web_net1_connect_test PRIVATE include "${NFS_NET1_ADDRESS_FIXTURE_DIR}")
            target_compile_definitions(web_net1_connect_test PRIVATE NFS_NET1_TEST=1)
            target_link_libraries(web_net1_connect_test PRIVATE nfs_core nfs_web_platform)
            target_link_options(web_net1_connect_test PRIVATE -lwebsocket.js)
            if(NFS_NET2B_TRANSITION_FIXTURE_DIR)
                add_executable(web_net2b_transition_test tests/net2b_transition.cpp experiments/net1/guest.cpp)
                target_include_directories(web_net2b_transition_test PRIVATE include experiments/net1 "${NFS_NET1_ADDRESS_FIXTURE_DIR}" "${NFS_NET2B_TRANSITION_FIXTURE_DIR}")
                target_compile_definitions(web_net2b_transition_test PRIVATE NFS_NET1_TEST=1)
                target_link_libraries(web_net2b_transition_test PRIVATE nfs_core nfs_web_platform)
                target_link_options(web_net2b_transition_test PRIVATE -lwebsocket.js)
            endif()
        endif()
    endif()
    if(NFS_GLIDE3_GAME_PREVIEW)
        set(NFS_MAD_BLIT_FIXTURE "" CACHE PATH "Ignored pinned native MAD blit fixture")
        if(NFS_MAD_BLIT_FIXTURE)
            add_executable(web_mad_blit_test tests/web_mad_blit.cpp)
            target_include_directories(web_mad_blit_test PRIVATE include "${NFS_MAD_BLIT_FIXTURE}")
            target_link_libraries(web_mad_blit_test PRIVATE nfs_core nfs_web_platform)
        endif()
        set(NFS_GLIDE3_INPUT_FIXTURE "" CACHE PATH "Ignored pinned DirectInput initialization fixture")
        if(NFS_GLIDE3_INPUT_FIXTURE)
            add_executable(web_glide3_input_init_test tests/web_glide3_input_init.cpp)
            target_include_directories(web_glide3_input_init_test PRIVATE include "${NFS_GLIDE3_INPUT_FIXTURE}")
            target_link_libraries(web_glide3_input_init_test PRIVATE nfs_core nfs_web_platform)
        endif()
        add_executable(web_glide3_threads_test tests/web_glide3_threads.cpp)
        target_include_directories(web_glide3_threads_test PRIVATE include)
        target_link_libraries(web_glide3_threads_test PRIVATE nfs_core nfs_web_platform)
        add_executable(web_vm_admission_test tests/web_vm_admission.cpp)
        target_include_directories(web_vm_admission_test PRIVATE include)
        target_link_libraries(web_vm_admission_test PRIVATE nfs_core nfs_web_platform)
        add_executable(web_pause_input_test tests/web_pause_input.cpp)
        target_include_directories(web_pause_input_test PRIVATE include)
        target_link_libraries(web_pause_input_test PRIVATE nfs_core nfs_web_platform)
    endif()
    set(NFS_WEB_MIPMAP_FIXTURE "" CACHE PATH "Ignored native mip descriptor fixture directory")
    if(NFS_WEB_MIPMAP_FIXTURE)
        add_executable(web_mipmap_test tests/web_mipmap.cpp)
        target_include_directories(web_mipmap_test PRIVATE include "${NFS_WEB_MIPMAP_FIXTURE}")
        target_link_libraries(web_mipmap_test PRIVATE nfs_core nfs_web_platform)
    endif()
    set(NFS_WEB_VISIBILITY_FIXTURE "" CACHE PATH "Ignored generated native visibility fixture directory")
    if(NFS_WEB_VISIBILITY_FIXTURE)
        add_executable(web_visibility_test tests/web_visibility.cpp src/nfs3hp/web_visibility.cpp)
        target_include_directories(web_visibility_test PRIVATE include src/nfs3hp "${NFS_WEB_VISIBILITY_FIXTURE}")
        target_link_libraries(web_visibility_test PRIVATE nfs_core nfs_web_platform)
    endif()
    add_executable(web_textures_test tests/web_textures.cpp)
    target_include_directories(web_textures_test PRIVATE include)
    target_link_libraries(web_textures_test PRIVATE nfs_core nfs_web_platform)
    add_executable(web_fog_test tests/web_fog.cpp)
    target_include_directories(web_fog_test PRIVATE include)
    target_link_libraries(web_fog_test PRIVATE nfs_core nfs_web_platform)
    set(NFS_WEB_FOG_MENU_FIXTURE "" CACHE PATH "Ignored native five-level Fog navigation fixture")
    if(NFS_WEB_FOG_MENU_FIXTURE)
        add_executable(web_fog_menu_test tests/web_fog_menu.cpp src/nfs3hp/web_fog_menu.cpp)
        target_include_directories(web_fog_menu_test PRIVATE include src/nfs3hp "${NFS_WEB_FOG_MENU_FIXTURE}")
        target_link_libraries(web_fog_menu_test PRIVATE nfs_core nfs_web_platform)
    endif()
    if(NFS_WEB_VIDEO_SELECTION_FIXTURE)
        if(NOT EXISTS "${NFS_WEB_VIDEO_SELECTION_FIXTURE}/video_selection_fixture.h")
            message(FATAL_ERROR "Generate the isolated video selection fixture first")
        endif()
        add_executable(web_video_selection_test tests/web_video_selection.cpp src/nfs3hp/web_video_modes.cpp)
        target_include_directories(web_video_selection_test PRIVATE include src/nfs3hp "${NFS3HP_DISASM_DIR}" "${NFS_WEB_VIDEO_SELECTION_FIXTURE}")
        target_link_libraries(web_video_selection_test PRIVATE nfs_core nfs_web_platform)
        target_compile_definitions(web_video_selection_test PRIVATE NFS3_MODERN_PATCH=1)
    endif()
    add_executable(web_video_test tests/web_video.cpp src/nfs3hp/web_video_modes.cpp)
    target_include_directories(web_video_test PRIVATE include src/nfs3hp "${NFS3HP_DISASM_DIR}")
    target_link_libraries(web_video_test PRIVATE nfs_core nfs_web_platform)
    add_executable(web_config_test tests/web_config.cpp src/nfs3hp/web_config.cpp)
    target_include_directories(web_config_test PRIVATE include src/nfs3hp)
    target_link_libraries(web_config_test PRIVATE nfs_core nfs_web_platform)
    set(NFS_WEB_GRAPHICS_DEFAULTS_FIXTURE "" CACHE PATH "Isolated native config-loader fixture")
    if(NFS_WEB_GRAPHICS_DEFAULTS_FIXTURE)
        add_executable(web_graphics_defaults_test tests/web_graphics_defaults.cpp)
        target_include_directories(web_graphics_defaults_test PRIVATE include src/nfs3hp "${NFS_WEB_GRAPHICS_DEFAULTS_FIXTURE}")
        target_link_libraries(web_graphics_defaults_test PRIVATE nfs_core nfs_web_platform)
    endif()
    add_executable(web_storage_test tests/web_storage.cpp)
    target_include_directories(web_storage_test PRIVATE include)
    target_link_libraries(web_storage_test PRIVATE nfs_core nfs_web_platform)
    set_target_properties(web_storage_test PROPERTIES SUFFIX ".html")
    target_link_options(web_storage_test PRIVATE "--shell-file=${CMAKE_BINARY_DIR}/storage-probe-shell.html")
    set_property(TARGET web_storage_test APPEND PROPERTY LINK_DEPENDS "${CMAKE_BINARY_DIR}/storage-probe-shell.html")
    add_executable(web_memory_protection_test tests/web_memory_protection.cpp)
    add_executable(web_range_validation_test tests/web_range_validation.cpp)
    target_include_directories(web_range_validation_test PRIVATE include)
    target_link_libraries(web_range_validation_test PRIVATE nfs_core nfs_web_platform)
    target_include_directories(web_memory_protection_test PRIVATE include)
    target_link_libraries(web_memory_protection_test PRIVATE nfs_core nfs_web_platform)
    add_executable(web_geometry_test tests/web_geometry.cpp)
    target_include_directories(web_geometry_test PRIVATE include)
    target_link_libraries(web_geometry_test PRIVATE nfs_core nfs_web_platform)
    set_target_properties(web_geometry_test PROPERTIES SUFFIX ".html")
    target_link_options(web_geometry_test PRIVATE "--shell-file=${CMAKE_SOURCE_DIR}/web/geometry-probe.html")
    set_property(TARGET web_geometry_test APPEND PROPERTY LINK_DEPENDS "${CMAKE_SOURCE_DIR}/web/geometry-probe.html")
    add_executable(web_playsound_test tests/web_playsound.cpp)
    target_include_directories(web_playsound_test PRIVATE include)
    target_link_libraries(web_playsound_test PRIVATE nfs_core nfs_web_platform)
    target_link_options(web_playsound_test PRIVATE "--preload-file=${NFS3_WEB_DATA_DIR}/nfs3.exe@/test-modern.exe")
    set_target_properties(web_playsound_test PROPERTIES SUFFIX ".html")
    target_link_options(web_playsound_test PRIVATE "--shell-file=${CMAKE_SOURCE_DIR}/web/audio-probe.html")
    set_property(TARGET web_playsound_test APPEND PROPERTY LINK_DEPENDS "${CMAKE_SOURCE_DIR}/web/audio-probe.html")
    add_executable(web_modern_api_test tests/web_modern_api.cpp)
    target_include_directories(web_modern_api_test PRIVATE include)
    target_link_libraries(web_modern_api_test PRIVATE nfs_core nfs_web_platform)
    if(NFS3_VARIANT STREQUAL "modern" AND NFS3_WEB_DATA_DIR)
        target_compile_definitions(web_modern_api_test PRIVATE NFS_TEST_MODERN_PE=1)
        target_link_options(web_modern_api_test PRIVATE
            "--preload-file=${NFS3_WEB_DATA_DIR}/nfs3.exe@/test-modern.exe")
    endif()
endif()

if(EMSCRIPTEN AND NFS_WEB_DIAGNOSTIC_TESTS)
    # Compile the real audio backend separately with deterministic test barriers.
    # Its symbols satisfy nfs_core's audio references; the normal audio object
    # (without hooks) remains used by game and other probe targets.
    add_executable(web_audio_lifecycle_test tests/web_audio_lifecycle.cpp src/lib/sdl-backend/audio.cpp)
    target_compile_definitions(web_audio_lifecycle_test PRIVATE
        NFS_AUDIO_LIFECYCLE_TEST=1 SDL_LockAudioStream=audioTestLockAudioStream)
    target_include_directories(web_audio_lifecycle_test PRIVATE include)
    target_link_libraries(web_audio_lifecycle_test PRIVATE nfs_core nfs_web_platform)
    add_executable(web_timers_test tests/web_timers.cpp)
    target_include_directories(web_timers_test PRIVATE include)
    target_link_libraries(web_timers_test PRIVATE nfs_core nfs_web_platform)
    add_executable(web_diagnostics_test tests/web_diagnostics.cpp)
    target_include_directories(web_diagnostics_test PRIVATE include)
    target_link_libraries(web_diagnostics_test PRIVATE nfs_core nfs_web_platform)
endif()
