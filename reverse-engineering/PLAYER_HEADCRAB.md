# Player/headcrab behavior recovery

This note records the player path recovered from the supplied Zombie Edition 1.01 hl.dll and the map FGD/BSP data. It is separate from the NPC port.

## 1. Map-controlled headcrab start

The original devkit/zombie.fgd defines info_player_start spawnflag 32 as **Headcrab from start**. The supplied zem1.bsp player start has spawnflags "32", so the first map explicitly exercises this path.

The original player think routine checks the player's spawnflags for bit 32 and checks the saved SpawnedAsHeadcrab state before running the one-time conversion. Relevant original DLL code:

- Player think / spawnflag dispatch: RVA 0x74510.
- Start-as-headcrab routine: RVA 0x73B30.
- Player save field SpawnedAsHeadcrab: object offset 0x820.
- Player save field IsHeadCrabNow: object offset 0x10.

The conversion routine sets the ducking flag, lowers the view origin to 1 unit, gives item_crabsuit, sets player gravity to zero for the initial headcrab state; it does not set maxspeed to zero, and marks both IsHeadCrabNow and SpawnedAsHeadcrab.

The spawn point's flags must therefore be carried into the player entity. The stock portable SDK GetPlayerSpawnSpot copies origin and angles but does not copy spawnflags; the Android patch now copies the selected spawn point's spawnflags as well.

## 2. Crab suit pickup and inventory

The original DLL registers item_crabsuit; its world model is models/headcrab.mdl. Its touch handler is at RVA 0x52CB0.

The handler:

1. Rejects a player who already has the crab-suit flag (pev->flags bit 0x40000000).
2. Calls the player's remove-items routine.
3. Gives weapon_hclaws when IsHeadCrabNow is set, otherwise weapon_claws.
4. Sets the player's Claws state.
5. Applies class-dependent health, max-health, armor, and view height:
   - class 1: 40 health and 100 armor;
   - class 2: 25 health, 60 armor, 14-unit view height;
   - default: 30 health, 80 armor, 28-unit view height.
6. Sets green blood and the crab-suit flag.

The player save table also exposes custom progression state, including zombieclass, Claws, CrabViewOn, IsZombifying, SpawnedAsHeadcrab, CrHealthUp, CrArmorUp, CrAcidThrow, RuLongJump, RuSilentWalk, RuIgnoreArmor, BrAmmoUp, BrBarnacle, BrZomFollow, CrRegeneration, Cr30Percent, CrRockets, RuFrenzy, RuStealth, RuCriticalStrike, BrBabyCrab, and BrRessurect. These are original player state fields, not NPC fields.

## 3. Android server implementation

server/zombie_player.cpp now provides:

- item_crabsuit with the recovered headcrab model and pickup behavior;
- weapon_claws and weapon_hclaws registrations and viewmodels;
- map-driven headcrab-start handling from info_player_start spawnflag 32;
- a saveable CZombiePlayer subclass carrying the recovered headcrab, zombie
  class, upgrade, regeneration, shield, and progression state fields;
- removal of the player's previous inventory when the crab suit is acquired;
- a headcrab-state pickup gate so ordinary stock guns cannot be added while the crab suit/headcrab state is active;
- the original class 0/1/2 health, armor, and view-height values;
- one-time player-state initialization, so experience and upgrades are not
  wiped by ordinary respawns;
- continuous class health caps from PlayerThink RVA 0x74510: class 1 has
  40 health or 45 with CrHealthUp, class 2 has 25, and the default class has
  30; current health is clamped when it exceeds the active cap;
- CrRegeneration restores one health point every 10 seconds while below the
  active cap;
- player armor naturally decays by one point every 30 seconds, matching the
  original PlayerThink timer.

The server registers the original variable-length Exp user message and
CZombiePlayer::AddExperience accumulates experience while sending the
one-byte gain amount. The Android client hooks that message and shows a
short experience-gain notification using the original sprites/exp_sign.spr
asset. StatusText and StatusValue remain handled by the portable SDK status
bar. XP rewards are not yet wired to every original kill/interaction source.

The original weapon_claws and weapon_hclaws item-info IDs are 5 and 13. Their viewmodels are models/v_zclaws.mdl and models/v_hclaws.mdl. weapon_hclaws installs the player's HClawsTouch callback after successful deployment. The Android touch-bite first pass filters same-class entities, applies the skill headcrab bite damage, and plays the original headbite sound; the original callback's additional movement and animation effects are still pending. The normal claw melee attack is also a first pass and does not yet match the original CClaws::ShootAgain trace and timing.

## 4. Remaining player work

The current implementation is the first server-side pass. The following still require direct recovery and client integration:

- exact original claw attack trace, damage, animation-event timing, and secondary-attack behavior;
- original player class/state transitions and the full zombieclass rules;
- baby-headcrab and barnacle-gun weapon behavior;
- headcrab view/camera and any attached-model rendering;
- the original crab-health HUD, custom weapon icons, and client prediction;
- save/restore mapping for the complete custom player progression state.

A successful native compile will only establish that the server code builds; it does not establish in-game parity.