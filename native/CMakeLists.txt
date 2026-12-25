cmake_minimum_required(VERSION 3.22.1)
project(ZombieEditionGameCode LANGUAGES C CXX)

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

# hgrunt.cpp keeps CHGrunt's class declaration private to that translation
# unit. Inject the two thin derived entity wrappers after the class definition
# so the original AI implementation remains shared rather than copied.
set(HLSDK_GRUNT_CPP "${hlsdk_portable_SOURCE_DIR}/dlls/hgrunt.cpp")
file(READ "${HLSDK_GRUNT_CPP}" HLSDK_GRUNT_CONTENT)
if(NOT HLSDK_GRUNT_CONTENT MATCHES "ZOMBIE_EDITION_GRUNT_HOOKS")
    set(HLSDK_GRUNT_ANCHOR "LINK_ENTITY_TO_CLASS( monster_human_grunt, CHGrunt )")
    set(HLSDK_GRUNT_HOOKS [=[
/* ZOMBIE_EDITION_GRUNT_HOOKS */
#include "zombie_conversion.h"
class CZombieGrunt1 : public CHGrunt
{
public:
    void Killed(entvars_t *attacker, int gib) override
    {
        pev->takedamage = DAMAGE_NO;
        ZombiePort_ConvertGrunt1(ENT(pev));
    }
};
class CZombieGrunt2 : public CHGrunt
{
public:
    void Killed(entvars_t *attacker, int gib) override
    {
        pev->takedamage = DAMAGE_NO;
        ZombiePort_ConvertGrunt2(ENT(pev));
    }
};
LINK_ENTITY_TO_CLASS(monster_zombie_grunt1, CZombieGrunt1)
LINK_ENTITY_TO_CLASS(monster_zombie_grunt2, CZombieGrunt2)
]=])
    string(FIND "${HLSDK_GRUNT_CONTENT}" "${HLSDK_GRUNT_ANCHOR}" HLSDK_GRUNT_ANCHOR_POS)
    if(HLSDK_GRUNT_ANCHOR_POS EQUAL -1)
        message(FATAL_ERROR "Could not find CHGrunt registration anchor in upstream hgrunt.cpp")
    endif()
    string(REPLACE "${HLSDK_GRUNT_ANCHOR}" "${HLSDK_GRUNT_HOOKS}\n${HLSDK_GRUNT_ANCHOR}"
        HLSDK_GRUNT_PATCHED "${HLSDK_GRUNT_CONTENT}")
    file(WRITE "${HLSDK_GRUNT_CPP}" "${HLSDK_GRUNT_PATCHED}")
endif()

target_sources(server PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/server/zombie_conversion.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/server/zombie_human_npcs.cpp"
)
target_include_directories(server PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/server"
)

set_target_properties(server PROPERTIES OUTPUT_NAME hl PREFIX "lib")
set_target_properties(client PROPERTIES OUTPUT_NAME client PREFIX "lib")
