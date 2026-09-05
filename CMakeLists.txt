cmake_minimum_required(VERSION 3.15)

# toolchain file
if (NOT CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE "$ENV{VCPKG_ROOT}/scripts/buildsystems/vcpkg.cmake")
endif()

# target triplet
set(VCPKG_TARGET_TRIPLET "x64-windows-static")
list(APPEND CMAKE_PREFIX_PATH "$ENV{VCPKG_ROOT}/installed/${VCPKG_TARGET_TRIPLET}")


project(CFHelper)

# build type
set(BUILD_SHARED_LIBS OFF)

if (NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
    message(WARNING "Please set CMAKE_BUILD_TYPE to Release, RelWithDebInfo, MinSizeRel or Debug.")
else()
    message(STATUS "CMAKE_BUILD_TYPE: ${CMAKE_BUILD_TYPE}.")
endif()

# export compile commands
set(CMAKE_EXPORT_COMPILE_COMMANDS OFF)

# compile options
add_compile_options("/utf-8")

# macros
add_compile_definitions(WIN32_LEAN_AND_MEAN NOMINMAX)

# runtime library
if (NOT BUILD_SHARED_LIBS)
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreadedDebug")
    else()
        set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} /NODEFAULTLIB:LIBCMTD")
        set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")
    endif()
endif()

# functions
include(functions.cmake)

# public includes
include_directories(includes)

# custom
add_subdirectory(thirdparty)
add_subdirectory(custom/utils)

# executables
add_subdirectory(experiment)
add_subdirectory(src/adventure_assistant)
add_subdirectory(src/step_recorder)
add_subdirectory(src/super_mouse_connector)
add_subdirectory(src/trade_helper)
add_subdirectory(src/virtual_input_test)

link_libraries(Advapi32)
