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

# The stock multiplayer spawn routine grants the HEV suit, crowbar and
# pistol. Route its player lifecycle through Zombie Edition and suppress the
# Half-Life equipment path in both single-player and multiplayer rules.
zombie_replace_sdk_text(
    "dlls/singleplay_gamerules.cpp"
    "#ifdef MOBILE_HACKS\n\tif( g_iModType == MOD_HEVSUIT\n\t    || g_iModType == MOD_SEWER_BETA )\n\t\tpPlayer->GiveNamedItem( \"item_suit\" );\n#endif // MOBILE_HACKS"
    "#ifdef MOBILE_HACKS\n\t// Zombie Edition does not grant the stock HEV suit.\n#endif // MOBILE_HACKS"
)
zombie_replace_sdk_text(
    "dlls/multiplay_gamerules.cpp"
    "#include\t\"items.h\""
    "#include\t\"items.h\"\n#include \"zombie_player.h\""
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
    "\tpPlayer->pev->weapons |= ( 1 << WEAPON_SUIT );"
    "\t// Zombie Edition intentionally disables the stock HEV suit."
)
zombie_replace_sdk_text(
    "dlls/items.cpp"
    "BOOL MyTouch( CBasePlayer *pPlayer )\n\t{\n\t\tif( pPlayer->pev->weapons & ( 1<<WEAPON_SUIT ) )\n\t\t\treturn FALSE;\n\n\t\tif( pev->spawnflags & SF_SUIT_SHORTLOGON )\n\t\t\tEMIT_SOUND_SUIT( pPlayer->edict(), \"!HEV_A0\" );\t\t// short version of suit logon,\n\t\telse\n\t\t\tEMIT_SOUND_SUIT( pPlayer->edict(), \"!HEV_AAx\" );\t// long version of suit logon\n\n\t\tpPlayer->pev->weapons |= ( 1 << WEAPON_SUIT );\n\t\treturn TRUE;\n\t}"
    "BOOL MyTouch( CBasePlayer *pPlayer )\n\t{\n\t\t// The stock HEV suit is disabled in Zombie Edition.\n\t\treturn FALSE;\n\t}"
)

# Restore the original headcrab HUD gauges using the bundled crab sprites.
# The original client uses the high crab-suit weapon bit to select these.
zombie_replace_sdk_text(
    "cl_dll/battery.cpp"
    "if( gHUD.m_iHideHUDDisplay & HIDEHUD_HEALTH )\n\t\treturn 1;\n\n\tint r, g, b, x, y, a;"
    "if( gHUD.m_iHideHUDDisplay & HIDEHUD_HEALTH )\n\t\treturn 1;\n\n\tconst bool crabSuit = ( gHUD.m_iWeaponBits & 0x40000000 ) != 0;\n\tconst char *emptySprite = crabSuit ? \"crabsuit_empty\" : \"suit_empty\";\n\tconst char *fullSprite = crabSuit ? \"crabsuit_full\" : \"suit_full\";\n\tconst int emptyIndex = gHUD.GetSpriteIndex( emptySprite );\n\tconst int fullIndex = gHUD.GetSpriteIndex( fullSprite );\n\tm_hSprite1 = gHUD.GetSprite( emptyIndex );\n\tm_hSprite2 = gHUD.GetSprite( fullIndex );\n\tm_prc1 = &gHUD.GetSpriteRect( emptyIndex );\n\tm_prc2 = &gHUD.GetSpriteRect( fullIndex );\n\tm_iHeight = m_prc2->bottom - m_prc1->top;\n\n\tint r, g, b, x, y, a;"
)
zombie_replace_sdk_text(
    "cl_dll/battery.cpp"
    "if( !( gHUD.m_iWeaponBits & ( 1 << ( WEAPON_SUIT ) ) ) )\n\t\treturn 1;"
    "if( !( gHUD.m_iWeaponBits & ( 1 << ( WEAPON_SUIT ) ) ) &&\n\t\t!( gHUD.m_iWeaponBits & 0x40000000 ) )\n\t\treturn 1;"
)
zombie_replace_sdk_text(
    "cl_dll/flashlight.cpp"
    "if( gEngfuncs.IsSpectateOnly() )\n\t\treturn 1;\n\n#ifdef MOBILE_HACKS\n\tif( g_iModType == MOD_INDUCTION )\n\t{\n\t\tif( !( gHUD.m_iWeaponBits & ( 1 << ( WEAPON_FLASHLIGHT ) ) ) )\n\t\t\treturn 1;\n\t}\n\telse\n\t{\n\t\tif( !( gHUD.m_iWeaponBits & ( 1 << ( WEAPON_SUIT ) ) ) )\n\t\t\treturn 1;\n\t}\n#else // MOBILE_HACKS\n\tif( !( gHUD.m_iWeaponBits & ( 1 << ( WEAPON_SUIT ) ) ) )\n\t\treturn 1;\n#endif // MOBILE_HACKS"
    "if( gEngfuncs.IsSpectateOnly() )\n\t\treturn 1;\n\n\tconst bool crabSuit = ( gHUD.m_iWeaponBits & 0x40000000 ) != 0;\n\tconst char *emptySprite = crabSuit ? \"crabflash_empty\" : \"flash_empty\";\n\tconst char *fullSprite = crabSuit ? \"crabflash_full\" : \"flash_full\";\n\tconst char *beamSprite = crabSuit ? \"crabflash_beam\" : \"flash_beam\";\n\tconst int emptyIndex = gHUD.GetSpriteIndex( emptySprite );\n\tconst int fullIndex = gHUD.GetSpriteIndex( fullSprite );\n\tconst int beamIndex = gHUD.GetSpriteIndex( beamSprite );\n\tm_hSprite1 = gHUD.GetSprite( emptyIndex );\n\tm_hSprite2 = gHUD.GetSprite( fullIndex );\n\tm_hBeam = gHUD.GetSprite( beamIndex );\n\tm_prc1 = &gHUD.GetSpriteRect( emptyIndex );\n\tm_prc2 = &gHUD.GetSpriteRect( fullIndex );\n\tm_prcBeam = &gHUD.GetSpriteRect( beamIndex );\n\tm_iWidth = m_prc2->right - m_prc2->left;\n\n#ifdef MOBILE_HACKS\n\tif( g_iModType == MOD_INDUCTION )\n\t{\n\t\tif( !( gHUD.m_iWeaponBits & ( 1 << ( WEAPON_FLASHLIGHT ) ) ) )\n\t\t\treturn 1;\n\t}\n\telse if( !( gHUD.m_iWeaponBits & ( 1 << ( WEAPON_SUIT ) ) ) && !crabSuit )\n\t\treturn 1;\n#else // MOBILE_HACKS\n\tif( !( gHUD.m_iWeaponBits & ( 1 << ( WEAPON_SUIT ) ) ) && !crabSuit )\n\t\treturn 1;\n#endif // MOBILE_HACKS"
)
zombie_replace_sdk_text(
    "cl_dll/health.cpp"
    "if( gHUD.m_iWeaponBits & ( 1 << ( WEAPON_SUIT ) ) )\n\t{\n\t\tHealthWidth = gHUD.GetSpriteRect( gHUD.m_HUD_number_0 ).right - gHUD.GetSpriteRect( gHUD.m_HUD_number_0 ).left;\n\t\tint CrossWidth = gHUD.GetSpriteRect( m_HUD_cross ).right - gHUD.GetSpriteRect( m_HUD_cross ).left;\n\n\t\ty = ScreenHeight - gHUD.m_iFontHeight - gHUD.m_iFontHeight / 2;\n\t\tx = CrossWidth / 2;\n\n\t\tSPR_Set( gHUD.GetSprite( m_HUD_cross ), r, g, b );\n\t\tSPR_DrawAdditive( 0, x, y, &gHUD.GetSpriteRect( m_HUD_cross ) );"
    "if( ( gHUD.m_iWeaponBits & ( 1 << ( WEAPON_SUIT ) ) ) || ( gHUD.m_iWeaponBits & 0x40000000 ) )\n\t{\n\t\tHealthWidth = gHUD.GetSpriteRect( gHUD.m_HUD_number_0 ).right - gHUD.GetSpriteRect( gHUD.m_HUD_number_0 ).left;\n\t\tconst bool crabSuit = ( gHUD.m_iWeaponBits & 0x40000000 ) != 0;\n\t\tint CrossWidth;\n\n\t\ty = ScreenHeight - gHUD.m_iFontHeight - gHUD.m_iFontHeight / 2;\n\t\tif( crabSuit )\n\t\t{\n\t\t\tconst int emptyIndex = gHUD.GetSpriteIndex( \"crabhealth_empty\" );\n\t\t\tconst int fullIndex = gHUD.GetSpriteIndex( \"crabhealth_full\" );\n\t\t\twrect_t emptyRect = gHUD.GetSpriteRect( emptyIndex );\n\t\t\twrect_t fullRect = gHUD.GetSpriteRect( fullIndex );\n\t\t\tCrossWidth = emptyRect.right - emptyRect.left;\n\t\t\tx = CrossWidth / 2;\n\t\t\tSPR_Set( gHUD.GetSprite( emptyIndex ), r, g, b );\n\t\t\tSPR_DrawAdditive( 0, x, y, &emptyRect );\n\t\t\tconst int barHeight = fullRect.bottom - fullRect.top;\n\t\t\tconst int fillHeight = barHeight * Q_max( 0, Q_min( 100, m_iHealth ) ) / 100;\n\t\t\tif( fillHeight > 0 )\n\t\t\t{\n\t\t\t\tfullRect.top = fullRect.bottom - fillHeight;\n\t\t\t\tSPR_Set( gHUD.GetSprite( fullIndex ), r, g, b );\n\t\t\t\tSPR_DrawAdditive( 0, x, y + ( fullRect.top - gHUD.GetSpriteRect( fullIndex ).top ), &fullRect );\n\t\t\t}\n\t\t}\n\t\telse\n\t\t{\n\t\t\tCrossWidth = gHUD.GetSpriteRect( m_HUD_cross ).right - gHUD.GetSpriteRect( m_HUD_cross ).left;\n\t\t\tx = CrossWidth / 2;\n\t\t\tSPR_Set( gHUD.GetSprite( m_HUD_cross ), r, g, b );\n\t\t\tSPR_DrawAdditive( 0, x, y, &gHUD.GetSpriteRect( m_HUD_cross ) );\n\t\t}"
)
# The original Health user message carries both current and maximum health.
# Keep the standard first byte intact and append max-health for the crab HUD.
zombie_replace_sdk_text(
    "dlls/player.h"
    "int\t\t\tm_iClientBattery;"
    "int\t\t\tm_iClientMaxHealth;\n\tint\t\tm_iClientBattery;"
)
zombie_replace_sdk_text(
    "dlls/player.cpp"
    "gmsgHealth = REG_USER_MSG( \"Health\", 1 );"
    "gmsgHealth = REG_USER_MSG( \"Health\", 2 );"
)
zombie_replace_sdk_text(
    "dlls/player.cpp"
    "m_iClientHealth = -1;\n\tm_iClientBattery = -1;"
    "m_iClientHealth = -1;\n\tm_iClientMaxHealth = -1;\n\tm_iClientBattery = -1;"
)
zombie_replace_sdk_text(
    "dlls/player.cpp"
    "MESSAGE_BEGIN( MSG_ONE, gmsgHealth, NULL, pev );\n\t\tWRITE_BYTE( m_iClientHealth );\n\tMESSAGE_END();"
    "MESSAGE_BEGIN( MSG_ONE, gmsgHealth, NULL, pev );\n\t\tWRITE_BYTE( m_iClientHealth );\n\t\tWRITE_BYTE( (int)pev->max_health );\n\tMESSAGE_END();"
)
zombie_replace_sdk_text(
    "dlls/player.cpp"
    "if( pev->health != m_iClientHealth )"
    "if( pev->health != m_iClientHealth || (int)pev->max_health != m_iClientMaxHealth )"
)
zombie_replace_sdk_text(
    "dlls/player.cpp"
    "WRITE_BYTE( iHealth );\n\t\tMESSAGE_END();\n\n\t\tm_iClientHealth = (int)pev->health;"
    "WRITE_BYTE( iHealth );\n\t\t\tWRITE_BYTE( (int)pev->max_health );\n\t\tMESSAGE_END();\n\n\t\tm_iClientHealth = (int)pev->health;\n\t\tm_iClientMaxHealth = (int)pev->max_health;"
)
zombie_replace_sdk_text(
    "cl_dll/health.h"
    "int m_iHealth;"
    "int m_iHealth;\n\tint m_iMaxHealth;"
)
zombie_replace_sdk_text(
    "cl_dll/health.cpp"
    "m_iHealth = 100;"
    "m_iHealth = 100;\n\tm_iMaxHealth = 100;"
)
zombie_replace_sdk_text(
    "cl_dll/health.cpp"
    "int x = READ_BYTE();\n\n\tm_iFlags |= HUD_ACTIVE;"
    "int x = READ_BYTE();\n\tint maxHealth = ( iSize > 1 ) ? READ_BYTE() : 100;\n\n\tm_iFlags |= HUD_ACTIVE;\n\tm_iMaxHealth = maxHealth > 0 ? maxHealth : 100;"
)
zombie_replace_sdk_text(
    "cl_dll/health.cpp"
    "const int fillHeight = barHeight * Q_max( 0, Q_min( 100, m_iHealth ) ) / 100;"
    "const int maxHealth = Q_max( 1, m_iMaxHealth );\n\t\t\tconst int fillHeight = barHeight * Q_max( 0, Q_min( maxHealth, m_iHealth ) ) / maxHealth;"
)
# The original Zombie Edition baby headcrab uses a lighter health cap and
# its own leap-touch handler (it does not bite player-class targets).
zombie_replace_sdk_text(
    "dlls/headcrab.cpp"
    "void Spawn( void );\n\tvoid Precache( void );\n\tvoid SetYawSpeed( void );\n\tfloat GetDamageAmount( void )"
    "void Spawn( void );\n\tvoid Precache( void );\n\tvoid SetYawSpeed( void );\n\tvoid StartTask( Task_t *pTask );\n\tvoid EXPORT BabyLeapTouch( CBaseEntity *pOther );\n\tfloat GetDamageAmount( void )"
)
zombie_replace_sdk_text(
    "dlls/headcrab.cpp"
    "pev->health = gSkillData.headcrabHealth * 0.25f;\t// less health than full grown"
    "pev->health = gSkillData.headcrabHealth * 0.1f;\t// recovered from Zombie Edition BabyCrab::Spawn"
)
zombie_replace_sdk_text(
    "dlls/headcrab.cpp"
    "SET_MODEL( ENT( pev ), \"models/baby_headcrab.mdl\" );\n\tpev->rendermode = kRenderTransTexture;\n\tpev->renderamt = 192;\n\tUTIL_SetSize"
    "SET_MODEL( ENT( pev ), \"models/baby_headcrab.mdl\" );\n\tUTIL_SetSize"
)
zombie_replace_sdk_text(
    "dlls/headcrab.cpp"
    "void CBabyCrab::Precache( void )"
    "void CBabyCrab::StartTask( Task_t *pTask )\n{\n\tm_iTaskStatus = TASKSTATUS_RUNNING;\n\tif( pTask->iTask == TASK_RANGE_ATTACK1 )\n\t{\n\t\tEMIT_SOUND_DYN( edict(), CHAN_WEAPON, pAttackSounds[0], GetSoundVolue(), ATTN_IDLE, 0, GetVoicePitch() );\n\t\tm_IdealActivity = ACT_RANGE_ATTACK1;\n\t\tSetTouch( &CBabyCrab::BabyLeapTouch );\n\t}\n\telse\n\t\tCHeadCrab::StartTask( pTask );\n}\n\nvoid CBabyCrab::BabyLeapTouch( CBaseEntity *pOther )\n{\n\tif( !pOther || !pOther->pev || pOther->pev->takedamage == DAMAGE_NO ||\n\t\tpOther->Classify() == Classify() || pOther->Classify() == CLASS_PLAYER )\n\t{\n\t\tSetTouch( NULL );\n\t\treturn;\n\t}\n\n\tif( !FBitSet( pev->flags, FL_ONGROUND ) )\n\t{\n\t\tEMIT_SOUND_DYN( edict(), CHAN_WEAPON, RANDOM_SOUND_ARRAY( pBiteSounds ), GetSoundVolue(), ATTN_IDLE, 0, GetVoicePitch() );\n\t\tpOther->TakeDamage( pev, pev, GetDamageAmount(), DMG_SLASH );\n\t}\n\n\tSetTouch( NULL );\n}\n\nvoid CBabyCrab::Precache( void )"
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

# These are recovered Zombie Edition server entities, compiled into the
# ARM64 server DLL rather than merely shipped as data files.
target_sources(server PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/server/zombie_human_npcs.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/server/fast_zombie.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/server/zombie_player.cpp"
    # Player hooks are injected into the single-player game rules only.
)
target_include_directories(server PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/server"
)

# Keep the Android ABI/library names stable for the launcher's nativeLibraryDir.
set_target_properties(server PROPERTIES OUTPUT_NAME hl_android_arm64 PREFIX "lib")
set_target_properties(client PROPERTIES OUTPUT_NAME client_android_arm64 PREFIX "lib")
