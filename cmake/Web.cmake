# Emscripten supplies SDL3 as a source port; keep desktop dependency discovery
# out of this cross build. All objects must agree on threading and SIMD flags.
set(NFS3_WEB_DATA_DIR "${CMAKE_SOURCE_DIR}/local/web-data-fog-advanced" CACHE PATH "Prepared Modern resource layer (kept outside Git)")
if(NFS3_WEB_DATA_DIR AND NOT EXISTS "${NFS3_WEB_DATA_DIR}/modern-layer.json")
    message(FATAL_ERROR "Modern requires its derived resource layer; use scripts/prepare-web-data.py")
endif()
if(NFS_GLIDE3_GAME_PREVIEW)
    # The translated library also needs its real guest path in the preload FS.
    # Keep Glide2's default layer unchanged; Glide3 builds must select their
    # prepared resource layer explicitly rather than shipping a missing module.
    foreach(NFS_GLIDE3_RESOURCE voodoo2a.dll glide3x.dll thrash.ini)
        if(NOT EXISTS "${NFS3_WEB_DATA_DIR}/drivers/nglide/${NFS_GLIDE3_RESOURCE}")
            message(FATAL_ERROR "Glide3 preview requires drivers/nglide/${NFS_GLIDE3_RESOURCE} in NFS3_WEB_DATA_DIR; select the prepared Glide3 resource layer")
        endif()
    endforeach()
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
    if(NFS_NET4B_THREE_LOBBY)
        set(NFS_NET1_NOTICE "<p><strong>NET-4B three-player lobby — temporary MEMFS; no browser saves.</strong> Open this same URL in three Safari instances without netRole. One uses Create Game, Client-Server (2–8 players); the others use Join Game, TCP/IP address 10.0.0.1. Relay: ws://127.0.0.1:8004/net1. Lobby only: do not start a race. Leave and rejoin one CLIENT while the other remains. Download all three logs. Three-Safari acceptance is pending; race admission remains restricted to two machines.</p>")
    endif()
    if(NFS_NET4D3_READINESS)
        set(NFS_NET1_NOTICE "<p><strong>NET-4D3 readiness validation — temporary MEMFS; no browser saves.</strong> Open this same URL in three Safari instances without netRole. Create one Client-Server game and join two CLIENTS at 10.0.0.1. Relay: ws://127.0.0.1:8004/net1. Attempt Start once and download all three logs at the next screen or wait. Only the two readiness calls are enabled for three machines; resource loading and races remain unvalidated.</p>")
    endif()
    if(NFS_NET4D4B_LOADING)
        set(NFS_NET1_NOTICE "<p><strong>NET-4D4B Loading 15/16 — temporary MEMFS; no browser saves.</strong> Open this same URL in three Safari instances without netRole. Create one Client-Server game; join two CLIENTS at 10.0.0.1. Relay: ws://127.0.0.1:8004/net1. Attempt Start once, then download all three logs at the next screen or wait. Later Loading phases and N-machine races remain unvalidated.</p>")
    endif()
    if(NFS_NET4D5B_LOADING)
        set(NFS_NET1_NOTICE "<p><strong>NET-4D5B grouped Loading admission — temporary MEMFS; no browser saves.</strong> Open this same URL in three Safari instances without netRole. Create one Client-Server game and join two CLIENTS at 10.0.0.1. Relay: ws://127.0.0.1:8004/net1. Attempt Start once; download three separate logs after reaching the next screen or wait. Loading completion and N-machine races await Safari validation.</p>")
    endif()
    if(NFS_NET4E2B_RUNTIME8)
        set(NFS_NET1_NOTICE "<p><strong>NET-4E2B experimental Runtime8 N&gt;2 — temporary MEMFS.</strong> Same URL in three Safari instances; automatic roles; relay8004. Start a race, press Esc on HOST once, then download all three complete logs. Continue9/1 observation only; N-player pause is not yet validated.</p>")
    endif()
    if(NFS_NET4E4_HOST9)
        set(NFS_NET1_NOTICE "<p><strong>NET-4E4 experimental HOST Continue9 N&gt;2 — temporary MEMFS.</strong> Same URL in three Safari instances; automatic roles; relay8004. Enter a race, press Esc on HOST, confirm pause on all three, then Continue. Download all three complete logs before reloading, including blocked instances. Phase1 remains observation only; Continue is not validated.</p>")
    endif()
    if(NFS_NET4E6_CLIENT1)
        set(NFS_NET1_NOTICE "<p><strong>NET-4E6 experimental CLIENT Continue1 N&gt;2 — temporary MEMFS.</strong> Same URL in three Safari instances; automatic roles; relay8004. Enter a race, Esc on HOST, confirm pause on all three, then Continue. If all resume, repeat once. Download all three complete logs before reloading, including blocked instances. HOST1 is unchanged; complete Continue awaits Safari validation.</p>")
    endif()
    if(NFS_NET4E8_HOST1)
        set(NFS_NET1_NOTICE "<p><strong>NET-4E8 experimental HOST Continue1 N&gt;2 — temporary MEMFS.</strong> Same URL in three Safari instances; automatic roles; relay8004. Enter a race, Esc on HOST, Continue and verify movement on all three. If all resume, repeat once. Download all three complete logs before reloading, including blocked instances. Full Continue awaits Safari validation.</p>")
    endif()
    if(NFS_NET4E13B_HOST11)
        set(NFS_NET1_NOTICE "<p><strong>NET-4E13B HOST ACK11 — temporary MEMFS; no browser saves.</strong> Two Safari instances, same URL, automatic roles; relay8004. Create/Join at 10.0.0.1. Start a race, then HOST: Quit Race → Race Results immediately. Download both complete logs before reload. Full results transition is pending Safari validation. Other admission policies unchanged.</p>")
    endif()
    if(NFS_NET4E12C_DIAGNOSTICS)
        set(NFS_NET1_NOTICE "<p><strong>NET-4E12C passive HOST9 diagnostics — temporary MEMFS.</strong> Three Safari instances, same URL, automatic roles, relay8004. Pause a race; CLIENT1 leaves through the original UI; HOST and survivor select Continue. Download all three complete logs before reload. The original rejection is intentionally unchanged.</p>")
    endif()
    if(NFS_NET4E12E_HOST9_RETIREMENT)
        set(NFS_NET1_NOTICE "<p><strong>NET-4E12E HOST9 N3 native retirement — temporary MEMFS.</strong> Three Safari instances; automatic roles; relay8004. Race, pause, CLIENT1 leaves through the original UI, then Continue. Download all three complete logs before reload. HOST1 remains unchanged; complete Continue awaits real validation.</p>")
    endif()
endif()
if(NFS_NET4E12G_HOST1_RETIREMENT)
    set(NFS_NET1_NOTICE "<p><strong>NET-4E12G HOST1 N3 native retirement — temporary MEMFS.</strong> Automatic roles, relay8004. Race, pause, CLIENT1 leaves through the original UI. Only one active player selects Continue once; both survivors should resume sustained driving. Download all three logs before reload. Functional acceptance remains pending Safari.</p>")
endif()
if(NFS_NET4E12J_DIAGNOSTICS)
    set(NFS_NET1_NOTICE "<p><strong>NET-4E12J passive Runtime8 diagnostics — temporary MEMFS.</strong> Automatic roles, relay8004. Three players race, pause, CLIENT1 leaves. One survivor selects Continue once. After both resume driving, pause again and download all three complete logs at the Runtime8 block, before reload. CLIENT2 need not leave. Admission decisions remain unchanged.</p>")
endif()
if(NFS_NET4E12L_RUNTIME8_RETIREMENT)
    set(NFS_NET1_NOTICE "<p><strong>NET-4E12L HOST Runtime8 after native retirement — temporary MEMFS.</strong> Three players race and pause; CLIENT1 leaves through the original UI. One survivor selects Continue once. After both resume driving, CLIENT2 presses Esc. Check pause on both, then Continue once and drive for at least 30 seconds. Download all three complete logs before reload, even if blocked. Safari acceptance remains pending.</p>")
endif()
if(NFS_NET4E12N_HOST_MENU)
    set(NFS_NET1_NOTICE "<p><strong>NET-4E12N HOST N3 menu actions — temporary MEMFS.</strong> Automatic roles; relay8004. Separate sessions: HOST Quit Race → Race Results, then HOST Restart. Download all three complete logs before reloading, including blocked instances. HOST ACK11/10 only; Finish7 unchanged. Full transitions await Safari acceptance.</p>")
endif()
if(NFS_NET4E12P_PASSIVE)
    set(NFS_NET1_NOTICE "<p><strong>NET-4E12P passive pre-Runtime8 diagnostics — temporary MEMFS.</strong> Relay8004, automatic roles. One fresh three-player session: race, HOST Esc once; if blocked wait a few seconds, then download all three complete logs before reload. No Quit Race or Restart. No behavioral fix is included.</p>")
endif()
if(NFS_NET4E12R_FINISH7)
    set(NFS_NET1_NOTICE "<p><strong>NET-4E12R bilateral Finish7 N3 — temporary MEMFS.</strong> Automatic roles, relay8004. Fresh three-player race: HOST Esc, Quit Race → Race Results. Download all three complete logs before reload, even if blocked. Original ACK7 and results transition require Safari acceptance.</p>")
endif()
if(NFS_NET4S2_HOST_MENU)
    set(NFS_NET1_NOTICE "<p><strong>NET-4S2C HOST33/HOST32 N3 — temporary MEMFS.</strong> Automatic roles; relay8004, three endpoints. Separate fresh sessions: A) HOST Quit Race → Race Results → return, check lobby roster/Ready and a new race. B) HOST Quit to Main Menu → original Finish7 → new session. Download all three complete logs before reload, even if blocked. Full Safari acceptance remains pending.</p>")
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
