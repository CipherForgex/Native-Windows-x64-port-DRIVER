cmake_minimum_required(VERSION 3.22)
project(driver1_android_port C CXX)
if(NOT ANDROID OR NOT ANDROID_ABI STREQUAL "arm64-v8a")
    message(FATAL_ERROR "Configure with the Android NDK toolchain and arm64-v8a")
endif()
get_filename_component(D1_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_EXTENSIONS ON)

add_library(d1_address_runtime STATIC d1_address.c d1_runtime.c d1_gpu.c)
target_include_directories(d1_address_runtime PUBLIC "${D1_ROOT}/include" "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_definitions(d1_address_runtime PUBLIC D1_ADDRESS32)
target_compile_options(d1_address_runtime PRIVATE -Wall -Wextra -Werror)

# Compilation gate for the actual game, including every overlay. This is not
# an APK: platform services and the new data/fixup linker are still required.
file(GLOB D1_GAME_SOURCES CONFIGURE_DEPENDS
    "${D1_ROOT}/src/*.c" "${D1_ROOT}/src/frontend/*.c"
    "${D1_ROOT}/src/mcard/*.c" "${D1_ROOT}/src/cred/*.c"
    "${D1_ROOT}/src/iview/*.c" "${D1_ROOT}/src/nfmv/*.c")
add_library(d1_game_objects OBJECT ${D1_GAME_SOURCES})
target_compile_definitions(d1_game_objects PRIVATE D1_ADDRESS32 USE_EXTENDED_PRIM_POINTERS=0 USE_PGXP=0)
target_include_directories(d1_game_objects PRIVATE "${D1_ROOT}/include" "${D1_ROOT}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}" "${D1_ROOT}/port/pc"
    "${D1_ROOT}/port/psycross/include" "${D1_ROOT}/port/psycross/include/psx")
target_compile_options(d1_game_objects PRIVATE
    -include "${D1_ROOT}/port/pc/pc_compat.h"
    -funsigned-char -fno-strict-aliasing -fwrapv -fgnu89-inline
    -Wno-everything -Werror=int-conversion -Werror=pointer-to-int-cast
    -Werror=int-to-pointer-cast -ferror-limit=0)

add_executable(d1_port_tests test_address.c "${D1_ROOT}/src/clearmem.c")
target_link_libraries(d1_port_tests PRIVATE d1_address_runtime)
target_compile_options(d1_port_tests PRIVATE -Wall -Wextra -Werror -Wno-deprecated-non-prototype -UNDEBUG)

option(D1_BUILD_PLATFORM "Build SDL2, OpenAL and the Android PsyCross backend" ON)
if(D1_BUILD_PLATFORM)
    set(SDL_SHARED ON CACHE BOOL "" FORCE)
    set(SDL_STATIC OFF CACHE BOOL "" FORCE)
    set(SDL_TEST OFF CACHE BOOL "" FORCE)
    set(SDL_TESTS OFF CACHE BOOL "" FORCE)
    add_subdirectory(deps/SDL EXCLUDE_FROM_ALL)
    set(LIBTYPE STATIC CACHE STRING "" FORCE)
    set(ALSOFT_UTILS OFF CACHE BOOL "" FORCE)
    set(ALSOFT_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(ALSOFT_TESTS OFF CACHE BOOL "" FORCE)
    set(ALSOFT_INSTALL OFF CACHE BOOL "" FORCE)
    set(ALSOFT_BACKEND_PIPEWIRE OFF CACHE BOOL "" FORCE)
    set(ALSOFT_BACKEND_PULSEAUDIO OFF CACHE BOOL "" FORCE)
    add_subdirectory(deps/openal-soft EXCLUDE_FROM_ALL)
    file(GLOB_RECURSE D1_PSYX_SOURCES "${D1_ROOT}/port/psycross/src/*.c" "${D1_ROOT}/port/psycross/src/*.cpp" "${D1_ROOT}/port/psycross/src/*.C")
    foreach(source IN LISTS D1_PSYX_SOURCES)
        if(source MATCHES "\\.C$")
            set_source_files_properties("${source}" PROPERTIES LANGUAGE CXX)
        endif()
    endforeach()
    add_library(d1_psycross STATIC ${D1_PSYX_SOURCES})
    target_include_directories(d1_psycross PUBLIC "${D1_ROOT}/port/psycross/include" "${D1_ROOT}/port/psycross/include/psx"
        "${D1_ROOT}/include" "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}/deps/openal-soft/include")
    target_compile_definitions(d1_psycross PRIVATE D1_ADDRESS32 USE_EXTENDED_PRIM_POINTERS=0 USE_PGXP=0)
    target_compile_options(d1_psycross PRIVATE -include "${CMAKE_CURRENT_SOURCE_DIR}/d1_gpu.h"
        -Wno-narrowing -Wno-c++11-narrowing)
    target_link_libraries(d1_psycross PUBLIC d1_address_runtime SDL2 OpenAL GLESv3 log android)
endif()

file(GLOB D1_PC_SOURCES "${D1_ROOT}/port/pc/*.c")
list(FILTER D1_PC_SOURCES EXCLUDE REGEX "pc_main\\.c$|pc_trace\\.c$")
add_library(d1_platform_objects OBJECT ${D1_PC_SOURCES})
target_include_directories(d1_platform_objects PRIVATE "${D1_ROOT}/include" "${D1_ROOT}/src" "${D1_ROOT}/port/pc" "${CMAKE_CURRENT_SOURCE_DIR}" "${D1_ROOT}/port/psycross/include" "${D1_ROOT}/port/psycross/include/psx" "${CMAKE_CURRENT_SOURCE_DIR}/deps/SDL/include")
target_compile_definitions(d1_platform_objects PRIVATE D1_ADDRESS32 USE_EXTENDED_PRIM_POINTERS=0 USE_PGXP=0)
target_compile_options(d1_platform_objects PRIVATE -include "${D1_ROOT}/port/pc/pc_compat.h" -fgnu89-inline -funsigned-char -fno-strict-aliasing -fwrapv -Wno-everything -ferror-limit=0)

add_library(d1_boot_objects OBJECT d1_main.c)
target_include_directories(d1_boot_objects PRIVATE "${D1_ROOT}/include" "${D1_ROOT}/src" "${D1_ROOT}/port/pc" "${CMAKE_CURRENT_SOURCE_DIR}" "${D1_ROOT}/port/psycross/include" "${D1_ROOT}/port/psycross/include/psx" "${CMAKE_CURRENT_SOURCE_DIR}/deps/SDL/include")
target_compile_definitions(d1_boot_objects PRIVATE D1_ADDRESS32 USE_EXTENDED_PRIM_POINTERS=0 USE_PGXP=0)
target_compile_options(d1_boot_objects PRIVATE -include "${D1_ROOT}/port/pc/pc_compat.h" -Wno-everything)

set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set_target_properties(d1_game_objects d1_platform_objects d1_boot_objects d1_address_runtime PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(D1_BUILD_PLATFORM)
set_target_properties(d1_psycross PROPERTIES POSITION_INDEPENDENT_CODE ON)
# The file is generated after compiling the object and platform targets.
set_source_files_properties("${CMAKE_CURRENT_BINARY_DIR}/d1_fixups.c" PROPERTIES GENERATED TRUE)
add_library(driver SHARED $<TARGET_OBJECTS:d1_game_objects> $<TARGET_OBJECTS:d1_platform_objects> $<TARGET_OBJECTS:d1_boot_objects> "${CMAKE_CURRENT_BINARY_DIR}/d1_fixups.c")
target_include_directories(driver PRIVATE "${D1_ROOT}/include" "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_definitions(driver PRIVATE D1_ADDRESS32)
target_link_libraries(driver PRIVATE d1_psycross dl m)
target_link_options(driver PRIVATE -Wl,--wrap=VSync -Wl,--no-undefined "-Wl,-T,${CMAKE_CURRENT_BINARY_DIR}/d1_syms.ld")
set_target_properties(driver PROPERTIES LINK_DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/d1_syms.ld")
endif()

# Exercise the real translated RLE wrapper with mapped ARM64 allocations.
add_executable(d1_rle_tests test_rle.c "${D1_ROOT}/port/pc/asm_rle.c")
target_include_directories(d1_rle_tests PRIVATE "${D1_ROOT}/port/pc")
target_link_libraries(d1_rle_tests PRIVATE d1_address_runtime)
target_compile_options(d1_rle_tests PRIVATE -Wall -Wextra -Werror -UNDEBUG)
