cmake_minimum_required(VERSION 3.18)
project(firenow_patcher C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

option(FNP_FREESTANDING_AARCH64 "Build freestanding static AArch64 ELF (no libc)" OFF)

set(FNP_CORE_SRCS
    src/strutil.c
    src/patch_table.c
    src/proc_mem.c
    src/patch_engine.c
    src/combos.c
    src/cli.c
)

if(FNP_FREESTANDING_AARCH64)
    add_executable(fnp ${FNP_CORE_SRCS} src/sys_aarch64.c src/main.c)
    target_compile_definitions(fnp PRIVATE FNP_FREESTANDING)
    target_compile_options(fnp PRIVATE
        --target=aarch64-linux-gnu -O2 -ffreestanding -nostdlib
        -fno-stack-protector -fno-asynchronous-unwind-tables
        -Wall -Wextra -Werror)
    target_link_options(fnp PRIVATE
        --target=aarch64-linux-gnu -nostdlib -static -fuse-ld=lld -Wl,--build-id=none)
else()
    add_executable(fnp ${FNP_CORE_SRCS} src/sys_posix.c src/main.c)
    target_compile_options(fnp PRIVATE -O2 -Wall -Wextra -Werror)

    enable_testing()
    add_executable(test_patcher ${FNP_CORE_SRCS} src/sys_posix.c tests/test_patcher.c)
    target_compile_definitions(test_patcher PRIVATE FNP_NO_MAIN)
    target_compile_options(test_patcher PRIVATE -O2 -Wall -Wextra -Werror)
    target_include_directories(test_patcher PRIVATE src)
    add_test(NAME unit_tests COMMAND test_patcher)
endif()

target_include_directories(fnp PRIVATE src)
