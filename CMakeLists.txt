cmake_minimum_required(VERSION 3.25)

set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Oldest supported macOS version")
set(CMAKE_OSX_ARCHITECTURES "arm64" CACHE STRING "Mac processor types")

project(MusicGeneratorBridge VERSION 0.1.0 LANGUAGES C CXX)

if(APPLE)
    enable_language(OBJC OBJCXX)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

include(CTest)
include(cmake/Dependencies.cmake)

configure_file(src/version.h.in generated/version.h @ONLY)

add_subdirectory(src)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
