# Zombie Edition ability and class purchase system

This document records the server-side command-to-ability mapping recovered from the original Zombie Edition 1.01 `hl.dll`, cross-checked against the client DLL's menu labels.

## Server helper roles

The purchase handler uses these shared helpers:

| RVA | Observed role |
|---|---|
| `0x725C0` | Read player's experience balance |
| `0x725B0` | Write player's experience balance |
| `0x72300` | Test whether an ability flag/index is already owned |
| `0x72410` | Set an ability flag/index |
| `0x722D0` | Test the separate tier/class state |
| `0x72270` | Set the separate tier/class state |

The ability command handler checks the ownership flag and experience before subtracting the cost and setting the flag. Re-purchasing an owned ability prints its corresponding "already have" message and does not charge again.

## Ability command map

The numeric suffix in `zomtypechooseNN` is the command selector. The flag index passed to the ownership helpers is a separate sequential value.

| Server command | Ability | Ownership flag | Cost |
|---|---|---:|---:|
| `zomtypechoose10` | Health Up | 0 | 30 |
| `zomtypechoose11` | Armor Up | 1 | 30 |
| `zomtypechoose12` | Acid Throw | 2 | 30 |
| `zomtypechoose20` | Long Jump | 3 | 30 |
| `zomtypechoose21` | Silent Walk | 4 | 30 |
| `zomtypechoose22` | Ignore Armor | 5 | 30 |
| `zomtypechoose30` | Ammo Up | 6 | 30 |
| `zomtypechoose31` | Barnacles | 7 | 30 |
| `zomtypechoose32` | Zombie Commands | 8 | 30 |
| — | Reserved/unmapped flag | 9 | — |
| `zomtypechoose40` | Regeneration | 10 | 80 |
| `zomtypechoose41` | 30% damage from bullets | 11 | 80 |
| `zomtypechoose42` | Shield (protect headcrab) | 12 | 80 |
| `zomtypechoose50` | Frenzy | 13 | 80 |
| `zomtypechoose51` | Stealth | 14 | 80 |
| `zomtypechoose52` | Critical Strike | 15 | 80 |
| `zomtypechoose60` | Babycrab gun | 16 | 80 |
| `zomtypechoose61` | Mass Resurrection | 17 | 80 |
| `zomtypechoose62` | Move Command | 18 | 80 |

The flag index is taken from the immediate argument passed to `0x72300` and `0x72410` in each matching command branch. The cost is the exact integer threshold compared against the balance and subtracted from it.

## Class selection

| Server command | Class selected | Class-state value | Cost |
|---|---|---:|---:|
| `zomtypechoose0` | Crasher | 1 | 20 |
| `zomtypechoose1` | Rusher | 2 | 20 |
| `zomtypechoose2` | Breeder | 3 | 20 |

These commands use the separate class/tier helpers rather than the ability ownership flags. The handler checks the tier/class state before applying the selection and prints class-specific success or rejection messages.

## Special command

`zomtypechoose99` enters a separate developer/type-management branch. It prints a developer-command message and manipulates the class/tier state and a special flag value. Its exact intended permission model and gameplay purpose are not yet established; it should not be exposed as a normal player ability without further tracing.

## Porting implications

- Preserve the command suffixes exactly; they do not equal the ability flag indices.
- Preserve the separate class-state system; class selection is not just another ability flag.
- The purchase handler's costs are server-side values. The client menu labels should be compared against these values before reproducing the UI.
- This mapping only covers purchase/ownership. The actual runtime effects (regeneration, stealth, shield, critical strike, commands, resurrection, etc.) still need their own server-side call-path analysis.


## Client-menu cost cross-check

The client DLL menu labels independently display the same costs recovered from the server purchase checks: the low-tier abilities (commands 10–32) are 30 GP; the higher-tier abilities (commands 40–62) are 80 GP; and all three class selections are 20 GP. The server balance values are the integer costs deducted by the purchase handler. This cross-check corrects the initial misread of the class-2 and high-tier ability branches: Mass Resurrection and Move Command each cost 80, and Breeder costs 20.


## Ability flag storage layout

The ability flags are stored as individual DWORDs in the player object. Helper 0x72300 reads them and helper 0x72410 sets them to 1. The mapping is compacted around the unused ID 9:

| Ability flag ID | Player object offset | Ability |
|---:|---:|---|
| 0 | +0x788 | Health Up |
| 1 | +0x78C | Armor Up |
| 2 | +0x790 | Acid Throw |
| 3 | +0x794 | Long Jump |
| 4 | +0x798 | Silent Walk |
| 5 | +0x79C | Ignore Armor |
| 6 | +0x7A0 | Ammo Up |
| 7 | +0x7A4 | Barnacles |
| 8 | +0x7A8 | Zombie Commands |
| 9 | — | No storage slot or helper case |
| 10 | +0x7AC | Regeneration |
| 11 | +0x7B0 | 30% damage from bullets |
| 12 | +0x7B4 | Shield |
| 13 | +0x7B8 | Frenzy |
| 14 | +0x7BC | Stealth |
| 15 | +0x7C0 | Critical Strike |
| 16 | +0x7C4 | Babycrab gun |
| 17 | +0x7C8 | Mass Resurrection |
| 18 | +0x7CC | Move Command |

The ID-9 gap is real: both helper functions jump directly from ID 8 to ID 10, and the player storage offsets likewise have no separate ID-9 field.

## Runtime-use cross-reference index

Beyond purchase handling, the following flag checks have been located in server code. This is an index of confirmed reads, not a claim that every effect is fully understood yet:

| Flag | Ability | Runtime check locations | Current observation |
|---:|---|---|---|
| 1 | Armor Up | 0x0CD5D, 0x0E7A0, 0x42490, 0x45F0D, 0x49CB0, 0x87E6D, 0x89A60 | Several periodic/player-state paths add to `pev` armor value when owned. |
| 2 | Acid Throw | 0x1AD11, direct field read near 0x76AAC | Dedicated acid-throw state machine; stores ammo/state/timers and invokes the ability update helper. |
| 5 | Ignore Armor | 0x0DF01, 0x0DF7C, 0x46AEA, 0x46B68, 0x46BB9 | Alters damage/armor arithmetic; exact formula still being traced. |
| 6 | Ammo Up | 0x441E6, direct field read near 0x799CA | Changes the ammo threshold used by the pickup/award path. |
| 7 | Barnacles | 0x0B857, direct field read near 0x79145 | Enables a target/action path through helper 0xA4540. |
| 8 | Zombie Commands | 0x95C20 | Enables the zombie chat-command parser and sets the command-state bit at +0x2C8. |
| 11 | 30% damage from bullets | direct field read near 0x73D02 | A dedicated runtime path reads this flag; full damage formula remains to be isolated. |
| 12 | Shield | direct field read near 0x72A23 | A separate shield/defense path reads the flag. |
| 14 | Stealth | direct field read near 0x725D0 | A dedicated accessor returns the stored flag; the runtime stealth effect is not yet identified. |
| 15 | Critical Strike | 0x1A0FF | Enters the critical-hit damage/effect path. |
| 16 | Babycrab gun | direct field read near 0x73271 | Player initialization/respawn path checks flag 16 and calls named-item helper 0x787A0 with `weapon_babycrab`; the weapon class is registered, but its firing path still needs to be traced. |
| 17 | Mass Resurrection | direct field read near 0x73383 | A resurrection path reads the flag. |
| 18 | Move Command | direct field read near 0x727AC | Enables the move-command handler. |

Flags 0, 3, 4, 10, 12, and 17 now have partial runtime evidence recorded below. Flag 13 (Frenzy) still lacks a confirmed effect path. Do not infer untraced effects from the menu names alone.


## Runtime effect details recovered in the current pass

### Mass Resurrection (flag 17)

The runtime branch at RVA 0x73380 requires flag 17, an active state at player +0x7F8, and the cooldown timestamp at +0x7E8 to have elapsed. It emits the ability sound, sets a pending activation marker at +0x808, and stores current global time +2.0 seconds at +0x7EC. The associated routine at RVA 0x73400 gathers up to 25 entities within a 512-unit sphere around the player. It filters candidates through virtual slots +0xA4 and +0x88; for candidates with a nonzero marker at entity +0x2C0, it invokes virtual slot 0 and clears that marker. The exact entity-class meaning of those virtual checks and the +0x2C0 marker still needs to be named, but this is the concrete server-side resurrection candidate loop.

### Move Command (flag 18)

The handler beginning at RVA 0x727A0 checks flag 18 and an additional player state at +0x7F8. It then uses the player's view/aim direction and a trace/target-selection path before calling a command helper. This is a server-side target-directed command feature, not merely a chat-menu label; the exact target filters and order semantics remain under analysis.

### Acid Throw (flag 2)

The runtime path around RVA 0x1AD11 checks flag 2 and maintains a dedicated ability state, ammunition/value at player +0x110, state byte at +0x58, and cooldown/timer fields. It calls the ability update helper with the current stored amount. The flag gates a real state machine rather than a one-time purchase effect.

### Babycrab gun (flag 16)

The player initialization/respawn path at RVA 0x73260 checks flag 16 and calls helper 0x787A0 with classname `weapon_babycrab`, granting the weapon. The same routine resets player movement/state, restores health from the player object's saved health field, and assigns armor according to the selected class. The server DLL also registers `monster_babycrab`; the decorated method `CBabyCrab::BabyLeapTouch` confirms the babycrab touch/leap behavior exists. The weapon's primary/secondary attack path remains to be mapped.


## Class selection and spawn statistics

The three class commands all cost 20 experience and use the separate class-state field at player +0x784. The class-state values are Crasher=1, Rusher=2, and Breeder=3. The purchase handler refuses the selection when a class state is already present.

The player initialization routine at RVA 0x73260 applies class-dependent armor values to `pev->armorvalue`:

- Crasher (class state 1): 100 armor.
- Rusher (class state 2): 60 armor.
- Breeder (class state 3): 80 armor.

The same routine restores `pev->health` from the saved player health field at +0x824 and resets movement/state. The Crasher purchase branch also adds 10.0 to the player's current health immediately after setting class state 1; the Rusher and Breeder purchase branches do not show the same immediate health increment in their selection paths. Max-health behavior beyond this immediate change is not yet established.


## Player-state update path at RVA 0x74510

The central player-state update routine at RVA 0x74510 reads several ability fields directly and applies these effects:

- **Health Up (flag 0):** sets `pev->max_health` to 45.0 when owned, versus 40.0 without the ability; current health is clamped against the resulting maximum.
- **Long Jump (flag 3) and Silent Walk (flag 4):** select movement-state values written to `pev + 0x250`. The branch depends on class state and the two ability flags; the exact semantic name of this entvars slot and the meaning of each mode value remain unresolved.
- **Regeneration (flag 10):** when the timer at player +0x7D4 expires and current health is below `pev->max_health`, adds 1.0 health and schedules the next tick 10.0 seconds later.
- **Mass Resurrection (flag 17):** the player-state update path checks its active state and cooldown, then calls the entity-scan routine at RVA 0x73400 and resets its pending marker/cooldown state.
- **Shield (flag 12):** requires the ability flag, an active state at +0x7F8, an elapsed timer at +0x830, and the toggle/state byte at +0x834. On activation it emits the associated sounds and updates a short timer at +0x27C; a nearby-entity visual/effect loop follows in the same update routine.

### Ammo Up (flag 6)

The ammo award/pickup path around RVA 0x441E6 changes its threshold from 1 to 5 when flag 6 is owned. This is a fivefold pickup/award threshold in that path; the separate maximum-ammo handling still needs to be checked before calling it a universal ammo-capacity multiplier.

### Bullet-damage ability (flag 11)

The damage routine around RVA 0x73D02 selects a 0.15 damage scale when flag 11 is owned and the incoming damage-type mask includes bit 0x2; the alternate path uses 0.5. This is the raw multiplier observed in the branch. The menu's “30% damage from bullets” wording does not match these literal intermediate multipliers one-to-one, so the surrounding armor/health calculation must be retained when porting it.


### Armor Up (flag 1)

The periodic armor-update path around RVA 0x0CD5D checks flag 1 before updating `pev->armorvalue` at offset +0x1BC. When owned, it adds an extra 1.0 armor on top of the path's normal +2.0 increment, then calls the player's armor-update virtual method at slot +0x30. The same routine maintains timer/counter fields around player +0x348 through +0x354; the exact tick cadence depends on those timers and has not been reduced to a single fixed interval yet.


### Ignore Armor (flag 5)

The damage path around RVA 0x0DEA0 checks flag 5 on the player object associated with the relevant entity. For the first matching damage-bit group (`damageBits & 0x86`), absence of the flag subtracts 20.0 from the pending damage; for the second group (`damageBits & 0xC6`), absence of the flag multiplies pending damage by 0.5. When flag 5 is present, those reductions are skipped. The routine then forwards the adjusted damage through the common damage application helper. This is an offensive armor-bypass effect, not a defensive damage-resistance effect.


### Critical Strike (flag 15)

The attack/damage path around RVA 0x1A0FF checks flag 15 on the attacking player. The critical branch also requires the target to pass its virtual-method/state checks and the target's enemy handle to resolve to the same player. When accepted, it replaces the pending damage amount with the target's current health value; if the attacker has class-state value 1 (Crasher), that amount is doubled. It selects one of the three existing zombie claw-strike sounds at random and writes 0x80 to the player's +0x2D4 effect/state field before continuing through the common damage path. The surrounding condition-bit gate is preserved; this is not a universal always-on damage multiplier.


### Long Jump (flag 3)

The jump-input hook around RVA 0x75F6C checks flag 3, the player's jump-button state, and a cooldown timestamp at player +0x7D0. When eligible it invokes the player-state update routine at RVA 0x74510 with mode 3 and emits the associated jump sound. In that update routine, when the movement-state value at `pev + 0x250` equals 6 and flag 3 is owned, `pev->gravity` is clamped to 0.7. The special movement-state transition and cooldown are part of the ability; do not implement it as merely increasing the normal jump impulse.

### Silent Walk (flag 4)

The movement/noise helper around RVA 0x77150 checks flag 4 while constructing an output condition/mask. When flag 4 is absent (and the player's secondary state at +0x10 is clear), it ORs bit 0x4 into the output mask; when Silent Walk is owned, that bit is not added. This is consistent with suppressing the associated movement/noise alert, although the exact consumer of that output bit is still being traced.


### Barnacles (flag 7)

The interaction method at RVA 0x0B840 checks flag 7 on the player and requires a valid target argument with its state field at +0x10 clear. It then calls helper 0xA4540. That helper validates the interaction, sets a class-dependent bit in the player's `pev->weapons` mask, loads the corresponding pair of model indices into the Barnacle entity, and—when the interaction succeeds—plays the associated sound and invokes the entity's virtual effect method at slot +0x160. This is a genuine Barnacle-style entity interaction path, not just the ownership notification emitted during player initialization.


### Move Command (flag 18)

The command handler at RVA 0x727A0 checks flag 18 and an active command state at player +0x7F8. It obtains the player's view direction, traces a 1024-unit aim ray, then searches up to 25 entities within a 512-unit sphere around the player. Candidates must pass virtual slot +0xA4 and return class/type value 8 from virtual slot +0x20; a second trace checks visibility/alignment against the aimed point. For each accepted candidate, it calls helper 0x73EC0 with the traced destination. That helper validates a local route and forwards the destination into the monster movement/route helper at RVA 0x57710. This confirms that Move Command orders nearby eligible zombie entities to move toward the point under the player's crosshair.


The grouped reads of flags 13–18 around RVA 0x79CC6 are part of a status-code builder: it combines several owned-ability flags and writes a compact selection value to player +0x83C. These reads alone do not prove the Frenzy or other high-tier effects. The runtime effect of Frenzy (flag 13) remains unresolved.


## Status-message path and abilities with no confirmed server effect

The grouped flag scan around RVA 0x79BA4–0x79E13 is a status synchronization routine. It derives two compact status values at player +0x838 and +0x83C from combinations of owned flags, then sends those values with the player's class state and another player status field through the engine user-message writer. These reads are therefore not proof of gameplay effects.

A complete cross-reference search of the player ability slots found no separate server gameplay consumer for flags 13 (Frenzy) or 14 (Stealth): outside the generic ownership helpers, their only reads are in the status-code builder; the Stealth accessor at 0x725D0 is called from the purchase/status path. Flag 16 (Babycrab gun) is checked during player initialization/respawn to display its ownership message, but no projectile/fire path was found. These three purchases exist in the menu and ownership system, but their actual server effects are not implemented or are supplied by code outside this server DLL. Do not assume the menu description proves a working effect.


### Weapon grants and class evidence

The named-item helper at RVA 0x787A0 creates the requested entity by classname, spawns it, marks it for player ownership, and adds it to the player. This confirms the two ability unlocks are actual weapon grants:

- Barnacles (flag 7): the player initialization path grants `weapon_barnaclegun`. The server DLL contains `CBarnacleGun::ShootAgain`, `CBarnacle::BarnacleThink`, `CBarnacle::WaitTillDead`, `monster_barnacle`, and `barnaclespit` symbols/classnames.
- Babycrab gun (flag 16): the player initialization path grants `weapon_babycrab`. The server DLL contains `monster_babycrab` and `CBabyCrab::BabyLeapTouch`.

The exact firing/think call chains for these weapons remain to be recovered; the presence of the classnames and methods means they must not be treated as unimplemented abilities.


### Babycrab gun (flag 16): weapon grant and projectile spawn

The player initialization path at RVA 0x73260 calls the named-item helper 0x787A0 with `weapon_babycrab` when flag 16 is set. The weapon fire path around RVA 0x09BF3 creates `monster_babycrab` through entity-creation helper 0x19270, positions it using the player's view/aim vector, assigns the launch vector, decrements the weapon's ammo count, updates its attack timers, and invokes the weapon's follow-up virtual method. The spawned entity has its own custom initialization path around RVA 0x0FCC0: it marks a high spawnflag, sets the inherited `m_afMemory` high bit under the corresponding state branch, and chooses a random `m_flDiviation` delay (short or long interval depending on whether that memory bit was already set). The decorated server method `CBabyCrab::BabyLeapTouch` is the touch/leap callback for the spawned creature.

This confirms Babycrab gun is a real projectile/creature-spawning weapon. Its exact ammo defaults, launch-speed constants, and the complete BabyLeapTouch damage/attachment behavior remain to be mapped.
