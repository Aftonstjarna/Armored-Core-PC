cmake_minimum_required(VERSION 3.20)
project(armored_core_pc LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

# Low-window 64-bit build matching DW2-PC's memory model so 24-bit GPU OT links
# and 32-bit game pointers stay in one 16 MB window below 2 GB.
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "armored-core-pc Milestone 1A currently targets 64-bit hosts")
endif()

set(AC_ARCH_FLAGS -m64 -fno-pie -fno-strict-aliasing -fwrapv -fno-common -Wall)
set(AC_INCLUDES ${CMAKE_SOURCE_DIR})

# SDL3 (supports either shared or static packaged SDL3Config.cmake).
find_package(SDL3 3.2 REQUIRED CONFIG)
if(TARGET SDL3::SDL3-shared)
    set(AC_SDL3_TARGET SDL3::SDL3-shared)
elseif(TARGET SDL3::SDL3-static)
    set(AC_SDL3_TARGET SDL3::SDL3-static)
else()
    set(AC_SDL3_TARGET SDL3::SDL3)
endif()

# Core GTE + libgte + PS1 memory arena (zero copyrighted binary tables).
add_library(ac_gte STATIC
    psyq/gte.c
    psyq/libgte.c
    psyq/ps1mem.c
    psyq/psyq_log.c
)
target_compile_options(ac_gte PRIVATE ${AC_ARCH_FLAGS} -funsigned-char)
target_include_directories(ac_gte PUBLIC ${AC_INCLUDES} ${CMAKE_SOURCE_DIR}/psyq)
target_link_libraries(ac_gte PUBLIC m)

# Emulated PS1 GPU/HD/Vulkan/PGXP/SPU/XA/MDEC backend (from DW2-PC, CC0 1.0).
add_library(ac_backend STATIC
    backend/mdec.c
    backend/pgxp.c
    backend/psxgpu.c
    backend/psxgpu_hd.c
    backend/psxgpu_hw.c
    backend/psxspu.c
    backend/sharpen.c
    backend/xadec.c
)
target_compile_options(ac_backend PRIVATE ${AC_ARCH_FLAGS} -funsigned-char)
target_include_directories(ac_backend PUBLIC ${AC_INCLUDES})
target_link_libraries(ac_backend PUBLIC ${AC_SDL3_TARGET} ac_gte m)

# Extracted-disc filesystem backend implementing psyq/libcd.c's Host_Pak* interface.
add_library(ac_disc_fs STATIC
    host/disc_fs.c
)
target_compile_options(ac_disc_fs PRIVATE ${AC_ARCH_FLAGS})
target_include_directories(ac_disc_fs PUBLIC ${AC_INCLUDES})

# Headless GTE model + AC1 macro test suite.
add_executable(gte_test tests/gte_test.c)
target_compile_options(gte_test PRIVATE ${AC_ARCH_FLAGS})
target_link_libraries(gte_test PRIVATE ac_gte m)
if(CMAKE_C_COMPILER_ID MATCHES "Clang")
    target_link_options(gte_test PRIVATE -m64 -no-pie -Wl,--image-base=0x01000000)
else()
    target_link_options(gte_test PRIVATE -m64 -no-pie -Wl,-Ttext-segment=0x01000000)
endif()

# Headless extracted-disc storage test suite.
add_executable(disc_fs_test tests/disc_fs_test.c)
target_compile_options(disc_fs_test PRIVATE ${AC_ARCH_FLAGS})
target_link_libraries(disc_fs_test PRIVATE ac_disc_fs)
if(CMAKE_C_COMPILER_ID MATCHES "Clang")
    target_link_options(disc_fs_test PRIVATE -m64 -no-pie -Wl,--image-base=0x01000000)
else()
    target_link_options(disc_fs_test PRIVATE -m64 -no-pie -Wl,-Ttext-segment=0x01000000)
endif()
