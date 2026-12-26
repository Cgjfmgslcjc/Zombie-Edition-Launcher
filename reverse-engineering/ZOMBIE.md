# Normal Zombie Reverse-Engineering Notes

Source binary:
- `zombie/dlls/hl.dll` from the user's `ZombieEd11.rar`.
- PE32 i386, image base `0x10000000`.
- This document records static disassembly findings only. No runtime behavior has been tested yet.

## Class identity and vtable

The normal Zombie class is identified by its Spawn/Precache code and the model `models/zombie.mdl`.

- Vtable VA: `0x100D0C20`.
- Vtable slot 0 / Spawn: RVA `0xA96A0`.
- Vtable slot 1 / Precache: RVA `0xA98D0`.
- Vtable slot 91 / HandleAnimEvent: RVA `0xA8A30`.
- Vtable slot 92 / RunTask: RVA `0xA8B60`.
- Vtable slot 93 / GetScheduleOfType: RVA `0xA9B90`.
- Vtable slot 94 / GetSchedule: RVA `0xA9C30`.

The slot numbers follow the same virtual-method ordering already used for the Fast Zombie analysis. The class has a separate vtable from Fast Zombie's table at `0x100C078C`.

## Spawn — RVA 0xA96A0

Observed setup:

| Property | Value |
|---|---|
| Model | `models/zombie.mdl` |
| Hull mins | `(-16, -16, 0)` |
| Hull maxs | `(16, 16, 72)` |
| `pev->solid` | 3 (`SOLID_SLIDEBOX`) |
| `pev->movetype` | 4 (`MOVETYPE_STEP`) |
| `m_bloodColor` | `0xC3` (`BLOOD_COLOR_GREEN`) |
| `pev->health` | skill global at `0x100F6368` |
| Custom capability/state value | `this+0x278 = 0x340` (retain raw until member identity is verified) |
| Raw ideal-activity value | `this+0x184 = 0x4E` |
| Think callback | `0xA97F0` |

Spawn calls the class Precache virtual first, sets the model and hull, establishes movement/solid/blood settings, initializes its custom fields, invokes virtual slot `+0x124`, and installs its think callback. The precise symbolic identity of slot `+0x124` and the raw custom fields are not assigned yet.

### Skill values

The skill-cvar initialization function at RVA `0x38C17` binds:
- `0x100F6368` <- `sk_zombie_health`
- `0x100F636C` <- `sk_zombie_dmg_one_slash`
- `0x100F6370` <- `sk_zombie_dmg_both_slash`

The archived `zombie/skill.cfg` contains:

| Skill level | Health | One slash | Both slashes |
|---:|---:|---:|---:|
| 1 | 80 | 15 | 30 |
| 2 | 60 | 12 | 25 |
| 3 | 50 | 10 | 20 |

These are the configured values; Spawn reads the health cvar, while the custom attack tasks read the corresponding slash-damage cvars.

## Precache — RVA 0xA98D0

Precache sets up `models/zombie.mdl` and iterates the following sound-pointer table:

- `zombie/claw_strike1.wav`
- `zombie/claw_strike2.wav`
- `zombie/claw_strike3.wav`
- `zombie/claw_miss1.wav`
- `zombie/claw_miss2.wav`
- `zombie/zo_attack1.wav`
- `zombie/zo_attack2.wav`
- `zombie/zo_idle1.wav` through `zo_idle4.wav`
- `zombie/zo_alert10.wav`, `zo_alert20.wav`, `zo_alert30.wav`
- `zombie/zo_pain1.wav`, `zombie/zo_pain2.wav`
- `zombie/zo_nade_attack1.wav`, `zo_nade_attack2.wav`
- `zombie/zo_nade_idle1.wav` through `zo_nade_idle4.wav`
- `zombie/zo_nade_alert10.wav`, `zo_nade_alert20.wav`, `zo_nade_alert30.wav`
- `zombie/zo_nade_pain1.wav`, `zo_nade_pain2.wav`
- `zombie/zombie_nade_arm1.wav`, `zombie_nade_arm2.wav`, `zombie_nade_arm3.wav`

The `zo_nade_*` sounds indicate an additional grenade/armed animation or behavior path, but its gameplay meaning is not yet established.

## Custom schedules

The class registers five named schedules in its schedule-name lookup:

| Name | Descriptor VA | Task count |
|---|---:|---:|
| `RiseAndFall` | `0x100EF890` | 5 |
| `Follow` | `0x100EF8B8` | 2 |
| `FaceTarget` | `0x100EF8F0` | 4 |
| `ZoIdleStand` | `0x100EF920` | 3 |
| `ZombieVictoryDance` | `0x100EF9A8` | 14 |

Raw task arrays (task ID, data):

```text
RiseAndFall:
  (0x56, 0)
  (0x3f, 38)
  (0x01, 2)
  (0x3a, 1)
  (0x3f, 38)

Follow:
  (0x07, 128)
  (0x3c, 15)

FaceTarget:
  (0x3b, 1)
  (0x22, 0)
  (0x3b, 1)
  (0x3c, 16)

ZoIdleStand:
  (0x56, 0)
  (0x3b, 1)
  (0x01, 2)

ZombieVictoryDance:
  (0x56, 0)
  (0x3d, 0)
  (0x01, 0.2)
  (0x00, 0)
  (0x14, 0)
  (0x5b, 0)
  (0x1f, 0)
  (0x3f, 17)
  (0x3f, 65)
  (0x3f, 65)
  (0x3f, 65)
  (0x3f, 65)
  (0x3f, 65)
  (0x3f, 19)
```

Task IDs remain raw; do not map them to current portable SDK enums without checking the original base StartTask/RunTask dispatch.

## GetScheduleOfType — RVA 0xA9B90

The override handles schedule types 14 through 43 using a 30-byte dispatch map:

| Schedule type | Result |
|---:|---|
| 14 | `ZombieVictoryDance` |
| 15 | `FaceTarget` (after invoking the base schedule-type lookup helper) |
| 16 | `Follow` |
| 17–42 | Base implementation |
| 43 | Returns `ZoIdleStand` if the base lookup returns that descriptor; otherwise `ZombieVictoryDance` |
| Outside 14–43 | Base implementation |

The separate name-based resolver is at RVA `0xA9A30`; it searches the five custom descriptors by `Schedule_t::pName` and falls back to the common schedule-name lookup.

## StartTask and RunTask

### StartTask — RVA 0xA9260

The override dispatches raw task IDs 1–11. The observed jump-table targets are:

| Task ID | Target RVA | Current evidence |
|---:|---:|---|
| 1 | `0xA927E` | One-slash attack; uses `sk_zombie_dmg_one_slash`, 70-unit hull attack, hit reaction/knockback |
| 2 | `0xA93B0` | Second one-slash variant; same damage cvar and 70-unit hull attack, opposite punch-angle direction |
| 3 | `0xA9460` | Both-slashes attack; uses `sk_zombie_dmg_both_slash`, 70-unit hull attack, hit reaction/knockback and attack sound selection |
| 4 | Base StartTask | Delegates to RVA `0x5AB50` |
| 5 | `0xA95E3` | Health/target-position related custom operation; exact gameplay meaning not yet identified |
| 6–9 | Base StartTask | Delegate to RVA `0x5AB50` |
| 10 | `0xA95AB` | Sets `this+0x35C = 1.0`, then calls helper `0xA91C0` |
| 11 | `0xA95CF` | Calls virtual slot `+0x198` with argument 1; exact task purpose not yet identified |

The one-slash tasks convert the selected skill damage float to an integer using helper `0xAA320`, then call the monster hull-attack helper at RVA `0x219C0` with range 70 and `DMG_SLASH = 4`. If the victim has `FL_MONSTER | FL_CLIENT`, the code applies punch-angle and velocity effects. The exact skill-data vector used for knockback remains to be mapped.

Task 3 follows the same 70-unit hull-attack pattern with the both-slashes damage cvar and selects attack sound variants. Its full event/animation relationship remains under analysis.

### RunTask — RVA 0xA8B60

The override only special-cases raw task ID `0x26` by routing it to helper `0x94450`; other tasks use the common task runner path. The exact symbolic identity of task `0x26` and helper behavior remain unresolved.

## Outstanding work

1. Map the normal Zombie's `HandleAnimEvent` at RVA `0xA8A30`, especially event `0x4E` and the `zo_nade_*` sounds.
2. Fully identify the custom task IDs 5, 10, and 11 and the helper `0xA91C0`.
3. Map the five named schedules' raw task IDs against the original base task dispatch.
4. Finish `GetSchedule` state/condition logic at RVA `0xA9C30`.
5. Trace the think callback at RVA `0xA97F0` and its related helpers.
6. Implement the class in native ARM64 C++ only after its behavior is mapped.
