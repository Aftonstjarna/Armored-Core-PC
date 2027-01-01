cmake_minimum_required(VERSION 3.20)
project(armored_core_pc VERSION 0.7.1 LANGUAGES C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

# Low-window 64-bit build matching DW2-PC's memory model so 24-bit GPU OT links
# and 32-bit game pointers stay in one 16 MB window below 2 GB.
# Under AC_PIE (default ON on Android, macOS, and non-x86_64 targets), Ps1_Ram and Ps1_Heap are mapped
# in a dynamic 16 MB-aligned arena with base-plus-offset AcPtr32 pointers, and
# __ptr32 function pointers are rewritten into 32-bit handle-table entries (psyq/ac_fn_tbl.h).
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "armored-core-pc Milestone 1A currently targets 64-bit hosts")
endif()

if(ANDROID OR APPLE OR NOT CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64")
    set(AC_PIE_DEFAULT ON)
else()
    set(AC_PIE_DEFAULT OFF)
endif()
option(AC_PIE "Build PIE with dynamic 16 MB-aligned arena (AcPtr32) and 32-bit function handles" ${AC_PIE_DEFAULT})

set(AC_INCLUDES ${CMAKE_SOURCE_DIR})

if(CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64")
    set(AC_M64_FLAG -m64)
else()
    set(AC_M64_FLAG "")
endif()

if(WIN32)
    set(AC_ARCH_FLAGS ${AC_M64_FLAG} -fno-strict-aliasing -fwrapv -fno-common -Wall)
    set(AC_MATH_LIB "")
    if(AC_PIE)
        set(AC_LOW_LINK_FLAGS ${AC_M64_FLAG} -fuse-ld=lld -static-libgcc -static-libstdc++)
    else()
        set(AC_WIN_IMAGE_BASE "0x01000000" CACHE STRING "PE image base below 2 GB")
        set(AC_WIN_ARENA_PAD "0x400000" CACHE STRING "Optional BSS pad bytes before Ps1_Ram to keep 16 MB OT window")
        set(AC_LOW_LINK_FLAGS
            ${AC_M64_FLAG}
            -fuse-ld=lld
            -static-libgcc
            -static-libstdc++
            -Wl,--image-base,${AC_WIN_IMAGE_BASE}
            -Wl,--disable-dynamicbase
            -Wl,--disable-high-entropy-va
        )
    endif()
elseif(ANDROID)
    set(AC_ARCH_FLAGS -fPIC -fno-strict-aliasing -fwrapv -fno-common -Wall)
    set(AC_MATH_LIB m)
    set(AC_LOW_LINK_FLAGS "")
elseif(APPLE)
    set(AC_ARCH_FLAGS -fPIE -fno-strict-aliasing -fwrapv -fno-common -Wall)
    set(AC_MATH_LIB m)
    set(AC_LOW_LINK_FLAGS "")
elseif(AC_PIE)
    set(AC_ARCH_FLAGS ${AC_M64_FLAG} -fPIE -fno-strict-aliasing -fwrapv -fno-common -Wall)
    set(AC_MATH_LIB m)
    set(AC_LOW_LINK_FLAGS ${AC_M64_FLAG} -pie)
else()
    set(AC_ARCH_FLAGS ${AC_M64_FLAG} -fno-pie -fno-strict-aliasing -fwrapv -fno-common -Wall)
    set(AC_MATH_LIB m)
    if(CMAKE_C_COMPILER_ID MATCHES "Clang")
        set(AC_LOW_LINK_FLAGS ${AC_M64_FLAG} -no-pie -Wl,--image-base=0x01000000)
    else()
        set(AC_LOW_LINK_FLAGS ${AC_M64_FLAG} -no-pie -Wl,-Ttext-segment=0x01000000)
    endif()
endif()

if(AC_PIE)
    add_compile_definitions(AC_PIE)
endif()

# SDL3: prefer static linking so binaries carry SDL3 inside with no libSDL3.so dependency.
# If SDL3 isn't preinstalled (or -DAC_FETCH_SDL3=ON is passed), build official SDL3 statically
# via FetchContent. Pass -DAC_SDL3_SHARED=ON to prefer a shared system package instead.
option(AC_FETCH_SDL3 "Build static SDL3 from source via FetchContent" OFF)
option(AC_SDL3_SHARED "Prefer shared SDL3 over static SDL3 when using a preinstalled package" OFF)

if(NOT AC_FETCH_SDL3)
    find_package(SDL3 3.2 QUIET CONFIG)
endif()

if(AC_FETCH_SDL3 OR NOT SDL3_FOUND)
    include(FetchContent)
    set(SDL_SHARED OFF CACHE BOOL "" FORCE)
    set(SDL_STATIC ON CACHE BOOL "" FORCE)
    set(SDL_TESTS OFF CACHE BOOL "" FORCE)
    set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
    set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(SDL_INSTALL OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        SDL3
        GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
        GIT_TAG release-3.4.22
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(SDL3)
endif()

if(AC_SDL3_SHARED AND TARGET SDL3::SDL3-shared)
    set(AC_SDL3_TARGET SDL3::SDL3-shared)
elseif(TARGET SDL3::SDL3-static)
    set(AC_SDL3_TARGET SDL3::SDL3-static)
elseif(TARGET SDL3::SDL3-shared)
    set(AC_SDL3_TARGET SDL3::SDL3-shared)
else()
    set(AC_SDL3_TARGET SDL3::SDL3)
endif()

# Core GTE + libgte + PS1 memory arena (zero copyrighted binary tables).
add_library(ac_gte STATIC
    psyq/ac_fn_tbl.c
    psyq/gte.c
    psyq/libgte.c
    psyq/ps1mem.c
    psyq/ps1mem_arena.c
    psyq/psyq_log.c
)
target_compile_options(ac_gte PRIVATE ${AC_ARCH_FLAGS} -funsigned-char)
target_include_directories(ac_gte PUBLIC ${AC_INCLUDES} ${CMAKE_SOURCE_DIR}/psyq)
target_link_libraries(ac_gte PUBLIC ${AC_MATH_LIB})

# Emulated PS1 GPU/HD/Vulkan/PGXP/SPU/XA/MDEC backend (from DW2-PC, CC0 1.0).
add_library(ac_backend STATIC
    backend/mdec.c
    backend/pgxp.c
    backend/psxgpu.c
    backend/psxgpu_hd.c
    backend/psxgpu_hw.c
    backend/psxgpu_tex.c
    backend/psxspu.c
    backend/sharpen.c
    backend/xadec.c
)
target_compile_options(ac_backend PRIVATE ${AC_ARCH_FLAGS} -funsigned-char)
target_include_directories(ac_backend PUBLIC ${AC_INCLUDES})
target_link_libraries(ac_backend PUBLIC ${AC_SDL3_TARGET} ac_gte ${AC_MATH_LIB})

# Extracted-disc filesystem backend implementing psyq/libcd.c's Host_Pak* interface.
add_library(ac_disc_fs STATIC
    host/disc_fs.c
)
target_compile_options(ac_disc_fs PRIVATE ${AC_ARCH_FLAGS})
target_include_directories(ac_disc_fs PUBLIC ${AC_INCLUDES})

# PsyQ SDK runtime layer (GPU, CD, ETC, PAD, CARD, PRESS, BIOS/API, libsnd stubs).
add_library(ac_psyq STATIC
    psyq/libapi.c
    psyq/libcd.c
    psyq/libetc.c
    psyq/libgpu.c
    psyq/libmcrd.c
    psyq/libpad.c
    psyq/libpress.c
    psyq/libsnd_ac.c
)
target_compile_options(ac_psyq PRIVATE ${AC_ARCH_FLAGS} -funsigned-char)
target_include_directories(ac_psyq PUBLIC ${AC_INCLUDES} ${CMAKE_SOURCE_DIR}/psyq)
target_link_libraries(ac_psyq PUBLIC ac_backend ac_disc_fs ac_gte)

# SDL3 + headless host runtime.
add_library(ac_host STATIC
    backend/psxgpu_filter.c
    host/achievements.c
    host/android_bridge.c
    host/audio.c
    host/card.c
    host/cheats.c
    host/config.c
    host/cutscene.c
    host/emblem/emblem_browse.c
    host/emblem/emblem_convert.c
    host/emblem/emblem_disc.c
    host/emblem/emblem_grid.c
    host/emblem/emblem_hint.c
    host/emblem/emblem_history.c
    host/emblem/emblem_host.c
    host/emblem/emblem_image.c
    host/emblem/emblem_import.c
    host/emblem/emblem_library.c
    host/emblem/emblem_mirror.c
    host/emblem/emblem_pan.c
    host/emblem/emblem_pick.c
    host/emblem/emblem_png.c
    host/emblem/emblem_samples.c
    host/emblem/emblem_tools.c
    host/host.c
    host/input.c
    host/interp.c
    host/locale.c
    host/mod.c
    host/music.c
    host/overlay.c
    host/pacer.c
    host/rollback.c
    host/save.c
    host/shot.c
    host/sio_lan.c
    host/touch_controls.c
    third_party/cjson/cJSON.c
)
target_compile_options(ac_host PRIVATE ${AC_ARCH_FLAGS})
target_compile_definitions(ac_host PRIVATE AC_GAME_ID="ac1" AC_PORT_VERSION="${PROJECT_VERSION}")
target_include_directories(ac_host PUBLIC ${AC_INCLUDES})
target_link_libraries(ac_host PUBLIC ${AC_SDL3_TARGET} ac_backend ac_disc_fs ac_psyq)
if(WIN32)
    target_link_libraries(ac_host PUBLIC ws2_32 ole32 shell32)
endif()

# Auto-generated PS1 RAM symbol bindings for AC1 main + overlays.
find_package(Python3 REQUIRED COMPONENTS Interpreter)
if(AC_PIE)
    set(AC1_RAM_SYMS_OUT ${CMAKE_BINARY_DIR}/ac1_ram_syms.h)
    set(AC1_RAM_SYMS_FMT pie-header)
elseif(WIN32)
    set(AC1_RAM_SYMS_OUT ${CMAKE_BINARY_DIR}/ac1_syms.S)
    set(AC1_RAM_SYMS_FMT coff-asm)
else()
    set(AC1_RAM_SYMS_OUT ${CMAKE_BINARY_DIR}/ac1_syms.ld)
    set(AC1_RAM_SYMS_FMT ld)
endif()
set(AC1_RENAMED_MISSION_OVERLAYS
    fdat002 fdat004 fdat006 fdat008 fdat010 fdat012
    fdat014 fdat016 fdat018 fdat020 fdat022 fdat024
    fdat026 fdat028 fdat030 fdat034 fdat036 fdat038
    fdat040 fdat042 fdat044 fdat046 fdat048 fdat050
    fdat052 fdat054 fdat056 fdat060 fdat062 fdat064
    fdat066 fdat068 fdat070 fdat072 fdat074 fdat076
    fdat080 fdat082 fdat084 fdat086 fdat088 fdat090
    fdat092 fdat094 fdat096 fdat098 fdat120 fdat140
)

set(AC1_LINK_STAGE_OVERLAYS
    fdat180 fdat182 fdat184 fdat186
)

set(AC1_SYM_INPUTS
    ${CMAKE_SOURCE_DIR}/games/ac1/include/main.h
    ${CMAKE_SOURCE_DIR}/games/ac1/include/engine.h
    ${CMAKE_SOURCE_DIR}/games/ac1/include/render.h
    ${CMAKE_SOURCE_DIR}/games/ac1/include/mission.h
    ${CMAKE_SOURCE_DIR}/games/ac1/include/fdat201.h
    ${CMAKE_SOURCE_DIR}/games/ac1/include/fdat202.h
    ${CMAKE_SOURCE_DIR}/games/ac1/include/fdat203.h
    ${CMAKE_SOURCE_DIR}/games/ac1/include/fdat204.h
    ${CMAKE_SOURCE_DIR}/games/ac1/include/fdat000.h
    ${CMAKE_SOURCE_DIR}/games/ac1/include/fdat160.h
    ${CMAKE_SOURCE_DIR}/games/ac1/include/fdat162.h
    ${CMAKE_SOURCE_DIR}/games/ac1/include/fdat164.h
    ${CMAKE_SOURCE_DIR}/games/ac1/include/fdat166.h
    ${CMAKE_SOURCE_DIR}/games/ac1/src/main/1664.c
    ${CMAKE_SOURCE_DIR}/games/ac1/src/fdat201/fdat201.c
    ${CMAKE_SOURCE_DIR}/games/ac1/src/fdat202/fdat202.c
    ${CMAKE_SOURCE_DIR}/games/ac1/src/fdat203/fdat203.c
    ${CMAKE_SOURCE_DIR}/games/ac1/src/fdat204/fdat204.c
    ${CMAKE_SOURCE_DIR}/games/ac1/src/fdat000/fdat000.c
    ${CMAKE_SOURCE_DIR}/games/ac1/src/fdat160/fdat160.c
    ${CMAKE_SOURCE_DIR}/games/ac1/src/fdat162/fdat162.c
    ${CMAKE_SOURCE_DIR}/games/ac1/src/fdat164/fdat164.c
    ${CMAKE_SOURCE_DIR}/games/ac1/src/fdat166/fdat166.c
    ${CMAKE_SOURCE_DIR}/games/ac1/src/vs_cross/fdat160_203.c
    ${CMAKE_SOURCE_DIR}/games/ac1/src/vs_cross/fdat162_203.c
    ${CMAKE_SOURCE_DIR}/games/ac1/src/vs_cross/fdat164_203.c
    ${CMAKE_SOURCE_DIR}/games/ac1/src/vs_cross/fdat166_203.c
    ${CMAKE_SOURCE_DIR}/games/ac1/src/vs_cross/fdat180_204.c
    ${CMAKE_SOURCE_DIR}/games/ac1/src/vs_cross/fdat182_204.c
    ${CMAKE_SOURCE_DIR}/games/ac1/src/vs_cross/fdat184_204.c
    ${CMAKE_SOURCE_DIR}/games/ac1/src/vs_cross/fdat186_204.c
)
set(AC1_LINK_STAGE_SRCS)
foreach(OVL ${AC1_LINK_STAGE_OVERLAYS})
    list(APPEND AC1_SYM_INPUTS
        ${CMAKE_SOURCE_DIR}/games/ac1/include/${OVL}.h
        ${CMAKE_SOURCE_DIR}/games/ac1/src/${OVL}/${OVL}.c
    )
    list(APPEND AC1_LINK_STAGE_SRCS
        games/ac1/src/${OVL}/${OVL}.c
        games/ac1/src/${OVL}/${OVL}_relocs.c
    )
endforeach()
set(AC1_MISSION_SRCS)
foreach(OVL ${AC1_RENAMED_MISSION_OVERLAYS})
    list(APPEND AC1_SYM_INPUTS
        ${CMAKE_SOURCE_DIR}/games/ac1/include/${OVL}.h
        ${CMAKE_SOURCE_DIR}/games/ac1/include/${OVL}_rename.h
        ${CMAKE_SOURCE_DIR}/games/ac1/src/${OVL}/${OVL}.c
    )
    list(APPEND AC1_MISSION_SRCS
        games/ac1/src/${OVL}/${OVL}.c
        games/ac1/src/${OVL}/${OVL}_relocs.c
    )
endforeach()

if(WIN32 AND NOT AC_PIE)
    add_custom_command(
        OUTPUT ${AC1_RAM_SYMS_OUT}
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/gen_ram_syms.py
                --format ${AC1_RAM_SYMS_FMT}
                --pad-bytes ${AC_WIN_ARENA_PAD}
                --out ${AC1_RAM_SYMS_OUT}
                ${AC1_SYM_INPUTS}
        DEPENDS ${CMAKE_SOURCE_DIR}/tools/gen_ram_syms.py
                ${AC1_SYM_INPUTS}
        COMMENT "Generating AC1 RAM symbol map (${AC1_RAM_SYMS_FMT})"
    )
    set(AC1_RAM_SYMS_SRC ${AC1_RAM_SYMS_OUT})
else()
    add_custom_command(
        OUTPUT ${AC1_RAM_SYMS_OUT}
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/gen_ram_syms.py
                --format ${AC1_RAM_SYMS_FMT}
                --out ${AC1_RAM_SYMS_OUT}
                ${AC1_SYM_INPUTS}
        DEPENDS ${CMAKE_SOURCE_DIR}/tools/gen_ram_syms.py
                ${AC1_SYM_INPUTS}
        COMMENT "Generating AC1 RAM symbol map (${AC1_RAM_SYMS_FMT})"
    )
    set(AC1_RAM_SYMS_SRC "")
endif()
add_custom_target(ac1_ram_syms DEPENDS ${AC1_RAM_SYMS_OUT})

if(AC_PIE)
    set(AC1_PIE_GEN_DIR ${CMAKE_BINARY_DIR}/ac1_pie_gen)
    set(AC1_PIE_MANIFEST ${AC1_PIE_GEN_DIR}/manifest.json)
    set(AC1_PIE_BASE_ARGS
        "-DAC_NATIVE" "-DAC_PIE_AST_PARSE" "-DVER_USA" "-D_LANGUAGE_C" "-std=gnu11"
        "-fms-extensions" "-funsigned-char" "-w"
        "-Wno-incompatible-pointer-types" "-Wno-int-conversion"
        "-Wno-implicit-function-declaration" "-Wno-return-mismatch"
        "-I${CMAKE_SOURCE_DIR}"
        "-I${CMAKE_SOURCE_DIR}/psyq"
        "-I${CMAKE_SOURCE_DIR}/games/ac1/include"
    )
    if(AC_M64_FLAG)
        list(APPEND AC1_PIE_BASE_ARGS "${AC_M64_FLAG}")
    endif()
    if(CMAKE_C_COMPILER_TARGET)
        list(APPEND AC1_PIE_BASE_ARGS "--target=${CMAKE_C_COMPILER_TARGET}")
    endif()
    if(CMAKE_SYSROOT)
        list(APPEND AC1_PIE_BASE_ARGS "--sysroot=${CMAKE_SYSROOT}")
    endif()
    if(APPLE AND CMAKE_OSX_SYSROOT)
        list(APPEND AC1_PIE_BASE_ARGS "-isysroot" "${CMAKE_OSX_SYSROOT}")
    endif()
    set(AC_SDL3_ALL_INCS "")
    get_target_property(AC_SDL3_INCS ${AC_SDL3_TARGET} INTERFACE_INCLUDE_DIRECTORIES)
    if(AC_SDL3_INCS)
        list(APPEND AC_SDL3_ALL_INCS ${AC_SDL3_INCS})
    endif()
    if(TARGET SDL3::Headers)
        get_target_property(AC_SDL3_HDR_INCS SDL3::Headers INTERFACE_INCLUDE_DIRECTORIES)
        if(AC_SDL3_HDR_INCS)
            list(APPEND AC_SDL3_ALL_INCS ${AC_SDL3_HDR_INCS})
        endif()
    endif()
    if(SDL3_INCLUDE_DIRS)
        list(APPEND AC_SDL3_ALL_INCS ${SDL3_INCLUDE_DIRS})
    endif()
    if(DEFINED SDL3_SOURCE_DIR AND EXISTS "${SDL3_SOURCE_DIR}/include")
        list(APPEND AC_SDL3_ALL_INCS "${SDL3_SOURCE_DIR}/include")
    endif()
    if(AC_SDL3_ALL_INCS)
        set(AC_SDL3_CLEAN_INCS "")
        foreach(INC_D ${AC_SDL3_ALL_INCS})
            if(INC_D MATCHES "^\\$<BUILD_INTERFACE:(.+)>$")
                set(INC_D "${CMAKE_MATCH_1}")
            endif()
            if(EXISTS "${INC_D}")
                list(APPEND AC_SDL3_CLEAN_INCS "${INC_D}")
            endif()
        endforeach()
        if(AC_SDL3_CLEAN_INCS)
            list(REMOVE_DUPLICATES AC_SDL3_CLEAN_INCS)
            foreach(INC_D ${AC_SDL3_CLEAN_INCS})
                list(APPEND AC1_PIE_BASE_ARGS "-I${INC_D}")
            endforeach()
        endif()
    endif()

    set(AC1_PIE_MANIFEST_ITEMS "")
    set(AC1_PIE_SRC_LIST "")
    set(AC1_PIE_DEPS ${AC1_RAM_SYMS_OUT} ${CMAKE_SOURCE_DIR}/tools/ac1_pie_transform.py)
    set(AC1_PIE_OUTPUTS "")

    # Helper macro to emit one transformed source entry.
    function(ac1_pie_add_src REL_SRC)
        set(EXTRA_INCS ${ARGN})
        set(SRC_ABS "${CMAKE_SOURCE_DIR}/${REL_SRC}")
        string(REGEX REPLACE "^games/ac1/" "" SHORT_REL "${REL_SRC}")
        set(DST_ABS "${AC1_PIE_GEN_DIR}/${SHORT_REL}")
        set(ARGS_JSON "")
        foreach(A ${AC1_PIE_BASE_ARGS})
            if(ARGS_JSON)
                string(APPEND ARGS_JSON ", ")
            endif()
            string(APPEND ARGS_JSON "\"${A}\"")
        endforeach()
        foreach(INC ${EXTRA_INCS})
            string(APPEND ARGS_JSON ", \"-include\", \"${INC}\"")
        endforeach()
        set(ITEM "{\"src\": \"${SRC_ABS}\", \"dst\": \"${DST_ABS}\", \"args\": [${ARGS_JSON}]}")
        if(AC1_PIE_MANIFEST_ITEMS)
            set(AC1_PIE_MANIFEST_ITEMS "${AC1_PIE_MANIFEST_ITEMS},\n    ${ITEM}" PARENT_SCOPE)
        else()
            set(AC1_PIE_MANIFEST_ITEMS "    ${ITEM}" PARENT_SCOPE)
        endif()
        set(AC1_PIE_SRC_LIST ${AC1_PIE_SRC_LIST} "${DST_ABS}" PARENT_SCOPE)
        set(AC1_PIE_DEPS ${AC1_PIE_DEPS} "${SRC_ABS}" PARENT_SCOPE)
        set(AC1_PIE_OUTPUTS ${AC1_PIE_OUTPUTS} "${DST_ABS}" PARENT_SCOPE)
        if(EXTRA_INCS)
            set(PROP_OPTS "")
            foreach(INC ${EXTRA_INCS})
                list(APPEND PROP_OPTS "-include" "${INC}")
            endforeach()
            set_source_files_properties("${DST_ABS}" PROPERTIES COMPILE_OPTIONS "${PROP_OPTS}")
        endif()
    endfunction()

    ac1_pie_add_src(games/ac1/src/main/1664.c)
    ac1_pie_add_src(games/ac1/src/fdat201/fdat201.c)
    ac1_pie_add_src(games/ac1/src/fdat202/fdat202.c "${CMAKE_SOURCE_DIR}/games/ac1/include/fdat202_rename.h")
    ac1_pie_add_src(games/ac1/src/fdat203/fdat203.c "${CMAKE_SOURCE_DIR}/games/ac1/include/fdat203_rename.h")
    ac1_pie_add_src(games/ac1/src/fdat204/fdat204.c "${CMAKE_SOURCE_DIR}/games/ac1/include/fdat204_rename.h")
    ac1_pie_add_src(games/ac1/src/fdat000/fdat000.c "${CMAKE_SOURCE_DIR}/games/ac1/include/fdat202_rename.h")
    foreach(OVL ${AC1_RENAMED_MISSION_OVERLAYS})
        ac1_pie_add_src(games/ac1/src/${OVL}/${OVL}.c
            "${CMAKE_SOURCE_DIR}/games/ac1/include/fdat202_rename.h"
            "${CMAKE_SOURCE_DIR}/games/ac1/include/${OVL}_rename.h"
        )
    endforeach()
    foreach(OVL ${AC1_LINK_STAGE_OVERLAYS})
        ac1_pie_add_src(games/ac1/src/${OVL}/${OVL}.c
            "${CMAKE_SOURCE_DIR}/games/ac1/include/fdat203_rename.h"
            "${CMAKE_SOURCE_DIR}/games/ac1/include/${OVL}_rename.h"
        )
    endforeach()
    ac1_pie_add_src(games/ac1/src/fdat188/fdat188.c)
    ac1_pie_add_src(games/ac1/src/fdat160/fdat160.c "${CMAKE_SOURCE_DIR}/games/ac1/include/fdat204_rename.h" "${CMAKE_SOURCE_DIR}/games/ac1/include/fdat160_rename.h")
    ac1_pie_add_src(games/ac1/src/fdat162/fdat162.c "${CMAKE_SOURCE_DIR}/games/ac1/include/fdat204_rename.h" "${CMAKE_SOURCE_DIR}/games/ac1/include/fdat162_rename.h")
    ac1_pie_add_src(games/ac1/src/fdat164/fdat164.c "${CMAKE_SOURCE_DIR}/games/ac1/include/fdat204_rename.h" "${CMAKE_SOURCE_DIR}/games/ac1/include/fdat164_rename.h")
    ac1_pie_add_src(games/ac1/src/fdat166/fdat166.c "${CMAKE_SOURCE_DIR}/games/ac1/include/fdat204_rename.h" "${CMAKE_SOURCE_DIR}/games/ac1/include/fdat166_rename.h")

    # Copy vs_cross wrapper files into ac1_pie_gen/src/vs_cross/ so relative #include "../fdatXXX/..." picks up transformed files.
    set(AC1_VS_CROSS_COPIES "")
    foreach(VSF fdat160_203 fdat162_203 fdat164_203 fdat166_203 fdat180_204 fdat182_204 fdat184_204 fdat186_204)
        configure_file(
            "${CMAKE_SOURCE_DIR}/games/ac1/src/vs_cross/${VSF}.c"
            "${AC1_PIE_GEN_DIR}/src/vs_cross/${VSF}.c"
            COPYONLY
        )
        list(APPEND AC1_VS_CROSS_COPIES "${AC1_PIE_GEN_DIR}/src/vs_cross/${VSF}.c")
    endforeach()

    file(GLOB AC1_ORIG_HEADERS "${CMAKE_SOURCE_DIR}/games/ac1/include/*.h")
    list(APPEND AC1_PIE_DEPS ${AC1_ORIG_HEADERS})

    file(MAKE_DIRECTORY "${AC1_PIE_GEN_DIR}")
    file(WRITE "${AC1_PIE_MANIFEST}"
        "{\n"
        "  \"src_include\": \"${CMAKE_SOURCE_DIR}/games/ac1/include\",\n"
        "  \"dst_include\": \"${AC1_PIE_GEN_DIR}/include\",\n"
        "  \"sources\": [\n${AC1_PIE_MANIFEST_ITEMS}\n  ]\n"
        "}\n"
    )

    set(AC1_PIE_STAMP ${AC1_PIE_GEN_DIR}/.stamp)
    add_custom_command(
        OUTPUT ${AC1_PIE_OUTPUTS} ${AC1_PIE_STAMP}
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/ac1_pie_transform.py
                --mode batch
                --clang "${CMAKE_C_COMPILER}"
                --manifest "${AC1_PIE_MANIFEST}"
                --jobs 8
        COMMAND ${CMAKE_COMMAND} -E touch ${AC1_PIE_STAMP}
        DEPENDS ${AC1_PIE_DEPS}
        COMMENT "Transforming AC1 headers & sources for AC_PIE (AcFn32 + base-pointer RAM)"
    )
    add_custom_target(ac1_pie_gen DEPENDS ${AC1_PIE_STAMP})

    # Collect all *_relocs.c sources directly (already AC_PIE-aware).
    set(AC1_RELOC_SRCS
        games/ac1/src/fdat201/fdat201_relocs.c
        games/ac1/src/fdat202/fdat202_relocs.c
        games/ac1/src/fdat203/fdat203_relocs.c
        games/ac1/src/fdat204/fdat204_relocs.c
        games/ac1/src/fdat000/fdat000_relocs.c
        games/ac1/src/fdat188/fdat188_relocs.c
        games/ac1/src/fdat160/fdat160_relocs.c
        games/ac1/src/fdat162/fdat162_relocs.c
        games/ac1/src/fdat164/fdat164_relocs.c
        games/ac1/src/fdat166/fdat166_relocs.c
        games/ac1/src/vs_cross/vs_stage_cross_relocs.c
    )
    foreach(OVL ${AC1_RENAMED_MISSION_OVERLAYS})
        list(APPEND AC1_RELOC_SRCS games/ac1/src/${OVL}/${OVL}_relocs.c)
    endforeach()
    foreach(OVL ${AC1_LINK_STAGE_OVERLAYS})
        list(APPEND AC1_RELOC_SRCS games/ac1/src/${OVL}/${OVL}_relocs.c)
    endforeach()

    if(ANDROID)
        add_library(ac1 SHARED
            games/ac1/src/main/ac1_mods.c
            games/ac1/src/main/ac1_missions.c
            games/ac1/src/main/ac1_coop.c
            games/ac1/src/main/ovl_stub.c
            ${AC1_PIE_SRC_LIST}
            ${AC1_VS_CROSS_COPIES}
            ${AC1_RELOC_SRCS}
        )
        set_target_properties(ac1 PROPERTIES OUTPUT_NAME "main")
    else()
        add_executable(ac1
            games/ac1/src/main/ac1_mods.c
            games/ac1/src/main/ac1_missions.c
            games/ac1/src/main/ac1_coop.c
            games/ac1/src/main/ovl_stub.c
            ${AC1_PIE_SRC_LIST}
            ${AC1_VS_CROSS_COPIES}
            ${AC1_RELOC_SRCS}
        )
    endif()
    add_dependencies(ac1 ac1_pie_gen)
else()
# AC1 executable (main + FDAT_201 + FDAT_202 + FDAT_204 + 49 mission overlays + FDAT_160..168 VS stages).
add_executable(ac1
    ${AC1_RAM_SYMS_SRC}
    games/ac1/src/main/1664.c
    games/ac1/src/main/ac1_mods.c
    games/ac1/src/main/ac1_missions.c
    games/ac1/src/main/ac1_coop.c
    games/ac1/src/main/ovl_stub.c
    games/ac1/src/fdat201/fdat201.c
    games/ac1/src/fdat201/fdat201_relocs.c
    games/ac1/src/fdat202/fdat202.c
    games/ac1/src/fdat202/fdat202_relocs.c
    games/ac1/src/fdat203/fdat203.c
    games/ac1/src/fdat203/fdat203_relocs.c
    games/ac1/src/fdat204/fdat204.c
    games/ac1/src/fdat204/fdat204_relocs.c
    games/ac1/src/fdat000/fdat000.c
    games/ac1/src/fdat000/fdat000_relocs.c
    ${AC1_MISSION_SRCS}
    ${AC1_LINK_STAGE_SRCS}
    games/ac1/src/fdat188/fdat188.c
    games/ac1/src/fdat188/fdat188_relocs.c
    games/ac1/src/fdat160/fdat160.c
    games/ac1/src/fdat160/fdat160_relocs.c
    games/ac1/src/fdat162/fdat162.c
    games/ac1/src/fdat162/fdat162_relocs.c
    games/ac1/src/fdat164/fdat164.c
    games/ac1/src/fdat164/fdat164_relocs.c
    games/ac1/src/fdat166/fdat166.c
    games/ac1/src/fdat166/fdat166_relocs.c
    games/ac1/src/vs_cross/fdat160_203.c
    games/ac1/src/vs_cross/fdat162_203.c
    games/ac1/src/vs_cross/fdat164_203.c
    games/ac1/src/vs_cross/fdat166_203.c
    games/ac1/src/vs_cross/fdat180_204.c
    games/ac1/src/vs_cross/fdat182_204.c
    games/ac1/src/vs_cross/fdat184_204.c
    games/ac1/src/vs_cross/fdat186_204.c
    games/ac1/src/vs_cross/vs_stage_cross_relocs.c
)
endif()
set_source_files_properties(
    games/ac1/src/fdat202/fdat202.c
    games/ac1/src/fdat202/fdat202_relocs.c
    games/ac1/src/fdat000/fdat000.c
    games/ac1/src/fdat000/fdat000_relocs.c
    PROPERTIES COMPILE_OPTIONS "-include;${CMAKE_SOURCE_DIR}/games/ac1/include/fdat202_rename.h"
)
foreach(OVL ${AC1_RENAMED_MISSION_OVERLAYS})
    set_source_files_properties(
        games/ac1/src/${OVL}/${OVL}.c
        games/ac1/src/${OVL}/${OVL}_relocs.c
        PROPERTIES COMPILE_OPTIONS "-include;${CMAKE_SOURCE_DIR}/games/ac1/include/fdat202_rename.h;-include;${CMAKE_SOURCE_DIR}/games/ac1/include/${OVL}_rename.h"
    )
endforeach()
set_source_files_properties(
    games/ac1/src/fdat203/fdat203.c
    games/ac1/src/fdat203/fdat203_relocs.c
    PROPERTIES COMPILE_OPTIONS "-include;${CMAKE_SOURCE_DIR}/games/ac1/include/fdat203_rename.h"
)
foreach(OVL ${AC1_LINK_STAGE_OVERLAYS})
    set_source_files_properties(
        games/ac1/src/${OVL}/${OVL}.c
        games/ac1/src/${OVL}/${OVL}_relocs.c
        PROPERTIES COMPILE_OPTIONS "-include;${CMAKE_SOURCE_DIR}/games/ac1/include/fdat203_rename.h;-include;${CMAKE_SOURCE_DIR}/games/ac1/include/${OVL}_rename.h"
    )
endforeach()
set_source_files_properties(
    games/ac1/src/fdat204/fdat204.c
    games/ac1/src/fdat204/fdat204_relocs.c
    PROPERTIES COMPILE_OPTIONS "-include;${CMAKE_SOURCE_DIR}/games/ac1/include/fdat204_rename.h"
)
set_source_files_properties(
    games/ac1/src/fdat160/fdat160.c
    games/ac1/src/fdat160/fdat160_relocs.c
    PROPERTIES COMPILE_OPTIONS "-include;${CMAKE_SOURCE_DIR}/games/ac1/include/fdat204_rename.h;-include;${CMAKE_SOURCE_DIR}/games/ac1/include/fdat160_rename.h"
)
set_source_files_properties(
    games/ac1/src/fdat162/fdat162.c
    games/ac1/src/fdat162/fdat162_relocs.c
    PROPERTIES COMPILE_OPTIONS "-include;${CMAKE_SOURCE_DIR}/games/ac1/include/fdat204_rename.h;-include;${CMAKE_SOURCE_DIR}/games/ac1/include/fdat162_rename.h"
)
set_source_files_properties(
    games/ac1/src/fdat164/fdat164.c
    games/ac1/src/fdat164/fdat164_relocs.c
    PROPERTIES COMPILE_OPTIONS "-include;${CMAKE_SOURCE_DIR}/games/ac1/include/fdat204_rename.h;-include;${CMAKE_SOURCE_DIR}/games/ac1/include/fdat164_rename.h"
)
set_source_files_properties(
    games/ac1/src/fdat166/fdat166.c
    games/ac1/src/fdat166/fdat166_relocs.c
    PROPERTIES COMPILE_OPTIONS "-include;${CMAKE_SOURCE_DIR}/games/ac1/include/fdat204_rename.h;-include;${CMAKE_SOURCE_DIR}/games/ac1/include/fdat166_rename.h"
)
# Embedded Rust disc installer (first-time setup GUI + CLI flags in ac1).
option(AC_EMBED_INSTALLER "Embed the Rust disc installer into ac1" ON)
option(AC_CARGO_OFFLINE "Pass --offline to Cargo when building the embedded installer" OFF)
if(ANDROID)
    set(AC_INSTALLER_GUI_DEFAULT OFF)
else()
    set(AC_INSTALLER_GUI_DEFAULT ON)
endif()
option(AC_INSTALLER_GUI "Include desktop egui installer GUI in libac_installer.a" ${AC_INSTALLER_GUI_DEFAULT})
if(WIN32)
    set(AC_DEFAULT_CARGO_TARGET "x86_64-pc-windows-gnullvm")
elseif(ANDROID)
    set(AC_DEFAULT_CARGO_TARGET "aarch64-linux-android")
else()
    set(AC_DEFAULT_CARGO_TARGET "")
endif()
set(AC_CARGO_TARGET "${AC_DEFAULT_CARGO_TARGET}" CACHE STRING "Optional Rust target triple for embedded installer")

if(AC_EMBED_INSTALLER)
    find_program(CARGO_EXECUTABLE cargo)
    if(NOT CARGO_EXECUTABLE)
        message(FATAL_ERROR "cargo not found (install Rust/Cargo or configure with -DAC_EMBED_INSTALLER=OFF)")
    endif()
    set(AC_CARGO_FLAGS build --release --lib --locked)
    if(NOT AC_INSTALLER_GUI)
        list(APPEND AC_CARGO_FLAGS --no-default-features)
    endif()
    if(AC_CARGO_TARGET)
        list(APPEND AC_CARGO_FLAGS --target ${AC_CARGO_TARGET})
        set(AC_INSTALLER_LIB ${CMAKE_SOURCE_DIR}/installer/target/${AC_CARGO_TARGET}/release/libac_installer.a)
    else()
        set(AC_INSTALLER_LIB ${CMAKE_SOURCE_DIR}/installer/target/release/libac_installer.a)
    endif()
    if(AC_CARGO_OFFLINE)
        list(APPEND AC_CARGO_FLAGS --offline)
    endif()
    list(APPEND AC_CARGO_FLAGS --manifest-path ${CMAKE_SOURCE_DIR}/installer/Cargo.toml)
    add_custom_command(
        OUTPUT ${AC_INSTALLER_LIB}
        COMMAND ${CARGO_EXECUTABLE} ${AC_CARGO_FLAGS}
        DEPENDS ${CMAKE_SOURCE_DIR}/installer/Cargo.toml
                ${CMAKE_SOURCE_DIR}/installer/Cargo.lock
                ${CMAKE_SOURCE_DIR}/installer/src/lib.rs
                ${CMAKE_SOURCE_DIR}/installer/src/disc.rs
                ${CMAKE_SOURCE_DIR}/installer/src/extract.rs
                ${CMAKE_SOURCE_DIR}/installer/src/ffi.rs
                ${CMAKE_SOURCE_DIR}/installer/src/gui.rs
                ${CMAKE_SOURCE_DIR}/installer/src/manifest.rs
                ${CMAKE_SOURCE_DIR}/installer/src/mods.rs
                ${CMAKE_SOURCE_DIR}/installer/src/slang.rs
                ${CMAKE_SOURCE_DIR}/installer/src/undub.rs
                ${CMAKE_SOURCE_DIR}/configs/ac1/manifest.txt
                ${CMAKE_SOURCE_DIR}/configs/pp/manifest.txt
                ${CMAKE_SOURCE_DIR}/configs/moa/manifest.txt
        COMMENT "Building embedded Rust disc installer (libac_installer.a)"
    )
    add_custom_target(ac_installer_build DEPENDS ${AC_INSTALLER_LIB})
    target_compile_definitions(ac_host PRIVATE AC_HAVE_INSTALLER)
    if(AC_INSTALLER_GUI)
        target_compile_definitions(ac_host PRIVATE AC_HAVE_SLANG)
    endif()
endif()

add_dependencies(ac1 ac1_ram_syms)
target_compile_definitions(ac1 PRIVATE AC_NATIVE VER_USA _LANGUAGE_C)
# Clang 22's X86 SelectionDAG crashes under -O3 on -fms-extensions/__ptr32 decompiled game code;
# keep game sources at -O0 while runtime/backend libraries and libac_installer.a build at Release -O3.
target_compile_options(ac1 PRIVATE
    ${AC_ARCH_FLAGS} -O0 -fms-extensions -funsigned-char -w -Wno-incompatible-pointer-types -Wno-int-conversion -Wno-implicit-function-declaration -Wno-return-mismatch
)
if(AC_PIE)
    target_include_directories(ac1 PRIVATE ${AC1_PIE_GEN_DIR}/include ${CMAKE_BINARY_DIR} ${AC_INCLUDES} ${CMAKE_SOURCE_DIR}/games/ac1/include)
else()
    target_include_directories(ac1 PRIVATE ${AC_INCLUDES} ${CMAKE_SOURCE_DIR}/games/ac1/include)
endif()
if(AC_EMBED_INSTALLER)
    add_dependencies(ac1 ac_installer_build)
    set_target_properties(ac1 PROPERTIES LINKER_LANGUAGE CXX)
    if(WIN32)
        target_link_libraries(ac1 PRIVATE
            ac_host ${AC_INSTALLER_LIB} ac_psyq ac_backend ac_disc_fs ac_gte ${AC_SDL3_TARGET}
            ws2_32 opengl32 gdi32 user32 shell32 advapi32 ole32 oleaut32 comdlg32 comctl32
            dwmapi uxtheme shlwapi propsys imm32 msimg32 winspool bcrypt ntdll userenv
            dbghelp synchronization uuid winmm version setupapi cfgmgr32 shcore
        )
    elseif(ANDROID)
        target_link_libraries(ac1 PRIVATE ac_host ${AC_INSTALLER_LIB} ac_psyq ac_backend ac_disc_fs ac_gte ${AC_SDL3_TARGET} log android m)
    elseif(APPLE)
        target_link_libraries(ac1 PRIVATE
            ac_host ${AC_INSTALLER_LIB} ac_psyq ac_backend ac_disc_fs ac_gte ${AC_SDL3_TARGET}
            "-framework AppKit" "-framework Cocoa" "-framework CoreFoundation"
            "-framework CoreGraphics" "-framework CoreServices" "-framework CoreVideo"
            "-framework Foundation" "-framework IOKit" "-framework Metal"
            "-framework OpenGL" "-framework QuartzCore" "-framework Security"
            "-framework UniformTypeIdentifiers"
            pthread dl m
        )
    else()
        target_link_libraries(ac1 PRIVATE ac_host ${AC_INSTALLER_LIB} ac_psyq ac_backend ac_disc_fs ac_gte ${AC_SDL3_TARGET} pthread dl m)
    endif()
else()
    if(ANDROID)
        target_link_libraries(ac1 PRIVATE ac_host ac_psyq ac_backend ac_disc_fs ac_gte ${AC_SDL3_TARGET} log android m)
    else()
        target_link_libraries(ac1 PRIVATE ac_host ac_psyq ac_backend ac_disc_fs ac_gte ${AC_SDL3_TARGET} ${AC_MATH_LIB})
    endif()
endif()

if(WIN32 AND NOT AC_PIE)
    target_compile_definitions(ac_psyq PRIVATE
        EnterCriticalSection=Psyq_EnterCriticalSection
        ExitCriticalSection=Psyq_ExitCriticalSection
    )
    target_compile_definitions(ac1 PRIVATE
        EnterCriticalSection=Psyq_EnterCriticalSection
        ExitCriticalSection=Psyq_ExitCriticalSection
    )
    target_link_options(ac1 PRIVATE ${AC_LOW_LINK_FLAGS} -Wl,-Map,${CMAKE_BINARY_DIR}/ac1.map)
    add_custom_command(TARGET ac1 POST_BUILD
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/check_pe_layout.py
                --exe $<TARGET_FILE:ac1>
                --map ${CMAKE_BINARY_DIR}/ac1.map
        COMMENT "Checking Windows PE low-window layout and 16 MB OT arena"
    )
elseif(AC_PIE)
    if(WIN32)
        target_compile_definitions(ac_psyq PRIVATE
            EnterCriticalSection=Psyq_EnterCriticalSection
            ExitCriticalSection=Psyq_ExitCriticalSection
        )
        target_compile_definitions(ac1 PRIVATE
            EnterCriticalSection=Psyq_EnterCriticalSection
            ExitCriticalSection=Psyq_ExitCriticalSection
        )
    endif()
    target_link_options(ac1 PRIVATE ${AC_LOW_LINK_FLAGS})
else()
    target_link_options(ac1 PRIVATE ${AC_LOW_LINK_FLAGS} -Wl,-T,${AC1_RAM_SYMS_OUT})
endif()

if(NOT ANDROID)
# Headless GTE model + AC1 macro test suite.
add_executable(gte_test tests/gte_test.c)
target_compile_options(gte_test PRIVATE ${AC_ARCH_FLAGS})
target_link_libraries(gte_test PRIVATE ac_gte ${AC_MATH_LIB})
target_link_options(gte_test PRIVATE ${AC_LOW_LINK_FLAGS})

# Headless extracted-disc storage test suite.
add_executable(disc_fs_test tests/disc_fs_test.c)
target_compile_options(disc_fs_test PRIVATE ${AC_ARCH_FLAGS})
target_link_libraries(disc_fs_test PRIVATE ac_disc_fs)
target_link_options(disc_fs_test PRIVATE ${AC_LOW_LINK_FLAGS})

# Headless timing & frame pacer test suite.
add_executable(pacer_test tests/pacer_test.c host/pacer.c)
target_compile_options(pacer_test PRIVATE ${AC_ARCH_FLAGS})
target_include_directories(pacer_test PRIVATE ${AC_INCLUDES})
target_link_libraries(pacer_test PRIVATE ${AC_MATH_LIB})
target_link_options(pacer_test PRIVATE ${AC_LOW_LINK_FLAGS})

# Headless audio volume scaling and live SEQ voice update test suite.
add_executable(audio_vol_test tests/audio_vol_test.c host/music.c host/audio.c)
target_compile_options(audio_vol_test PRIVATE ${AC_ARCH_FLAGS})
target_include_directories(audio_vol_test PRIVATE ${AC_INCLUDES} ${CMAKE_SOURCE_DIR}/psyq)
target_link_libraries(audio_vol_test PRIVATE ac_psyq ac_backend ac_disc_fs ac_gte ${AC_SDL3_TARGET} ${AC_MATH_LIB})
target_link_options(audio_vol_test PRIVATE ${AC_LOW_LINK_FLAGS})

# Headless emblem tool test suites: each tool alone, on synthetic pictures (docs/EMBLEM_TOOLS.md).
foreach(EMBLEM_TOOL convert disc history mirror png)
    if(AC_PIE AND EMBLEM_TOOL STREQUAL "mirror")
        add_executable(emblem_${EMBLEM_TOOL}_test tests/emblem_${EMBLEM_TOOL}_test.c host/emblem/emblem_${EMBLEM_TOOL}.c psyq/ps1mem.c psyq/ps1mem_arena.c psyq/ac_fn_tbl.c)
    else()
        add_executable(emblem_${EMBLEM_TOOL}_test tests/emblem_${EMBLEM_TOOL}_test.c host/emblem/emblem_${EMBLEM_TOOL}.c)
    endif()
    target_compile_options(emblem_${EMBLEM_TOOL}_test PRIVATE ${AC_ARCH_FLAGS})
    target_include_directories(emblem_${EMBLEM_TOOL}_test PRIVATE ${AC_INCLUDES} ${CMAKE_SOURCE_DIR}/psyq)
    target_link_libraries(emblem_${EMBLEM_TOOL}_test PRIVATE ${AC_MATH_LIB})
    target_link_options(emblem_${EMBLEM_TOOL}_test PRIVATE ${AC_LOW_LINK_FLAGS})
endforeach()

# Headless playthrough-paged multislot save and migration test suite.
add_executable(save_test tests/save_test.c host/save.c host/card.c host/achievements.c)
target_compile_options(save_test PRIVATE ${AC_ARCH_FLAGS})
target_include_directories(save_test PRIVATE ${AC_INCLUDES})
target_link_libraries(save_test PRIVATE ${AC_SDL3_TARGET} ${AC_MATH_LIB})
target_link_options(save_test PRIVATE ${AC_LOW_LINK_FLAGS})

# Headless rollback state machine test suite.
add_executable(rollback_test tests/rollback_test.c host/rollback.c)
target_compile_options(rollback_test PRIVATE ${AC_ARCH_FLAGS})
target_include_directories(rollback_test PRIVATE ${AC_INCLUDES})
target_link_libraries(rollback_test PRIVATE ${AC_SDL3_TARGET} ${AC_MATH_LIB})
if(WIN32)
    target_link_libraries(rollback_test PRIVATE ws2_32)
endif()
target_link_options(rollback_test PRIVATE ${AC_LOW_LINK_FLAGS})

# Headless analog stick rescaling and octant boundary test suite.
add_executable(input_test tests/input_test.c host/input.c)
target_compile_options(input_test PRIVATE ${AC_ARCH_FLAGS})
target_include_directories(input_test PRIVATE ${AC_INCLUDES})
target_link_libraries(input_test PRIVATE ${AC_SDL3_TARGET} ${AC_MATH_LIB})
target_link_options(input_test PRIVATE ${AC_LOW_LINK_FLAGS})

# Headless CD seek/read pacing test suite.
add_executable(cd_speed_test tests/cd_speed_test.c psyq/libcd.c psyq/libapi.c psyq/psyq_log.c backend/xadec.c)
target_compile_options(cd_speed_test PRIVATE ${AC_ARCH_FLAGS} -funsigned-char)
target_include_directories(cd_speed_test PRIVATE ${AC_INCLUDES} ${CMAKE_SOURCE_DIR}/psyq)
target_link_libraries(cd_speed_test PRIVATE ${AC_MATH_LIB})
target_link_options(cd_speed_test PRIVATE ${AC_LOW_LINK_FLAGS})

# Headless locale registry and strings.ini test suite.
if(AC_PIE)
    add_executable(locale_test tests/locale_test.c host/locale.c psyq/ps1mem.c psyq/ps1mem_arena.c psyq/ac_fn_tbl.c)
else()
    add_executable(locale_test tests/locale_test.c host/locale.c)
endif()
target_compile_options(locale_test PRIVATE ${AC_ARCH_FLAGS})
target_include_directories(locale_test PRIVATE ${AC_INCLUDES} ${CMAKE_SOURCE_DIR}/psyq)
target_link_libraries(locale_test PRIVATE ${AC_MATH_LIB})
target_link_options(locale_test PRIVATE ${AC_LOW_LINK_FLAGS})

# Headless config preset test suite.
add_executable(config_preset_test tests/config_preset_test.c host/config.c)
target_compile_options(config_preset_test PRIVATE ${AC_ARCH_FLAGS})
target_include_directories(config_preset_test PRIVATE ${AC_INCLUDES})
target_link_libraries(config_preset_test PRIVATE ${AC_SDL3_TARGET} ${AC_MATH_LIB})
target_link_options(config_preset_test PRIVATE ${AC_LOW_LINK_FLAGS})

# Headless VRAM texture cache, hashing, and HD pack test suite.
add_executable(tex_cache_test tests/tex_cache_test.c backend/psxgpu_tex.c)
target_compile_options(tex_cache_test PRIVATE ${AC_ARCH_FLAGS})
target_include_directories(tex_cache_test PRIVATE ${AC_INCLUDES})
target_link_libraries(tex_cache_test PRIVATE ${AC_SDL3_TARGET} ${AC_MATH_LIB})
target_link_options(tex_cache_test PRIVATE ${AC_LOW_LINK_FLAGS})

# Headless dynamic 16 MB-aligned arena and base-plus-offset pointer test suite.
add_executable(arena_pie_test tests/arena_pie_test.c psyq/ps1mem.c psyq/ps1mem_arena.c psyq/ac_fn_tbl.c)
target_compile_options(arena_pie_test PRIVATE ${AC_ARCH_FLAGS} -funsigned-char)
target_include_directories(arena_pie_test PRIVATE ${AC_INCLUDES} ${CMAKE_SOURCE_DIR}/psyq)
target_link_libraries(arena_pie_test PRIVATE ${AC_MATH_LIB})
target_link_options(arena_pie_test PRIVATE ${AC_LOW_LINK_FLAGS})

# Headless 32-bit function handle table test suite.
if(AC_PIE)
    add_executable(fn_tbl_test tests/fn_tbl_test.c psyq/ac_fn_tbl.c psyq/ps1mem.c psyq/ps1mem_arena.c)
else()
    add_executable(fn_tbl_test tests/fn_tbl_test.c psyq/ac_fn_tbl.c)
endif()
target_compile_options(fn_tbl_test PRIVATE ${AC_ARCH_FLAGS} -funsigned-char)
target_include_directories(fn_tbl_test PRIVATE ${AC_INCLUDES} ${CMAKE_SOURCE_DIR}/psyq)
target_link_libraries(fn_tbl_test PRIVATE ${AC_MATH_LIB})
target_link_options(fn_tbl_test PRIVATE ${AC_LOW_LINK_FLAGS})

# Headless game-agnostic JSON mod loader test suite.
if(AC_PIE)
    add_executable(mod_test tests/mod_test.c host/mod.c third_party/cjson/cJSON.c host/locale.c backend/psxgpu_tex.c games/ac1/src/main/ac1_mods.c games/ac1/src/main/ac1_missions.c psyq/ps1mem.c psyq/ps1mem_arena.c psyq/ac_fn_tbl.c)
else()
    add_executable(mod_test tests/mod_test.c host/mod.c third_party/cjson/cJSON.c host/locale.c backend/psxgpu_tex.c games/ac1/src/main/ac1_mods.c games/ac1/src/main/ac1_missions.c)
endif()
target_compile_options(mod_test PRIVATE ${AC_ARCH_FLAGS})
target_include_directories(mod_test PRIVATE ${AC_INCLUDES} ${CMAKE_SOURCE_DIR}/psyq ${CMAKE_SOURCE_DIR}/games/ac1/include)
target_link_libraries(mod_test PRIVATE ac_disc_fs ${AC_SDL3_TARGET} ${AC_MATH_LIB})
target_link_options(mod_test PRIVATE ${AC_LOW_LINK_FLAGS})

# Headless multi-touch controls and Android Back overlay test suite.
add_executable(touch_controls_test tests/touch_controls_test.c host/touch_controls.c host/overlay.c host/config.c)
target_compile_options(touch_controls_test PRIVATE ${AC_ARCH_FLAGS})
target_include_directories(touch_controls_test PRIVATE ${AC_INCLUDES})
target_link_libraries(touch_controls_test PRIVATE ${AC_SDL3_TARGET} ${AC_MATH_LIB})
target_link_options(touch_controls_test PRIVATE ${AC_LOW_LINK_FLAGS})
endif()
