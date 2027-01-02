# Player/headcrab behavior recovery

This note records the player path recovered from the supplied Zombie Edition 1.01 hl.dll and the map FGD/BSP data. It is separate from the NPC port.

## 1. Map-controlled headcrab start

The original devkit/zombie.fgd defines info_player_start spawnflag 32 as **Headcrab from start**. The supplied zem1.bsp player start has spawnflags "32", so the first map explicitly exercises this path.

The original player think routine checks the player's spawnflags for bit 32 and checks the saved SpawnedAsHeadcrab state before running the one-time conversion. Relevant original DLL code:

- Player think / spawnflag dispatch: RVA 0x74510.
- Start-as-headcrab routine: RVA 0x73B30.
- Player save field SpawnedAsHeadcrab: object offset 0x820.
- Player save field IsHeadCrabNow: object offset 0x10.

StartAsHeadcrab (RVA 0x73B30) sets FL_DUCKING, restores normal player gravity to 1.0, sets IsHeadCrabNow and SpawnedAsHeadcrab, then calls GiveNamedItem("item_crabsuit"). The state flags are set before the pickup so item_crabsuit selects weapon_hclaws. It does not set gravity to zero or lower view_ofs directly; item_crabsuit applies the class-specific view height.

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
- map-driven headcrab-start handling from info_player_start spawnflag 32;
- player initialization and Think hooks in the single-player game rules,
  with crab-only behavior gated so ordinary Half-Life player spawns retain
  their native spawn stats;
- a saveable CZombiePlayer subclass carrying the recovered headcrab, zombie
  class, upgrade, regeneration, shield, and progression state fields;
- removal of the player's previous inventory when the crab suit is acquired;
- a headcrab-state pickup gate so ordinary stock guns cannot be added while the crab suit/headcrab state is active;
- the original class 0/1/2 health, max-speed, and view-height values;
- one-time player-state initialization, so experience and upgrades are not
  wiped by ordinary respawns;
- continuous class health caps from PlayerThink RVA 0x74510: class 1 has
  40 health or 45 with CrHealthUp, class 2 has 25, and the default class has
  30; current health is clamped when it exceeds the active cap;
- CrRegeneration restores one health point every 10 seconds while below the
  active cap.

The two original AP timers have not been ported: their exact trigger
conditions still need to be recovered. No speculative armor-decay behavior
is retained.

The recovered experience field is preserved in the saveable player
state, but its award sources, upgrade menu protocol, and client display still
need to be recovered before wiring XP into gameplay.

The original weapon_claws and weapon_hclaws item-info IDs are 5 and 13. Their viewmodels are models/v_zclaws.mdl and models/v_hclaws.mdl, and their player animation extensions are "claws" and "hclaws" respectively. The normal claw melee attack is a first pass and does not yet match the original CClaws::ShootAgain trace and timing. The original CWeaponHCrabClaws::Deploy installs CBasePlayer::HClawsTouch through the player's touch setter (the call at RVA 0x43C1A, setter RVA 0x72DD0). The callback itself has been disassembled, but its trace, collision response, and player state transition have not yet been ported; the earlier guessed contact-bite implementation was removed rather than left in place.

## 4. Remaining player work

The current implementation is the first server-side pass. The following still require direct recovery and client integration:

- exact original claw attack trace, damage, animation-event timing, and secondary-attack behavior;
- original HClawsTouch callback body: collision trace/filtering, effects, and player state transition (the Deploy installation point is recovered);
- original player class/state transitions and the full zombieclass rules;
- baby-headcrab and barnacle-gun weapon behavior;
- headcrab view/camera and any attached-model rendering;
- the original crab-health HUD, custom weapon icons, and client prediction;
- save/restore mapping for the complete custom player progression state.

A successful native compile will only establish that the server code builds; it does not establish in-game parity.