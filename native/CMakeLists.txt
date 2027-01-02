cmake_minimum_required(VERSION 3.22.1)
project(ZombieEditionNative LANGUAGES C CXX)

include(FetchContent)

set(BUILD_SERVER ON CACHE BOOL "" FORCE)
set(BUILD_CLIENT ON CACHE BOOL "" FORCE)
set(MOBILE_HACKS ON CACHE BOOL "" FORCE)
set(64BIT ON CACHE BOOL "" FORCE)
set(GAMEDIR "zombie" CACHE STRING "Zombie Edition game directory" FORCE)
set(SERVER_INSTALL_DIR "dlls" CACHE STRING "Server library install directory" FORCE)
set(CLIENT_INSTALL_DIR "cl_dlls" CACHE STRING "Client library install directory" FORCE)

FetchContent_Declare(hlsdk_portable
    GIT_REPOSITORY https://github.com/FWGS/hlsdk-portable.git
    GIT_TAG mobile_hacks
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(hlsdk_portable)

if(NOT TARGET server OR NOT TARGET client)
    message(FATAL_ERROR "FWGS portable HLSDK did not provide both server and client targets")
endif()

# The portable SDK's default game description leaks through Xash3D's
# "DLL loaded game" diagnostic before game rules are installed. Patch only
# these two exact SDK fallback strings in this isolated fetched source tree.
# Fail closed if upstream changes the expected source, rather than silently
# producing a Half-Life-labelled Zombie Edition library.
function(zombie_replace_sdk_text relative_path old_text new_text)
    set(source_file "${hlsdk_portable_SOURCE_DIR}/${relative_path}")
    if(NOT EXISTS "${source_file}")
        message(FATAL_ERROR "Expected HLSDK source not found: ${relative_path}")
    endif()
    file(READ "${source_file}" source_text)
    string(FIND "${source_text}" "${old_text}" match_index)
    if(match_index EQUAL -1)
        message(FATAL_ERROR "Could not locate expected game-description text in ${relative_path}")
    endif()
    string(REPLACE "${old_text}" "${new_text}" source_text "${source_text}")
    file(WRITE "${source_file}" "${source_text}")
endfunction()

zombie_replace_sdk_text(
    "dlls/client.cpp"
    "return \"Half-Life\";"
    "return \"Half-Life: Zombie Edition\";"
)
zombie_replace_sdk_text(
    "dlls/gamerules.h"
    "virtual const char *GetGameDescription( void ) { return \"Half-Life\"; }"
    "virtual const char *GetGameDescription( void ) { return \"Half-Life: Zombie Edition\"; }"
)

# Restore the original map-driven headcrab spawn flag and player item rules.
zombie_replace_sdk_text(
    "dlls/gamerules.cpp"
    "#include\t\"game.h\""
    "#include\t\"game.h\"\n#include \"zombie_player.h\""
)
zombie_replace_sdk_text(
    "dlls/gamerules.cpp"
    "pPlayer->pev->origin = VARS( pentSpawnSpot )->origin + Vector( 0, 0, 1 );"
    "pPlayer->pev->spawnflags = VARS( pentSpawnSpot )->spawnflags;\n\tpPlayer->pev->origin = VARS( pentSpawnSpot )->origin + Vector( 0, 0, 1 );"
)
zombie_replace_sdk_text(
    "dlls/gamerules.cpp"
    "BOOL CGameRules::CanHavePlayerItem( CBasePlayer *pPlayer, CBasePlayerItem *pWeapon )\n{"
    "BOOL CGameRules::CanHavePlayerItem( CBasePlayer *pPlayer, CBasePlayerItem *pWeapon )\n{\n\tif( !ZombieEditionCanHavePlayerItem( pPlayer, pWeapon ) )\n\t\treturn FALSE;"
)
zombie_replace_sdk_text(
    "dlls/singleplay_gamerules.cpp"
    "#include\t\"items.h\""
    "#include\t\"items.h\"\n#include \"zombie_player.h\""
)
zombie_replace_sdk_text(
    "dlls/singleplay_gamerules.cpp"
    "void CHalfLifeRules::PlayerSpawn( CBasePlayer *pPlayer )\n{"
    "void CHalfLifeRules::PlayerSpawn( CBasePlayer *pPlayer )\n{\n\tZombieEditionPlayerSpawn( pPlayer );"
)
zombie_replace_sdk_text(
    "dlls/singleplay_gamerules.cpp"
    "void CHalfLifeRules::PlayerThink( CBasePlayer *pPlayer )\n{\n}"
    "void CHalfLifeRules::PlayerThink( CBasePlayer *pPlayer )\n{\n\tZombieEditionPlayerThink( pPlayer );\n}"
)

# Multiplayer uses a separate rules class. Keep its player extension hooks
# separate from single-player and gate headcrab-only behavior in the player code.
zombie_replace_sdk_text(
    "dlls/multiplay_gamerules.cpp"
    "#include\t\"game.h\""
    "#include\t\"game.h\"\n#include \"zombie_player.h\""
)
zombie_replace_sdk_text(
    "dlls/multiplay_gamerules.cpp"
    "void CHalfLifeMultiplay::PlayerSpawn( CBasePlayer *pPlayer )\n{"
    "void CHalfLifeMultiplay::PlayerSpawn( CBasePlayer *pPlayer )\n{\n\tZombieEditionPlayerSpawn( pPlayer );"
)
zombie_replace_sdk_text(
    "dlls/multiplay_gamerules.cpp"
    "void CHalfLifeMultiplay::PlayerThink( CBasePlayer *pPlayer )\n{"
    "void CHalfLifeMultiplay::PlayerThink( CBasePlayer *pPlayer )\n{\n\tZombieEditionPlayerThink( pPlayer );"
)
zombie_replace_sdk_text(
    "dlls/multiplay_gamerules.cpp"
    "pPlayer->pev->origin = VARS( pentSpawnSpot )->origin + Vector( 0, 0, 1 );"
    "pPlayer->pev->spawnflags = VARS( pentSpawnSpot )->spawnflags;\n\tpPlayer->pev->origin = VARS( pentSpawnSpot )->origin + Vector( 0, 0, 1 );"
)

# Restore the original experience notification in the Android client HUD.
zombie_replace_sdk_text(
    "cl_dll/hud.cpp"
    "#include \"demo_api.h\""
    "#include \"demo_api.h\"\n#include \"zombie_hud.h\""
)
zombie_replace_sdk_text(
    "cl_dll/hud.cpp"
    "\tm_Menu.Init();"
    "\tm_Menu.Init();\n\tZombieHudInit();"
)

# Register the extended player class so its recovered Zombie Edition state is
# included in save/restore rather than being kept in transient globals.
zombie_replace_sdk_text(
    "dlls/player.cpp"
    "#include \"player.h\""
    "#include \"player.h\"\n#include \"zombie_player.h\""
)
zombie_replace_sdk_text(
    "dlls/player.cpp"
    "LINK_ENTITY_TO_CLASS( player, CBasePlayer )"
    "// player is registered by native/server/zombie_player.cpp"
)
zombie_replace_sdk_text(
    "dlls/player.cpp"
    "gmsgStatusValue = REG_USER_MSG( \"StatusValue\", 3 );"
    "gmsgStatusValue = REG_USER_MSG( \"StatusValue\", 3 );\n\tgmsgZombieExp = REG_USER_MSG( \"Exp\", -1 );"
)

# These are recovered Zombie Edition server entities, compiled into the
# ARM64 server DLL rather than merely shipped as data files.
target_sources(server PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/server/zombie_human_npcs.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/server/fast_zombie.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/server/zombie_player.cpp"
    # Headcrab player hooks are patched into the portable single-player rules.
)
target_include_directories(server PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/server"
)

target_sources(client PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/client/zombie_hud.cpp"
)
target_include_directories(client PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/client"
)

# Keep the Android ABI/library names stable for the launcher's nativeLibraryDir.
set_target_properties(server PROPERTIES OUTPUT_NAME hl_android_arm64 PREFIX "lib")
set_target_properties(client PROPERTIES OUTPUT_NAME client_android_arm64 PREFIX "lib")
