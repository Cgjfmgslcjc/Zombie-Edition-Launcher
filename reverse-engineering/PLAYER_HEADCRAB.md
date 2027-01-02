# Player/headcrab behavior recovery

This note records the player path recovered from the supplied Zombie Edition 1.01 hl.dll and the map FGD/BSP data. It is separate from the NPC port.

## 1. Map-controlled headcrab start

The original devkit/zombie.fgd defines info_player_start spawnflag 32 as **Headcrab from start**. The supplied zem1.bsp player start has spawnflags "32", so the first map explicitly exercises this path.

The original player think routine checks the player's spawnflags for bit 32 and checks the saved SpawnedAsHeadcrab state before running the one-time conversion. Relevant original DLL code:

- Player think / spawnflag dispatch: RVA 0x74510.
- Start-as-headcrab routine: RVA 0x73B30.
- Player save field SpawnedAsHeadcrab: object offset 0x820.
- Player save field IsHeadCrabNow: object offset 0x10.

StartAsHeadcrab (RVA 0x73B30) sets FL_DUCKING and normal gravity (1.0), calls GiveNamedItem("item_crabsuit"), then sets pev->maxspeed (entvars +0x1BC) to 0 and writes IsHeadCrabNow and SpawnedAsHeadcrab. The state flags are written after the pickup, not before it. item_crabsuit chooses weapon_claws versus weapon_hclaws from the player's IsHeadCrabNow value at touch time. GiveNamedItem dispatches the item touch synchronously, so the original ordering selects weapon_claws even though this is the "Headcrab from start" spawnflag. This is internally inconsistent with the intended headcrab presentation. The Android port deliberately writes IsHeadCrabNow before GiveNamedItem for this map-start path, so the pickup grants weapon_hclaws and its standalone headcrab viewmodel (models/v_hclaws.mdl). This is an intentional correction to the original ordering, not byte-for-byte reproduction.

The spawn point's flags must therefore be carried into the player entity. The stock portable SDK GetPlayerSpawnSpot copies origin and angles but does not copy spawnflags; the Android patch now copies the selected spawn point's spawnflags as well.

## 2. Crab suit pickup and inventory

The original DLL registers item_crabsuit; its world model is models/headcrab.mdl. Its touch handler is at RVA 0x52CB0.

The handler:

1. Rejects a player who already has the crab-suit flag (pev->weapons bit 0x40000000).
2. Calls the player's remove-items routine.
3. Gives weapon_hclaws when IsHeadCrabNow is set, otherwise weapon_claws.
4. Sets the player's Claws state.
5. Applies class-dependent health, max-health, max speed, and view height:
   - class 1: 40 health and 100 max speed;
   - class 2: 25 health, 60 max speed, 14-unit view height;
   - default: 30 health, 80 max speed, 28-unit view height.
6. Sets green blood and the crab-suit flag.

The player save table also exposes custom progression state, including zombieclass, Claws, CrabViewOn, IsZombifying, SpawnedAsHeadcrab, CrHealthUp, CrArmorUp, CrAcidThrow, RuLongJump, RuSilentWalk, RuIgnoreArmor, BrAmmoUp, BrBarnacle, BrZomFollow, CrRegeneration, Cr30Percent, CrRockets, RuFrenzy, RuStealth, RuCriticalStrike, BrBabyCrab, and BrRessurect. These are original player state fields, not NPC fields.

## 3. Android server implementation

server/zombie_player.cpp now provides:

- item_crabsuit with the recovered headcrab model and pickup behavior;
- weapon_claws and weapon_hclaws registrations and viewmodels;
- map-driven headcrab-start handling from info_player_start spawnflag 32; the port sets the state before item pickup so it receives weapon_hclaws and preserves the crab-suit movement speed. The original StartAsHeadCrab writes maxspeed=0 after pickup, which would leave this port permanently unable to leap or parasitize, so that immobilizing write is intentionally omitted;
- player initialization and Think hooks in the single-player game rules,
  with crab-only behavior gated so ordinary Half-Life player spawns retain
  their native spawn stats;
- a saveable CZombiePlayer subclass carrying the recovered headcrab, zombie
  class, upgrade, regeneration, shield, and progression state fields;
- removal of the player's previous inventory when the crab suit is acquired;
- a headcrab-state pickup gate so ordinary stock guns cannot be added while the crab suit/headcrab state is active;
- the original class 0/1/2 health and max-speed values; the headcrab state also forces the player's view offset Z to 1 unit in PlayerThink;
- the original per-life reset behavior: experience and all purchased upgrade
  flags are cleared on each player spawn; transient headcrab/zombification
  state is also reset;
- continuous class health caps from PlayerThink RVA 0x74510: class 1 has
  40 health or 45 with CrHealthUp, class 2 has 25, and the default class has
  30; current health is clamped when it exceeds the active cap;
- CrRegeneration restores one health point every 10 seconds while below the
  active cap;
- the original AP timers reduce pev->maxspeed, not armor: one point every
  30 seconds, plus one point every 0.3 seconds while the shield is off. The
  0.3-second drain is suspended while m_bShieldOn is true.

The recovered experience field is preserved in the saveable player
state, but its award sources, upgrade menu protocol, and client display still
need to be recovered before wiring XP into gameplay.

The original client DLL has three headcrab HUD sprite sets: crabhealth,
crabsuit, and crabflash. Its Health message reads two bytes (current health
and maximum health), and the health gauge scales against the second value.
The Android client patch selects the crab sprite sets when weapon bit
0x40000000 is present; the server now sends the maximum-health byte and
updates the message when either current or maximum health changes.

The original StartAsHeadcrab server routine does not assign
models/headcrab.mdl to the player entity. References to that model in the
server DLL are for item_crabsuit and the headcrab NPC. The recovered headcrab
player presentation is instead expressed through the crab-suit weapon bit,
headcrab state, low camera height, and custom HUD/weapon viewmodels; a
third-person player-model replacement is not evidenced by this DLL path.

The original weapon_claws and weapon_hclaws item-info IDs are 5 and 13. Their viewmodels are models/v_zclaws.mdl and models/v_hclaws.mdl, and their player animation extensions are "claws" and "hclaws" respectively. The original player HClawsTouch handler is at RVA 0x72DE0. RVA 0x44A20 is instead the stock NPC CHeadCrab::LeapTouch routine and must not be used as the player implementation. HClawsTouch rejects null/dead targets, same-class contacts, and contacts while the player is grounded; it then accepts the human host classnames Scientist, Barney, and Human Grunt. It removes the headcrab inventory, stores the player's health, briefly sets health to 1, consumes the host entity, selects the infected player class from the host classname/body, clears IsHeadCrabNow, restores the saved health under the new class cap, and returns the player to the zombie-claw loadout. The class mapping recovered from the classname checks is Scientist -> class 0, Barney -> class 1, and Human Grunt -> class 2 or 3 according to its body value. The portable HLSDK creates player objects directly in `ClientPutInServer()` using `GetClassPtr((CBasePlayer *)pev)`; registering `LINK_ENTITY_TO_CLASS(player, CZombiePlayer)` alone does not change that allocation. Casting that base-sized object to `CZombiePlayer` and writing its appended state overruns the entity private-data allocation. This was the source of the Xash allocator's trailing sentinel corruption during edict reuse/map transitions. CMake now patches `client.cpp` to include `zombie_player.h` and allocate with `GetClassPtr((CZombiePlayer *)pev)`.

The Android port now implements this player transition rather than spawning a separate zombie NPC. The original trace is part of the claw attack handling and is not an exact-pointer equality gate against the touch callback target. The port therefore accepts the actual collision target directly, adds an airborne 64-unit HClaws attack trace, and performs a nearby-entity overlap fallback from PlayerThink so Xash movement paths that dispatch touch only on the other entity do not silently skip the infection. The player hooks are installed in CBasePlayer::Spawn and CBasePlayer::PreThink, so they run under both single-player and multiplayer game rules. The host conversion NPC classes in zombie_human_npcs.cpp are separate map/NPC conversion entities and are not the player-parasitism result.

## 4. Remaining player work

The current implementation is the first server-side pass. The following still require direct recovery and client integration:

- exact original claw attack trace, damage, animation-event timing, and secondary-attack behavior;
- remaining HClawsTouch parity: exact original attack-trace side effects, host death/corpse handling, screen-fade effects, and post-conversion animation timing;
- original player class/state transitions and the full zombieclass rules;
- baby-headcrab and barnacle-gun weapon behavior;
- headcrab view/camera and any attached-model rendering;
- the original headcrab HUD sprite selection for health, suit, and flashlight;
- weapon_babycrab implementation and its HUD/attack behavior;
- save/restore mapping for the complete custom player progression state.

A successful native compile will only establish that the server code builds; it does not establish in-game parity.