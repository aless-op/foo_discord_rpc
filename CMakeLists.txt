cmake_minimum_required(VERSION 3.20)

project(foo_discord_rpc LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(FOOBAR_SDK_PATH "${CMAKE_SOURCE_DIR}/external/foobar2000_sdk" CACHE PATH "Path to foobar2000 SDK")
set(WTL_PATH "${CMAKE_SOURCE_DIR}/external/WTL" CACHE PATH "Path to WTL")
set(DISCORD_SDK_PATH "${CMAKE_SOURCE_DIR}/external/discord_social_sdk" CACHE PATH "Path to Discord Social SDK")

if(NOT FOOBAR_SDK_PATH)
    message(FATAL_ERROR "Set FOOBAR_SDK_PATH when configuring CMake")
endif()

add_library(foo_discord_rpc SHARED
    src/main.cpp
    src/initquit.cpp
    src/playback.cpp
    src/discord.cpp
    src/cover.cpp
    src/image_hash.cpp
)

target_include_directories(foo_discord_rpc PRIVATE
    "${FOOBAR_SDK_PATH}"
    "${FOOBAR_SDK_PATH}/foobar2000"
    "${WTL_PATH}/Include"
    "${DISCORD_SDK_PATH}/include"
    "${CMAKE_SOURCE_DIR}/include"
    "${CMAKE_SOURCE_DIR}/external/nlohmann_json"
    "${CMAKE_SOURCE_DIR}/external/stb"
)

target_link_libraries(foo_discord_rpc PRIVATE
    "${FOOBAR_SDK_PATH}/pfc/x64/Release/pfc.lib"
    "${FOOBAR_SDK_PATH}/foobar2000/SDK/x64/Release/foobar2000_SDK.lib"
    "${FOOBAR_SDK_PATH}/foobar2000/foobar2000_component_client/x64/Release/foobar2000_component_client.lib"
    "${FOOBAR_SDK_PATH}/foobar2000/shared/shared-x64.lib"
    "${DISCORD_SDK_PATH}/lib/release/discord_partner_sdk.lib"
)

target_compile_definitions(foo_discord_rpc PRIVATE
    UNICODE
    _UNICODE
)