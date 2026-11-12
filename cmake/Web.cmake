# Emscripten supplies SDL3 as a source port; keep desktop dependency discovery
# out of this cross build. All objects must agree on threading and SIMD flags.
set(NFS3_WEB_DATA_DIR "${CMAKE_SOURCE_DIR}/local/web-data-fog-advanced" CACHE PATH "Prepared Modern resource layer (kept outside Git)")
if(NFS3_WEB_DATA_DIR AND NOT EXISTS "${NFS3_WEB_DATA_DIR}/modern-layer.json")
    message(FATAL_ERROR "Modern requires its derived resource layer; use scripts/prepare-web-data.py")
endif()
if(NOT EXISTS "${NFS3_WEB_DATA_DIR}/web-fog-menu.json")
    message(FATAL_ERROR "Prepare the five-level Fog menu resource overlay; see scripts/stage-fog-menu.py")
endif()
file(READ "${NFS3_WEB_DATA_DIR}/web-fog-menu.json" NFS_FOG_MENU_LAYOUT)
if(NOT NFS_FOG_MENU_LAYOUT MATCHES "\"placement\"[ \r\n]*:[ \r\n]*\"advanced-only\"")
    message(FATAL_ERROR "Use the advanced-only Fog resource overlay; older duplicated-menu staging is not supported")
endif()
option(NFS_WEB_DIAGNOSTIC_TESTS "Build worker diagnostics and timer probes" OFF)
option(NFS_WEB_PERFORMANCE "Collect aggregated browser performance counters" ON)
option(NFS_WEB_STACK_TRACE "Trace the NFS III race-loop call graph without changing guest execution" OFF)
set(NFS_WEB_FLAVOR "debug" CACHE STRING "Visible build profile")
option(NFS_GLIDE3_PERSISTENT_STORAGE "Separate Glide3 IDBFS profile; never import Glide2 data" OFF)
if(NFS_NET1 AND NFS_GLIDE3_PERSISTENT_STORAGE)
    message(FATAL_ERROR "NET-1 must use temporary MEMFS, never browser saves")
endif()
if(NFS_GLIDE3_PERSISTENT_STORAGE AND NOT NFS_GLIDE3_GAME_PREVIEW)
    message(FATAL_ERROR "Glide3 persistence requires the isolated Glide3 game preview")
endif()
set(NFS_GLIDE3_STORAGE_MODE "temporary-MEMFS-only")
set(NFS_GLIDE3_STORAGE_DESCRIPTION "Temporary session: no IndexedDB access; reload discards changes.")
set(NFS_GLIDE3_STORAGE_SCRIPTS "")
set(NFS_NET1_NOTICE "")
if(NFS_NET1)
    set(NFS_NET1_NOTICE "<p><strong>NET-1 experimental lobby — temporary MEMFS; no browser saves.</strong> Relay: ws://127.0.0.1:8002/net1. <a href='?netRole=host'>Host instance</a> / <a href='?netRole=client'>Client instance</a>. Use TCP/IP and virtual host address 10.0.0.1. Do not start a race.</p>")
    if(NFS_WEB_FLAVOR STREQUAL "net2b-transition-preview")
        set(NFS_NET1_NOTICE "<p><strong>NET-2B transition diagnostic — temporary MEMFS; no browser saves.</strong> Relay: ws://127.0.0.1:8002/net1. <a href='?netRole=host'>Host instance</a> / <a href='?netRole=client'>Client instance</a>. Use TCP/IP and host address 10.0.0.1. Prepare the original lobby and attempt Start once; download both logs. Multiplayer race play is not validated.</p>")
    elseif(NFS_WEB_FLAVOR STREQUAL "net2c-phase1-preview")
        set(NFS_NET1_NOTICE "<p><strong>NET-2C phase-1 admission — temporary MEMFS; no browser saves.</strong> Relay: ws://127.0.0.1:8002/net1. <a href='?netRole=host'>Host instance</a> / <a href='?netRole=client'>Client instance</a>. Use TCP/IP and host address 10.0.0.1. Prepare the original lobby and attempt Start once; download both logs at the next screen or wait. Multiplayer race play is not validated.</p>")
    elseif(NFS_WEB_FLAVOR STREQUAL "net2p-finish7-preview")
        set(NFS_NET1_NOTICE "<p><strong>NET-2P HOST teardown barrier 7 — temporary MEMFS; no browser saves.</strong> Relay: ws://127.0.0.1:8002/net1. <a href='?netRole=host'>Host instance</a> / <a href='?netRole=client'>Client instance</a>. Use TCP/IP and host address 10.0.0.1. Finish the race on both endpoints, check the results transition and download both logs. Results synchronization remains under validation.</p>")
    elseif(NFS_WEB_FLAVOR STREQUAL "net2m-continue-preview")
        set(NFS_NET1_NOTICE "<p><strong>NET-2M Continue admission — temporary MEMFS; no browser saves.</strong> Relay: ws://127.0.0.1:8002/net1. <a href='?netRole=host'>Host instance</a> / <a href='?netRole=client'>Client instance</a>. Use TCP/IP and host address 10.0.0.1. Enter the race, press Escape on CLIENT and select Continue. Check world, clocks and presentation on both endpoints; download both logs. Complete resume remains pending Safari validation.</p>")
    elseif(NFS_WEB_FLAVOR STREQUAL "net2k-runtime8-preview")
        set(NFS_NET1_NOTICE "<p><strong>NET-2K runtime barrier 8 — temporary MEMFS; no browser saves.</strong> Relay: ws://127.0.0.1:8002/net1. <a href='?netRole=host'>Host instance</a> / <a href='?netRole=client'>Client instance</a>. Use TCP/IP and host address 10.0.0.1. Reach the race, then press Escape once on one endpoint. Check the original menu and Resume; download both logs. Full multiplayer pause is pending manual validation.</p>")
    elseif(NFS_WEB_FLAVOR STREQUAL "net2i-common-barrier-preview")
        set(NFS_NET1_NOTICE "<p><strong>NET-2I audited startup barriers — temporary MEMFS; no browser saves.</strong> Relay: ws://127.0.0.1:8002/net1. <a href='?netRole=host'>Host instance</a> / <a href='?netRole=client'>Client instance</a>. Use TCP/IP and host address 10.0.0.1. Prepare the original lobby and attempt Start once; download both logs after reaching the race or the first remaining wait. Startup beyond Synchronizing is not yet validated.</p>")
    elseif(NFS_WEB_FLAVOR STREQUAL "net2e-host-ack15-preview")
        set(NFS_NET1_NOTICE "<p><strong>NET-2E host ACK 15 admission — temporary MEMFS; no browser saves.</strong> Relay: ws://127.0.0.1:8002/net1. <a href='?netRole=host'>Host instance</a> / <a href='?netRole=client'>Client instance</a>. Use TCP/IP and host address 10.0.0.1. Prepare the original lobby and attempt Start once; download both logs at the next screen or wait. Barrier 16 is unchanged. Multiplayer race play is not validated.</p>")
    endif()
    if(NFS_NET3_AUTOMATIC_ROLE)
        set(NFS_NET1_NOTICE "<p><strong>NET-3 automatic roles — temporary MEMFS; no browser saves.</strong> Open this same URL in both Safari instances. Use the original Create Game / Join Game flow and TCP/IP address 10.0.0.1. Relay: ws://127.0.0.1:8003/net1. Optional diagnostic overrides: <a href='?netRole=host'>HOST</a> / <a href='?netRole=client'>CLIENT</a>. Automatic roles and session reuse await manual validation.</p>")
    endif()
    if(NFS_NET3A_EARLY_QUIT)
        set(NFS_NET1_NOTICE "<p><strong>NET-3A early Quit32 — temporary MEMFS; no browser saves.</strong> Open this same URL in both Safari instances, without netRole. Use original Create Game / Join Game, TCP/IP and host address 10.0.0.1. Relay: ws://127.0.0.1:8003/net1. Enter a race, then Esc → Quit → Yes on HOST. Observe both endpoints and download both logs. Early exit remains pending Safari acceptance.</p>")
    endif()
endif()
if(NFS_GLIDE3_PERSISTENT_STORAGE)
    set(NFS_GLIDE3_STORAGE_MODE "isolated-IDBFS-glide3")
    set(NFS_GLIDE3_STORAGE_DESCRIPTION "Persistent Glide3 profile: /nfs3-glide3-user. No Glide2 data imported. Wait for confirmed saving before reload.")
endif()
string(TIMESTAMP NFS_WEB_BUILD_ID "nfs3-${NFS_WEB_FLAVOR}-%Y%m%dT%H%M%SZ" UTC)
file(READ "${CMAKE_SOURCE_DIR}/web/performance.js" NFS_WEB_PERFORMANCE_JS)
file(READ "${CMAKE_SOURCE_DIR}/web/user-storage.js" NFS_WEB_STORAGE_JS)
file(READ "${CMAKE_SOURCE_DIR}/web/fullscreen.js" NFS_WEB_FULLSCREEN_JS)
file(READ "${CMAKE_SOURCE_DIR}/web/fog-state.js" NFS_WEB_FOG_JS)
if(NFS_GLIDE3_PERSISTENT_STORAGE)
    set(NFS_GLIDE3_STORAGE_SCRIPTS "${NFS_WEB_STORAGE_JS}\n${NFS_WEB_FOG_JS}")
endif()
file(READ "${CMAKE_SOURCE_DIR}/web/visibility-log.js" NFS_WEB_VISIBILITY_LOG_JS)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/web/user-storage.js"
    "${CMAKE_SOURCE_DIR}/web/fog-state.js"
    "${CMAKE_SOURCE_DIR}/web/visibility-log.js"
    "${CMAKE_SOURCE_DIR}/web/fullscreen.js")
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/generated")
configure_file(web/build-info.h.in "${CMAKE_BINARY_DIR}/generated/web_build_info.h" @ONLY)
if(NFS_GLIDE3_GAME_PREVIEW)
    file(READ "${CMAKE_SOURCE_DIR}/experiments/modern-glide3/storage_profile.js" NFS_GLIDE3_STORAGE_PROFILE_JS)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/experiments/modern-glide3/storage_profile.js")
    file(READ "${CMAKE_SOURCE_DIR}/experiments/modern-glide3/log_download.js" NFS_LOG_DOWNLOAD_JS)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/experiments/modern-glide3/log_download.js")
    file(READ "${CMAKE_SOURCE_DIR}/experiments/modern-glide3/frame_capture.js" NFS_FRAME_CAPTURE_JS)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/experiments/modern-glide3/frame_capture.js")
    configure_file(experiments/modern-glide3/game_preview.html "${CMAKE_BINARY_DIR}/web-shell.html" @ONLY)
else()
    configure_file(web/shell.html "${CMAKE_BINARY_DIR}/web-shell.html" @ONLY)
endif()
configure_file(web/storage-probe.html "${CMAKE_BINARY_DIR}/storage-probe-shell.html" @ONLY)
file(WRITE "${CMAKE_BINARY_DIR}/web-build-id.txt" "${NFS_WEB_BUILD_ID}\n")
add_library(nfs_web_platform INTERFACE)
target_include_directories(nfs_web_platform INTERFACE "${CMAKE_BINARY_DIR}/generated")
target_compile_features(nfs_web_platform INTERFACE cxx_std_17)
target_compile_options(nfs_web_platform INTERFACE
    -pthread -msimd128 -msse2 -sUSE_SDL=3
    "$<$<CONFIG:Debug>:-O1>" "$<$<CONFIG:Debug>:-g3>"
    "$<$<CONFIG:Debug>:-fno-inline-functions>")
target_compile_definitions(nfs_web_platform INTERFACE
    "$<$<BOOL:${NFS_WEB_STACK_TRACE}>:NFS_WEB_STACK_TRACE=1>"
    "$<$<BOOL:${NFS_WEB_PERFORMANCE}>:NFS_WEB_PERFORMANCE=1>"
    "$<$<CONFIG:Debug>:NFS_WEB_DIAGNOSTICS=1>")
target_link_options(nfs_web_platform INTERFACE
    -pthread -msimd128 -msse2 -sUSE_SDL=3
    -lidbfs.js
    -sPROXY_TO_PTHREAD=1
    -sPTHREAD_POOL_SIZE=8
    -sALLOW_MEMORY_GROWTH=1
    -sINITIAL_MEMORY=268435456
    -sSTACK_SIZE=4194304
    -sDEFAULT_PTHREAD_STACK_SIZE=4194304
    -sMIN_WEBGL_VERSION=2
    -sMAX_WEBGL_VERSION=2
    -sGL_ENABLE_GET_PROC_ADDRESS=1
    -sOFFSCREEN_FRAMEBUFFER=1
    "$<IF:$<CONFIG:Debug>,-sASSERTIONS=2,-sASSERTIONS=1>"
    -sEXPORTED_RUNTIME_METHODS=callMain,FS,UTF8ToString,IDBFS
    -sINVOKE_RUN=0
    -sEXIT_RUNTIME=1
    "$<$<CONFIG:Debug>:-g3>"
    "$<$<CONFIG:Debug>:--emit-symbol-map>"
    "$<$<CONFIG:Debug>:-sSTACK_OVERFLOW_CHECK=2>"
    "$<$<CONFIG:Debug>:-sGL_ASSERTIONS=1>")
target_compile_options(nfs_web_platform INTERFACE "$<$<CONFIG:Release>:-O3>" "$<$<CONFIG:Release>:-g2>")
target_link_options(nfs_web_platform INTERFACE
    "$<$<CONFIG:Release>:-O3>" "$<$<CONFIG:Release>:-g2>"
    "$<$<CONFIG:Release>:--emit-symbol-map>"
    "$<$<BOOL:${NFS_WEB_PERFORMANCE}>:-Wl,--wrap=emscripten_wait_for_call_v>"
    "$<$<BOOL:${NFS_WEB_PERFORMANCE}>:-Wl,--wrap=emscripten_async_run_in_main_thread>")
add_library(SDL3::SDL3 ALIAS nfs_web_platform)
