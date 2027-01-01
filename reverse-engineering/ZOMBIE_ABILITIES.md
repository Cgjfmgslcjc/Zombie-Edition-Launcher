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
