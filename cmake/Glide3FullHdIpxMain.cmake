# Release configuration for the exact SIM-STUTTER-8 C source archive.
# Its CMake option remains reserved for ordinary MEMFS previews.
function(enable_sim_stutter_8_main)
    if(NOT TARGET nfs3hp OR NOT EMSCRIPTEN
       OR NOT NFS_GLIDE3_GAME_PREVIEW OR NOT NFS_GLIDE3_IPX
       OR NOT NFS_GLIDE3_PERSISTENT_STORAGE OR NOT NFS_WEB_PERFORMANCE
       OR NFS_NET1 OR NFS_GLIDE3_HOST_RANGE_TIMING
       OR NOT NFS_WEB_FLAVOR STREQUAL "glide3-fullhd-ipx-main")
        message(FATAL_ERROR "SIM-STUTTER-8 C release configuration expects the existing persistent FullHD + IPX profile")
    endif()
    target_compile_definitions(nfs3hp PRIVATE NFS_GLIDE3_HOST_RANGE_TIMING=1)
endfunction()

cmake_language(DEFER CALL enable_sim_stutter_8_main)
