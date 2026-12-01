cmake_minimum_required(VERSION 3.22)
project(driver_windows C CXX)
if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "Configure with a Windows x64 toolchain")
endif()
get_filename_component(D1_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
# Keep local account and installation paths out of diagnostics and debug records.
get_filename_component(D1_SOURCE_PARENT "${D1_ROOT}/.." ABSOLUTE)
get_filename_component(D1_COMPILER_BIN "${CMAKE_C_COMPILER}" DIRECTORY)
get_filename_component(D1_COMPILER_ROOT "${D1_COMPILER_BIN}/.." ABSOLUTE)
add_compile_options("-ffile-prefix-map=${D1_SOURCE_PARENT}=driver-source"
    "-ffile-prefix-map=${D1_COMPILER_ROOT}=toolchain")
add_compile_definitions(D1_WINDOWS)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_EXTENSIONS ON)

add_library(d1_address_runtime STATIC "${D1_ROOT}/port/android/d1_address.c" "${D1_ROOT}/port/android/d1_runtime.c" "${D1_ROOT}/port/android/d1_gpu.c")
target_include_directories(d1_address_runtime PUBLIC "${D1_ROOT}/include" "${CMAKE_CURRENT_SOURCE_DIR}" "${D1_ROOT}/port/android")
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
    "${CMAKE_CURRENT_SOURCE_DIR}" "${D1_ROOT}/port/android" "${D1_ROOT}/port/pc"
    "${D1_ROOT}/port/psycross/include" "${D1_ROOT}/port/psycross/include/psx")
target_compile_options(d1_game_objects PRIVATE
    -include "${D1_ROOT}/port/pc/pc_compat.h"
    -funsigned-char -fno-strict-aliasing -fwrapv -fgnu89-inline
    -Wno-everything -Werror=int-conversion -Werror=pointer-to-int-cast
    -Werror=int-to-pointer-cast -ferror-limit=0)

add_executable(d1_port_tests "${D1_ROOT}/port/android/test_address.c" "${D1_ROOT}/src/clearmem.c")
target_link_libraries(d1_port_tests PRIVATE d1_address_runtime)
target_compile_options(d1_port_tests PRIVATE -Wall -Wextra -Werror -Wno-deprecated-non-prototype -UNDEBUG)


enable_testing()
add_test(NAME address_layout COMMAND d1_port_tests)

add_executable(d1_rle_tests "${D1_ROOT}/port/android/test_rle.c" "${D1_ROOT}/port/pc/asm_rle.c")
target_include_directories(d1_rle_tests PRIVATE "${D1_ROOT}/port/pc")
target_link_libraries(d1_rle_tests PRIVATE d1_address_runtime)
target_compile_options(d1_rle_tests PRIVATE -UNDEBUG)
add_test(NAME rle_decode COMMAND d1_rle_tests)
add_executable(d1_mcard_tests test_mcard.c win_host.c "${D1_ROOT}/port/pc/pc_mcard.c")
target_link_libraries(d1_mcard_tests PRIVATE d1_address_runtime)
target_compile_options(d1_mcard_tests PRIVATE -UNDEBUG)
add_test(NAME windows_save COMMAND d1_mcard_tests "${CMAKE_CURRENT_BINARY_DIR}/test-save.mcd")


add_library(d1_boot_objects OBJECT d1_main.c win_host.c d1_keyboard.c d1_controls.c)
target_include_directories(d1_boot_objects PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}" "${D1_ROOT}/include" "${D1_ROOT}/src" "${D1_ROOT}/port/pc" "${D1_ROOT}/port/android" "${D1_ROOT}/port/psycross/include" "${D1_ROOT}/port/psycross/include/psx")
target_compile_definitions(d1_boot_objects PRIVATE D1_ADDRESS32 USE_EXTENDED_PRIM_POINTERS=0 USE_PGXP=0)
set_source_files_properties(d1_main.c PROPERTIES COMPILE_OPTIONS "-include;${D1_ROOT}/port/pc/pc_compat.h;-Wno-everything")

set(D1_DEPS "" CACHE PATH "Directory containing SDL and openal-soft sources")
target_include_directories(d1_boot_objects PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}" "${D1_DEPS}/SDL/include")
add_executable(d1_keyboard_tests test_keyboard.c d1_keyboard.c)
target_include_directories(d1_keyboard_tests PRIVATE "${D1_DEPS}/SDL/include")
target_compile_options(d1_keyboard_tests PRIVATE -UNDEBUG)
add_test(NAME windows_keyboard COMMAND d1_keyboard_tests)
option(D1_BUILD_PLATFORM "Build Windows graphics and audio" ON)
# fmt 11 uses the global C allocation declarations with libc++.
add_compile_options("$<$<COMPILE_LANGUAGE:CXX>:SHELL:-include stdlib.h>")
if(D1_BUILD_PLATFORM)
    set(SDL_SHARED ON CACHE BOOL "" FORCE)
    set(SDL_STATIC OFF CACHE BOOL "" FORCE)
    set(SDL_TEST OFF CACHE BOOL "" FORCE)
    set(SDL_TESTS OFF CACHE BOOL "" FORCE)
    add_subdirectory("${D1_DEPS}/SDL" "${CMAKE_CURRENT_BINARY_DIR}/deps/SDL" EXCLUDE_FROM_ALL)
    set(LIBTYPE STATIC CACHE STRING "" FORCE)
    set(ALSOFT_UTILS OFF CACHE BOOL "" FORCE)
    set(ALSOFT_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(ALSOFT_TESTS OFF CACHE BOOL "" FORCE)
    set(ALSOFT_INSTALL OFF CACHE BOOL "" FORCE)
    set(ALSOFT_BACKEND_PIPEWIRE OFF CACHE BOOL "" FORCE)
    set(ALSOFT_BACKEND_PULSEAUDIO OFF CACHE BOOL "" FORCE)
    add_subdirectory("${D1_DEPS}/openal-soft" "${CMAKE_CURRENT_BINARY_DIR}/deps/openal-soft" EXCLUDE_FROM_ALL)
    file(GLOB_RECURSE D1_PSYX_SOURCES "${D1_ROOT}/port/psycross/src/*.c" "${D1_ROOT}/port/psycross/src/*.cpp" "${D1_ROOT}/port/psycross/src/*.C")
    foreach(source IN LISTS D1_PSYX_SOURCES)
        if(source MATCHES "\\.C$")
            set_source_files_properties("${source}" PROPERTIES LANGUAGE CXX)
        endif()
    endforeach()
    add_library(d1_psycross STATIC ${D1_PSYX_SOURCES})
    target_include_directories(d1_psycross PUBLIC "${D1_ROOT}/port/psycross/include" "${D1_ROOT}/port/psycross/include/psx"
        "${D1_ROOT}/include" "${CMAKE_CURRENT_SOURCE_DIR}" "${D1_ROOT}/port/android" "${D1_DEPS}/openal-soft/include")
    target_compile_definitions(d1_psycross PRIVATE D1_ADDRESS32 USE_EXTENDED_PRIM_POINTERS=0 USE_PGXP=0)
    target_compile_options(d1_psycross PRIVATE "SHELL:-include \"${D1_ROOT}/port/android/d1_gpu.h\""
        -Wno-narrowing -Wno-c++11-narrowing)
    target_link_libraries(d1_psycross PUBLIC d1_address_runtime SDL2 OpenAL opengl32 winmm)
endif()

file(GLOB D1_PC_SOURCES "${D1_ROOT}/port/pc/*.c")
list(FILTER D1_PC_SOURCES EXCLUDE REGEX "pc_main\\.c$|pc_trace\\.c$")
add_library(d1_platform_objects OBJECT ${D1_PC_SOURCES})
target_include_directories(d1_platform_objects PRIVATE "${D1_ROOT}/include" "${D1_ROOT}/src" "${D1_ROOT}/port/pc" "${CMAKE_CURRENT_SOURCE_DIR}" "${D1_ROOT}/port/android" "${D1_ROOT}/port/psycross/include" "${D1_ROOT}/port/psycross/include/psx" "${D1_DEPS}/SDL/include")
target_compile_definitions(d1_platform_objects PRIVATE D1_ADDRESS32 USE_EXTENDED_PRIM_POINTERS=0 USE_PGXP=0)
target_compile_options(d1_platform_objects PRIVATE -include "${D1_ROOT}/port/pc/pc_compat.h" -fgnu89-inline -funsigned-char -fno-strict-aliasing -fwrapv -Wno-everything -ferror-limit=0)

set(D1_GNU_LD "" CACHE FILEPATH "GNU PE linker with symbol-script support")
if(D1_GNU_LD AND EXISTS "${CMAKE_CURRENT_BINARY_DIR}/d1_syms.ld")
    add_executable(driver $<TARGET_OBJECTS:d1_game_objects> $<TARGET_OBJECTS:d1_platform_objects> $<TARGET_OBJECTS:d1_boot_objects> "${CMAKE_CURRENT_BINARY_DIR}/d1_fixups.c" test_colour.c)
    set_source_files_properties(test_colour.c PROPERTIES COMPILE_OPTIONS -UNDEBUG)
    add_test(NAME colour_endpoints COMMAND driver --test-colours)
    target_include_directories(driver PRIVATE "${D1_ROOT}/include" "${D1_ROOT}/port/android")
    target_compile_definitions(driver PRIVATE D1_ADDRESS32)
    target_link_libraries(driver PRIVATE d1_psycross)
    target_link_options(driver PRIVATE "-fuse-ld=${D1_GNU_LD}" -Wl,--wrap=VSync -Wl,--stack,1048576 "-Wl,-T,${CMAKE_CURRENT_BINARY_DIR}/d1_syms.ld")
    set_target_properties(driver PROPERTIES LINK_DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/d1_syms.ld")
endif()

