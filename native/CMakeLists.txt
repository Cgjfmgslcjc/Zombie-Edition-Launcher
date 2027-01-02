cmake_minimum_required(VERSION 3.22.1)
project(ZombieEditionNative LANGUAGES C CXX)

include(FetchContent)

set(BUILD_SERVER ON CACHE BOOL "" FORCE)
set(BUILD_CLIENT ON CACHE BOOL "" FORCE)
set(MOBILE_HACKS ON CACHE BOOL "" FORCE)
set(64BIT ON CACHE BOOL "" FORCE)
set(GAMEDIR "." CACHE STRING "" FORCE)
set(SERVER_INSTALL_DIR "." CACHE STRING "" FORCE)
set(CLIENT_INSTALL_DIR "." CACHE STRING "" FORCE)

FetchContent_Declare(hlsdk_portable
    GIT_REPOSITORY https://github.com/FWGS/hlsdk-portable.git
    GIT_TAG mobile_hacks
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(hlsdk_portable)

if(NOT TARGET server OR NOT TARGET client)
    message(FATAL_ERROR "FWGS portable HLSDK did not provide both server and client targets")
endif()

target_sources(server PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/server/zombie_human_npcs.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/server/fast_zombie.cpp"
)
target_include_directories(server PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/server"
)

# Keep the Android ABI/library names stable for the launcher's nativeLibraryDir.
set_target_properties(server PROPERTIES OUTPUT_NAME hl_android_arm64 PREFIX "lib")
set_target_properties(client PROPERTIES OUTPUT_NAME client_android_arm64 PREFIX "lib")
