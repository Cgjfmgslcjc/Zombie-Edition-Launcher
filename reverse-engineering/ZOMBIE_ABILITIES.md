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
| 14 | Stealth | direct field read near 0x725D0 | A dedicated accessor returns the stored flag. |
| 15 | Critical Strike | 0x1A0FF | Enters the critical-hit damage/effect path. |
| 16 | Babycrab gun | direct field read near 0x73271 | A dedicated projectile/ability path reads the flag. |
| 17 | Mass Resurrection | direct field read near 0x73383 | A resurrection path reads the flag. |
| 18 | Move Command | direct field read near 0x727AC | Enables the move-command handler. |

Flags 0, 3, 4, 10, and 13 have not yet been tied to a complete runtime call path in this pass. Their purchase and storage are confirmed; do not infer their effects from the menu names alone.
