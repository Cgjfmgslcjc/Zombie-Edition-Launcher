# Zombie Edition DLL reverse-engineering — initial findings

Input archive: `ZombieEd11.rar`  
Extracted game-data root: `zombie/`  
Archive entries: 288  
Target: Android ARM64, Xash3D FWGS

## 1. Binary identity

| File | Size | Format | Build timestamp | SHA-256 |
|---|---:|---|---|---|
| `dlls/hl.dll` | 1,093,687 bytes | PE32, Intel x86 (32-bit) | 2008-11-22 14:59:50 UTC | `0b1cbc9788f513626b3e45c5e9ca1d1bf5148f77d90665b85b868919deb506d7` |
| `cl_dlls/client.dll` | 421,888 bytes | PE32, Intel x86 (32-bit) | 2008-11-22 11:43:50 UTC | `3eac040e7096ce7b1a51fc76c4b44e1fcbb36b38135e37fea8de4d547a1e6925` |

Both are Windows 32-bit binaries. Neither can be loaded by an Android ARM64 process. Renaming them to `.so` would not convert their machine code, ABI, imports, or calling conventions.

## 2. Server DLL findings

- Imports only `KERNEL32.dll` at the PE import-table level.
- Exposes 520 named exports.
- The export table contains the GoldSrc server entry points `GiveFnptrsToDll`, `GetEntityAPI`, and `GetEntityAPI2`.
- Crucially, many C++ symbols remain exported with Microsoft decorated names even though the PE header says ordinary debug symbols are stripped. These names reveal class and method structure and are useful reverse-engineering anchors.

The exported C++ class inventory contains additional custom classes beyond the four zombie variants: `CBabyCrab`, `CBarnacleGun`, `CClaws`, `CHClaws`, `CFeromone`, and `Czomspit`. Together with the zombie variant classes, these identify the main custom gameplay subsystems.

Confirmed Zombie Edition-specific symbols include:

- `CZombieBarney::CreateBZombie` and `CZombieBarney::Mutate`
- `CZombieGrunt1::CreateG1Zombie` and `CZombieGrunt1::Mutate`
- `CZombieGrunt2::CreateG2Zombie` and `CZombieGrunt2::Mutate`
- `CZombieScientist::CreateZombie` and `CZombieScientist::Mutate`
- `Czomspit::Animate` and `Czomspit::Touch`
- `CBasePlayer::HClawsTouch`

The entity/class strings include `monster_fast_zombie`, `monster_zombie`, `monster_zombie_barney`, `monster_zombie_grunt1`, `monster_zombie_grunt2`, `monster_zombie_scientist`, `weapon_babycrab`, `weapon_barnaclegun`, `weapon_claws`, and `weapon_hclaws`.

This confirms that the server DLL is not merely stock Half-Life: it contains custom zombie NPC classes, mutation logic, spit behavior, and player claw handling in addition to a large portion of the normal Half-Life entity set.

## 3. Client DLL findings

- Imports `USER32.dll`, `WINMM.dll`, `vgui.dll`, `WSOCK32.dll`, and `KERNEL32.dll`.
- Exposes 456 named exports.
- GoldSrc client interface exports are present, including `Initialize`, `HUD_Init`, `HUD_Redraw`, `HUD_UpdateClientData`, `HUD_VidInit`, `HUD_AddEntity`, `HUD_CreateEntities`, `HUD_TempEntUpdate`, `HUD_StudioEvent`, and `HUD_GetStudioModelInterface`.
- The client has a substantial exported VGUI C++ symbol surface and imports the Windows VGUI DLL. This is a major portability area: the Windows client UI dependency cannot simply be carried over to Android.

The Android client should be rebuilt against the Xash3D/HLSDK portable interfaces, with the Zombie Edition HUD, weapon viewmodels, client effects, and message handlers reimplemented or adapted. It must not depend on the original Windows VGUI binary.

## 4. Game metadata and assets

The archive includes `liblist.gam`; it was present and is not missing.

- Title: Half-Life: Zombie Edition
- Developer: Fornever Team
- Version: 1.01
- Type: `singleplayer_only`
- Start map: `zem1.bsp`
- Server library key: `gamedll "dlls/hl.dll"`
- Legacy Linux key: `gamedll_linux "dlls/hl_i386.so"`

The archive contains 25 BSP maps, 45 top-level MDL models, 86 sound files, and 42 top-level SPR sprites. It includes the custom WADs, HUD sprite definitions, model assets, sounds, maps, and configuration files needed to reproduce the mod's presentation and gameplay.

The referenced `hl_i386.so` is not supplied in this archive. Even if it were, an i386 Linux library would still not be loadable in an ARM64 Android process.

## 5. Porting strategy

Use the portable GoldSrc SDK as the ABI and engine-interface foundation, not as a claim that the original mod source has been recovered.

1. Map the server exports and decorated symbols to SDK classes and interfaces.
2. Disassemble high-value custom server functions and compare their call patterns with the matching HLSDK base implementations.
3. Reimplement custom NPCs, weapons, player abilities, map entities, and game rules in portable C++.
4. Build the server game library for `arm64-v8a` with Android NDK and validate it against Xash3D.
5. Reconstruct the client separately: first the required HUD/message API, then weapon prediction/viewmodels, effects, and VGUI-dependent screens.
6. Package the resulting game-code libraries separately from both the launcher and the Xash3D engine. The launcher should only pass the game directory and game-code package/library path to the installed engine.

The first milestone is a working ARM64 server library with the custom Zombie Edition entity registrations and core single-player flow. The client library follows as a separate milestone; the final playable build requires both sides.

## 6. Current limitation

This is an initial static analysis, not a complete decompilation. The binaries are available and their PE structure, imports, exported names, and game-specific strings have been inspected. Function-level pseudocode recovery and behavior mapping still need to be done. No original source code is inferred to exist merely because exported symbols reveal class names.

## 7. Gameplay feature inventory recovered from client/server strings

The client binary contains concrete upgrade-menu descriptions. These are not guesses based only on the mod's marketing text; they are embedded in the supplied client DLL:

- Species movement/order commands (80 GP).
- Resurrection of dead zombies (80 GP).
- Creating a baby-headcrab egg sack on the player (80 GP).
- Draining the host's health to double attack speed (80 GP).
- Protecting the headcrab with claws (80 GP).
- Gradual headcrab health regeneration (80 GP).
- Commanding other zombies (30 GP).
- Using barnacles as a weapon (30 GP).
- Armor-piercing attack (30 GP).
- Faster/longer jump (30 GP).
- Acid throwing (30 GP).
- Increasing host health gained from eating (30 GP).
- Separate ammo, armor, and health upgrades.

Other client strings identify the headcrab health HUD (`crabhealth_full`, `crabhealth_empty`), hallucination overlays (`Galluc`, `sprites/galluc_%s0%i.spr`), claw alternate HUD sprites, and a command menu loaded from `commandmenu.txt`.

Server strings expose state/upgrade identifiers including `BrBarnacle`, `BrAmmoUp`, `RuIgnoreArmor`, `CrAcidThrow`, `CrArmorUp`, `CrHealthUp`, `zombieclass`, `SpawnedAsHeadcrab`, `IsZombifying`, `DeadZombieBodyNum`, `HCCheatCheck`, and `IsHeadCrabNow`. These names provide a useful map of the server-side ability and progression state that must be restored.

The supplied FGD also defines the map-facing entity schema. It includes the stock GoldSrc entity set and Zombie Edition's zombie entities; map compatibility therefore depends on registering the expected classnames, not just reproducing the player HUD.

## 8. First function-level disassembly observations

The exported `CZombieBarney::Mutate`, `CZombieGrunt1::Mutate`, `CZombieGrunt2::Mutate`, and `CZombieScientist::Mutate` methods are present as individually named native functions. Their initial instruction sequences are nearly identical. They set a 32×32×36-unit bounding box, update entity state, install the corresponding `Create*` method as the next think function, and set the next-think delay to 30 seconds. This reveals a timed zombification transition rather than an immediate model swap.

`Czomspit::Animate` is a short periodic think function. It decrements an entity timer, updates a timed float field, and clears that field when the timer reaches its terminal condition. The adjacent `zomspit` class code schedules this function and handles touch separately.

The four `Create*` methods all call the engine's named-entity creation path with the classname `monster_zombie`, copying the source entity's origin/angles and passing its owner/relationship field. They then set a raw entity field at entvars offset `0x114` to different values (Barney=1, Grunt1=2, Grunt2=3, Scientist=0), set another field at `0x128` to `0x13`, and dispatch the new entity. The Scientist path additionally sets bit `0x20` in the field at `0x118` and clears the field at `0x138`. These offsets still need to be mapped to named SDK fields, but the variant mapping is already recoverable.

`CBasePlayer::HClawsTouch` is a substantial custom collision/touch handler, not a thin wrapper around the stock zombie melee attack. It checks player/entity state, compares entity relationships, reads player movement/trace data, and branches into additional hit handling. It needs its own reconstruction and tests.

These are initial assembly-level observations only. Exact semantics of the internal offsets and indirect calls still need cross-referencing with the matching SDK structures and surrounding functions before implementing them.

### Custom class method map

The following method names are explicitly present in the server DLL's exported C++ symbols:

| Class | Recoverable methods |
|---|---|
| `CZombieBarney` | `Mutate`, `CreateBZombie` |
| `CZombieGrunt1` | `Mutate`, `CreateG1Zombie` |
| `CZombieGrunt2` | `Mutate`, `CreateG2Zombie` |
| `CZombieScientist` | `Mutate`, `CreateZombie` |
| `CClaws` | `ShootAgain`, `Smack`, `SwingAgain` |
| `CHClaws` | `Smack`, `SwingAgain` |
| `CBarnacleGun` | `ShootAgain` |
| `CBabyCrab` | `BabyLeapTouch` |
| `CFeromone` | `Animate` |
| `Czomspit` | `Animate`, `Touch` |

This separates the custom implementation into mutation/zombie conversion, player claw weapons, barnacle weapon behavior, baby-headcrab movement, pheromone entity logic, and spit projectile logic. The methods' internal semantics still need to be recovered from their call graphs and data references.

### FGD cross-reference

The included `devkit/zombie.fgd` describes `monster_zombie` with a body selector:

- `-1`: random
- `0`: Scientist
- `1`: Barney
- `2`: Human Grunt
- `3`: Human Grunt with grenades
- `4`: Black Ops
- `5`: Black Zombie
- `6`: Construct
- `7`: Worker Zombie
- `8`: Blood Zombie

It uses `models/zombie.mdl`. The FGD also declares `monster_babycrab` using `models/baby_headcrab.mdl` and `monster_fast_zombie` using `models/fastzombie.mdl`. This is a useful cross-reference for decoding the raw subtype field values in the `Create*` functions and rebuilding the entity spawn path.

### Verified entvars offset mapping

The raw offsets were cross-checked against the 32-bit `entvars_t` layout in FWGS portable HLSDK's `engine/progdefs.h`, with the offsets independently verified using an i686 MSVC-layout compile:

| DLL offset | HLSDK field | Observed operation |
|---:|---|---|
| `0x108` | `movetype` | Set to 0 during mutation |
| `0x114` | `body` | Set to 0/1/2/3 for the converted zombie body |
| `0x118` | `effects` | Scientist path ORs in `0x20` |
| `0x128` | `sequence` | Set to animation sequence 19 |
| `0x138` | `framerate` | Scientist path sets it to 0 |
| `0x170` | `deadflag` | Set to 2 during mutation |

This confirms the subtype mapping directly against the FGD: Scientist=0, Barney=1, Human Grunt=2, Human Grunt with grenades=3. The conversion routine creates and dispatches a new `monster_zombie` through the shared Create helper, then sets its `body` selector and sequence 19. The mutation routine first makes the source entity non-moving/dead-state, then waits 30 seconds before creating the zombie entity.

This is the first custom mechanic for which both the assembly behavior and the corresponding SDK field names have been mapped. It is now suitable to implement in the Android server port with a regression test for each of the four body variants.

## 9. Additional exported entity registrations

The server DLL's non-C++ export table contains 266 entity/API names. Beyond the obvious zombie and weapon registrations, the following mod-specific or non-stock candidates need to be accounted for in the port:

- Projectiles/effects: `barnaclespit`, `feromone`, `zomspit`, `fireanddie`, `garg_stomp`.
- Player items/weapons: `item_crabsuit`, `weapon_babycrab`, `weapon_barnaclegun`, `weapon_claws`, `weapon_hclaws`.
- Zombie/creature variants: `monster_babycrab`, `monster_fast_zombie`, `monster_flyer`, `monster_mortar`, `monster_tentaclemaw`, `monster_zombie_barney`, `monster_zombie_dead`, `monster_zombie_grunt1`, `monster_zombie_grunt2`, `monster_zombie_scientist`.
- Infested machinery: `monster_infested_miniturret`, `monster_infested_sentry`, `monster_infested_turret`.

The SDK already provides many stock GoldSrc entity registrations, so the implementation should not duplicate all 266 exports. The next pass must diff these names against the portable SDK's `LINK_ENTITY_TO_CLASS` registrations, then implement the missing registrations and their behavior. The presence of the three `monster_infested_*` registrations also confirms that the port needs more than the zombie/player ability code.

## 10. Custom model/effect asset anchors

The server DLL references the following distinctive assets, which are also present in the supplied mod data:

- Player weapon viewmodels: `models/v_zclaws.mdl`, `models/v_hclaws.mdl`, `models/v_barnaclegun.mdl`, `models/v_babycrab.mdl`.
- World weapon model: `models/w_barnaclegun.mdl`.
- Zombie/creature models: `models/zombie.mdl`, `models/zombie_body.mdl`, `models/fastzombie.mdl`, `models/baby_headcrab.mdl`, `models/maw.mdl`, `models/floater.mdl`.
- Spit effects: `sprites/bigspit.spr`, `sprites/mommaspit.spr`, `sprites/tinyspit.spr`.

These names help associate the recovered entity registrations with their intended models and effects, and provide a concrete asset checklist for the ARM64 port.

### Two-stage zombification timing

A deeper disassembly pass identified the four custom entity Spawn routines immediately preceding the Mutate methods. Conversion begins during Spawn, not in a Killed hook: each routine sets `deadflag=1`, writes the source skin/body values, invokes `zombify_begin`, and schedules its Mutate callback. The delays are Barney 5 seconds, both Grunt variants 1 second, and Scientist 3 seconds. Mutate invokes `zombify_continues` and schedules the final Create callback 30 seconds later.

The source `skin` field values are Barney=1, Grunt1=2, Grunt2=2, Scientist=2. The Scientist Spawn routine also sets source `body=4`. The final zombie body selector remains Barney=1, Grunt1=2, Grunt2=3, Scientist=0. Source skin/body and resulting zombie body are separate fields.


### Source removal and blood-color cross-reference

The Create routines call the helper at original VA `0x100A1FF0` after the
replacement zombie is configured. Its disassembly takes the source entity
pointer, invokes `UpdateOnRemove`, sets `FL_KILLME`, and clears `nextthink`.
This matches the SDK removal helper, so the Android port calls `UTIL_Remove`
on the source NPC after creating the zombie.

The Spawn write `this + 0x290 = 0xf7` has the value of `BLOOD_COLOR_RED`
(247), and the same write appears in the stock Barney and Scientist Spawn
routines. The original DLL's `CBaseMonster` member layout is 0x2c bytes larger than the
current portable SDK layout at these fields. The matching value and stock
Barney/Scientist Spawn writes support the semantic mapping; the port sets
`m_bloodColor` by name.


### Custom NPC class layouts and model setup

The original entity-registration stubs allocate `0x2c8` bytes for
`monster_zombie_barney` and `monster_zombie_scientist`, and `0x2c8` bytes
for the two Grunt variants. These are not the stock `CBarney`,
`CScientist`, or `CHGrunt` object sizes. The Android port registers custom
`CBaseMonster`-based classes rather than deriving from those stock NPCs.

The Spawn routines set the source models and initial hulls:

| Entity | Model | Initial hull max Z |
|---|---|---:|
| Barney | `models/barney.mdl` (also precaches `models/barney_helmet.mdl`) | 72 |
| Grunt 1 | `models/hgrunt.mdl` | 72 |
| Grunt 2 | `models/hgrunt.mdl` | 36 |
| Scientist | `models/scientist.mdl` | 72 |

The Barney Spawn also calls an additional helper associated with the helmet
model. Grunt and Scientist Spawn routines call additional initialization
helpers. Those helper effects are not yet reproduced; they remain explicit
follow-up work rather than being silently treated as complete.


### Additional Spawn member mapping

The original class-member writes show a consistent 0x2c-byte layout delta
relative to the current portable SDK's `CBaseMonster` member offsets:

- Original `this+0x18c` maps to `m_Activity`: Spawn writes 0
  (`ACT_RESET`); Mutate writes 8 (`ACT_LEAP`).
- Original `this+0x194`, `+0x198`, and `+0x19c` map to
  `m_LastHitGroup`, `m_MonsterState`, and `m_IdealMonsterState`.
  Grunt and Scientist Spawn reset these three members to zero.
- Original `this+0x290 = 0xf7` corresponds semantically to the red blood
  color field. The port writes `m_bloodColor = BLOOD_COLOR_RED` by name.

The Grunt/Scientist Spawn routines also assign an EHANDLE-like member at
`this+0x100`; its exact portable SDK field is not yet established.


### Custom human NPC vtable differences

The four custom conversion entities use the same vtable layout and allocation size (`0x2c8`) as a CBaseMonster-derived class, with their own Spawn and Classify entries. The Classify methods return 3 (`CLASS_HUMAN_PASSIVE`) for Barney and both Grunt variants, and 0 (`CLASS_NONE`) for Scientist. The remaining inspected vtable entries are shared across the four entities.
