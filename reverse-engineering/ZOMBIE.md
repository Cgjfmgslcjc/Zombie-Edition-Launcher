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


## HandleAnimEvent — RVA 0xA8A30: event 0x4E and event 0

The handler first calls helper `0x940C0` with the event structure.

### Event 0x4E

When `pEvent->event == 0x4E`:
- Checks custom state `this+0x348`.
- If that field is zero, calls `0x57E0(this, 1, 4)` and
  `0x5810(this, 2)`.
- Calls helpers `0xA8370` and `0xA9F30`.
- Delegates to base `CBaseMonster::HandleAnimEvent` at RVA
  `0x853F0`.

The event ID and its special handling are confirmed. Its exact model
event label and gameplay name are not yet known. The associated
`zo_nade_*` / `zombie_nade_arm*` sounds make a grenade/arming
animation a plausible lead, but that interpretation is not yet proven.

### Event 0

When the event value is zero, the handler:
1. Calls helper `0xA05D0` with `pev->angles`.
2. Reads three floats from the skill-data structure at
   `0x100F1954 + 0x28`, `+0x2C`, and `+0x30`, scaling them by
   the constant at `0x100BA850`.
3. Builds a candidate point by subtracting that vector from the
   stored vector `this+0x25C..0x264`.
4. Calls custom route helper `0x58A90` with that point.
5. If route initialization succeeds and the task-failed condition is
   clear, marks the current task complete (`this+0x194 = 4`);
   otherwise sets `COND_TASK_FAILED` (`0x40000000`).

This is a route/task transition driven by animation event value zero.
Do not assign a symbolic event name until the model event table is
inspected.

## Initial think callback — RVA 0xA97F0

Spawn installs this callback for the first think. It:

1. Sets `pev->nextthink = gpGlobals->time + 0.1`.
2. Reads `pev->body` and dispatches body values 1–4 through helper
   `0x57E0` to configure model bodygroups/related state.
3. For body value 3, sets `this+0x354 = 1`.
4. Calls virtual slot `+0x198` with the extra stack value 24.
   As with the Fast Zombie class, the callee's method body must be
   checked before treating that extra value as a schedule argument.
5. Sets the next think time to `gpGlobals->time + 1.0`.
6. Calls helper `0xA9A60` to initialize the class's sound/member
   pointer tables.
7. Replaces its think callback with common AI think RVA `0x59DA0`
   and calls helper `0x95D50`.

The initial callback is therefore a one-time body/state initialization
stage before handing control to the common monster AI think loop.

## Normal Zombie attack damage and reaction details

The custom StartTask branches confirm the following:

- Task 1 and task 2 both call the monster hull-attack helper at RVA
  `0x219C0` with a 70-unit range and `DMG_SLASH`.
- They use `sk_zombie_dmg_one_slash`, converted from float to integer
  by `0xAA320`.
- For a victim with `FL_MONSTER | FL_CLIENT`, both apply
  `punchangle.x = 5`; task 1 sets `punchangle.z = -18`, while
  task 2 sets `punchangle.z = +18`.
- Their knockback vector uses skill-data components at offsets
  `+0x40`, `+0x44`, and `+0x48), scaled by the float at
  `0x100BA4AC). The vector's semantic field names are not yet
  identified.
- Task 3 uses `sk_zombie_dmg_both_slash`, the same 70-unit hull
  attack and `DMG_SLASH`, applies `punchangle.x = 5`, and builds
  its victim velocity change from skill-data components
  `+0x28`, `+0x2C`, and `+0x30), scaled by
  `0x100BAD44`. It also chooses from the zombie attack sound tables.

These are separate attack paths and should remain separate in a native
implementation; do not collapse the two one-slash variants into one
attack without preserving their opposite lateral punch reactions.


## Headcrab throw path — helper RVA 0xA9F30

The special event path calls helper `0xA9F30`. Its behavior is now
identified from the entity classname passed to the engine:

1. Return immediately if `this+0x348` is already nonzero.
2. Set `this+0x348 = 1` and clear `this+0x2C0`.
3. Read the Zombie's origin and build a spawn point just above/
   forward of the Zombie.
4. Create an entity with classname `monster_headcrab`.
5. Generate a launch velocity using three engine random-float calls:
   - X component: 200–300;
   - Y component: -100–100;
   - Z component: -100–100.
6. Copy the generated vector to the new entity's `pev->velocity`.

This establishes a one-shot headcrab launch action. The guard at
`this+0x348` prevents the same Zombie from repeatedly spawning
headcrabs through this path. The animation event's precise model-side
label is still unknown, but the runtime effect is confirmed.

The preceding helper `0xA8370` prepares an additional custom entity/
effect from a skill-data-derived vector and sets `this+0x35C` to
`0xC0000000` after success. Its constructed object's exact class
and purpose are still unresolved; do not merge it with the confirmed
`monster_headcrab` creation in `0xA9F30`.

## Nade-mode attack sound selection

The sound helper at RVA `0xA9120` selects between two attack sound
tables according to `this+0x354`:

- `this+0x354 != 0`: choose from
  `zombie/zo_nade_attack1.wav` and
  `zombie/zo_nade_attack2.wav`.
- `this+0x354 == 0`: choose from
  `zombie/zo_attack1.wav` and
  `zombie/zo_attack2.wav`.

The sound helper at RVA `0xA91C0` selects from
`zombie/zombie_nade_arm1.wav` through
`zombie_nade_arm3.wav`. StartTask task 10 sets
`this+0x35C = 1.0` and calls this helper, linking that task to the
nade-arming sound path.

This confirms that the normal Zombie has a distinct nade-mode attack
sound set. The exact gameplay meaning of the `+0x354` mode flag and
the full sequence leading into it are still being traced.


### Correction: thrown headcrab launch vector component ordering

The headcrab spawn point is now confirmed more precisely:
- X and Y are copied from the Zombie's origin.
- Z is the Zombie's origin Z plus `65.0` units
  (float at `0x100D0E50`).

The three calls to engine `pfnRandomFloat` use ranges:
- one component: 200.0 to 300.0;
- two components: -100.0 to 100.0 each.

The values are assembled into the new headcrab's `pev->velocity`.
The exact component-to-range ordering is left unresolved because the
stack-local data is reused during the final vector copy; do not encode
the earlier provisional X/Y/Z ordering as fact.

### Nade-mode flag origin

The initial think callback sets `this+0x354 = 1` when
`pev->body == 3`. The attack sound selector `0xA9120` then chooses
the `zo_nade_attack*` table rather than the normal `zo_attack*`
table. This links body value 3 to the class's nade-mode sound state.
The model body's visual meaning and whether all body-3 instances
always use the headcrab throw event still need confirmation.


## 69. Resolve custom StartTask IDs 5, 10, and 11

The StartTask dispatch at RVA `0xA9260` has three additional
custom branches. Their effects are now more clearly mapped.

### Task 5 — incremental self-heal plus visual effect

Task ID 5 dispatches to RVA `0xA95E3`.

- Reads `pev->health` at offset `+0x160`.
- Compares it with `pev->max_health` at offset `+0x1B0`.
- If current health is below max health, adds the float at
  `0x100BAD54`, which is exactly `2.0`.
- It then builds an effect position relative to the Zombie's origin:
  - X is copied from origin X.
  - Y is origin Y minus the constant at `0x100BA4B0` (6.0).
  - Z is origin Z plus the constant at `0x100BA4B4` (12.0).
- Calls the engine temporary-effect entry with value `0xF7`
  (the Zombie's green blood color) and a 20.0 parameter, then
  invokes helper `0xA35C0`.

This confirms task 5 is a small self-heal operation, capped by
`pev->max_health`, accompanied by a green-blood-colored effect.
The exact temporary-entity/effect name and helper `0xA35C0`'s
additional visual/audio role are not assigned yet.

### Task 10 — enter grenade-arming state and play its sound

Task ID 10 dispatches to RVA `0xA95AB`.

1. Calls helper `0x57E0(this, 2, 1)` to change the model/body
   state.
2. Sets `this+0x35C = 1.0`.
3. Calls helper `0xA91C0`.

Helper `0xA91C0` chooses a random sample from
`zombie/zombie_nade_arm1.wav` through
`zombie/zombie_nade_arm3.wav`. The state value and sound path
together identify this as the grenade-arming transition. The later
headcrab/throw action is a separate event path and should not be
assumed to be identical to this arming task.

### Task 11 — request the Zombie's activity-specific sentence

Task ID 11 dispatches to RVA `0xA95CF` and calls virtual byte offset
`+0x198` with argument 1.

For this class, that virtual slot is RVA `0xA86D0`. It dispatches
the input value through an activity/sentence selection table and
chooses Zombie-specific sentence group strings based on the current
custom state. Confirmed strings in its branches include:

- `run_limp_left`
- `run_limp_right`
- `run_grenade`
- `limp_leg_run`

The selected group is passed to the common sentence playback helper
at RVA `0x5470`. This is not a generic schedule transition; it is
the Zombie's custom activity-associated vocal/sentence selection
path. The full mapping of all selector values to sentence groups
remains to be extracted.

## 70. Normal Zombie special-state behavior now established

The combined findings establish these distinct state paths:

- **Nade mode:** `this+0x354` selects the `zo_nade_attack*`
  sound table instead of the normal `zo_attack*` table.
- **Arming:** StartTask 10 changes the body/state through
  `0x57E0`, sets `this+0x35C = 1.0`, and plays a random
  `zombie_nade_arm*` sample.
- **Headcrab launch:** animation event `0x4E` can create one
  `monster_headcrab` above the Zombie and assign it a randomized
  launch velocity. A per-instance guard prevents repeated creation.
- **Self-heal:** StartTask 5 restores 2 health points per execution,
  never exceeding `pev->max_health`, and emits a green-blood-colored
  effect.
- **Activity sentence:** StartTask 11 requests the custom
  activity/sentence selector, which includes grenade-running and
  limp-running sentence groups.

These are separate code paths. Their relationship in the original
gameplay schedule still needs to be traced before implementing them
as one unified state machine.


## 71. GetSchedule: confirmed kill sentence and combat-state branch

The GetSchedule override at RVA `0xA9C30` has a special speech
branch before its monster-state dispatch.

### Kill sentence

When condition bit `0x00100000` is set and helper
`0x94E90` returns true, the class invokes virtual slot
`+0x188` with:

- sentence group: `ZOM_KILL` (string VA `0x100EFB64`);
- duration: 4.0;
- volume: 1.0;
- attenuation: 0.8.

The argument shape and string establish this as a
`CBaseMonster::PlaySentence`-style call. This is a Zombie-specific
kill reaction, not a schedule transition.

### Monster state 2

When `m_MonsterState == 2`, the override checks condition bits:
- `0x00100000` must be clear;
- `0x00010000` must be set;
- `0x00000100` must be set.

If all three conditions hold, it requests schedule type
`0x11` through virtual slot `+0x174`. Otherwise it delegates
to the base schedule selection at RVA `0x866C0`.

The numeric schedule type is retained because its symbolic
interpretation must be checked against this exact original build's
schedule enum.

### Enemy/target branch for monster states 1 and 3

For `m_MonsterState == 1` or `3`, the override examines the
enemy/target handles at `this+0x100` and `this+0x114`.

- If the first handle is valid, it resolves the entity and calls
  virtual methods at byte offsets `+0x9C` and `+0x88` on it.
- If the second method returns false, it invokes this Zombie's
  virtual slot `+0x218` with argument 0, then falls back to the
  base schedule selector.
- If the target passes those checks, condition bit
  `0x10000000` selects schedule type `0x2F`; otherwise it
  selects type `0x0F`.
- If the first handle path does not yield a target, the override
  checks the second handle. A valid target that passes its checks
  selects type `0x2E` when bit `0x10000000` is set.
- The remaining state-1 path calls helper `0x95970`, checks
  that `m_MonsterState` is still 1 and that condition mask
  `0x00230010` is clear, then requires all three components of
  `pev->view_ofs` to be nonzero before calling helper
  `0xA8B80`. Otherwise it falls back to base GetSchedule.

The exact semantic names of the custom target handles and the
virtual target predicates are not assigned here; the branch conditions
and requested schedule types are directly visible in the binary.


## 72. Victory-dance schedule task sequence and event handoff

The 14-entry `ZombieVictoryDance` schedule is not a single animation
task. Its raw sequence is:

| Index | Task | Data |
|---:|---:|---:|
| 0 | `0x56` | 0 |
| 1 | `0x3d` | 0 |
| 2 | `0x01` | 0.2 |
| 3 | `0x00` | 0 |
| 4 | `0x14` | 0 |
| 5 | `0x5b` | 0 |
| 6 | `0x1f` | 0 |
| 7 | `0x3f` | 17 |
| 8–12 | `0x3f` | 65 (five repetitions) |
| 13 | `0x3f` | 19 |

The schedule begins by resetting custom movement state, sets its
failure schedule override to type 0, waits 0.2 seconds, then executes
the remaining common/custom task sequence. Tasks 0x3f with data 17,
65, and 19 set the corresponding raw ideal-activity values through
the base StartTask dispatcher. Do not assign activity names until
checked against this DLL's exact activity enum.

The repeated activity 65 entries are intentional and are stored as
five separate task records; do not collapse them into one if exact
schedule timing/task-completion behavior is required.

## 73. Special entity/effect helper 0xA8370

The helper called from animation event 0x4E has been narrowed down.

It:
1. Reads the skill-data vector at `0x100F1954 + 0x28..0x30`.
2. Scales it using the float constant at `0x100BA850`.
3. Combines it with the Zombie's current origin and orientation.
4. Calls the engine entity factory with a classname pointer from
   the Zombie-specific string/data region.
5. On successful creation, initializes the entity's origin/angles
   and sets `this+0x35C = 0xC0000000`.
6. Returns success/failure to the event handler.

The exact classname pointer resolves to a data entry that must be
checked against the entity-string table before assigning a symbolic
name. The helper is therefore confirmed as an entity creation path,
but its created class is intentionally left unnamed pending that
string cross-reference.

This is separate from helper `0xA9F30`, which definitively creates
`monster_headcrab`.

## 74. Targeted follow-up: schedule selection helper 0xA8B80

The call from GetSchedule's state-1 path to helper `0xA8B80`
occurs only after:
- monster state remains 1;
- condition mask `0x00230010` is clear;
- all three `pev->view_ofs` components are nonzero.

The helper then reads the stored target vector at `this+0x25c`
and derives a schedule/turn decision from the vector and current
angles. This vector is distinct from Fast Zombie's similarly-offset
field: member offsets are class-specific and must not be shared by
assumption.

The exact returned schedule type is still being mapped. Do not infer
that this helper is a jump handler merely because the Fast Zombie
class uses a vector at the same offset.


## 75. Critical correction: helper 0xA8370 does not create an entity

A full instruction-level re-read of RVA `0xA8370` invalidates the
provisional statement in section 73 that this helper calls the engine
entity factory. It does not pass a classname to an entity factory and
does not directly create an entity.

Its actual behavior:

1. Abort if `this+0x35c` equals either `-1.0f` or
   `-2.0f`.
2. Check the class state through helper `0x5810`; one state must
   return true and the other must equal 3.
3. Obtain the Zombie's angle basis from `pev + 0x50) via helper
   `0xA05D0`.
4. Build a destination vector using skill-data vectors at
   `0x100F1954 + 0x28`, `+0x34`, and `+0x40`, with
   multipliers 17.0, 6.0 and 3.0 respectively.
5. Combine the transformed offset with the entity's current origin
   using vector add/subtract helpers.
6. Call route initializer `0x58A90` with the resulting destination.
7. On success, set `this+0x358 = 1` and call
   `0x57710(this, 3, 3.0, &destination)` to start custom route
   mode 3.
8. If route startup fails, clear route state via `0x574F0`,
   refresh ideal activity through vtable slot `+0x154`, and call
   vtable slot `+0x198` with argument 30.
9. Choose a random integer from 5 through 20, add it to global time,
   and store the resulting deadline at `this+0x340`.
   Copy the current global skill value into `this+0x344`.
10. Call the local no-op helper `0xA8D20`.

This is a destination-based movement/route behavior with a randomized
5–20 second deadline, not an entity-spawning helper. The exact
gameplay name for route mode 3 is still unknown.

## 76. Helper 0xA8B80 — target-relative route movement

The state-1 GetSchedule path's helper RVA `0xA8B80` is also a route
operation, not a jump handler.

Preconditions:
- Unless both `this+0x34c == 1` and `this+0x350 == 1`,
  the current custom time at `this+0x340` must be later than the
  global time.
- The method obtains the Zombie's angle basis from `pev+0x50`.
- It performs an engine movement/ground check using the entity's
  current position and a vertical test span from -180 to +180 units.
- It obtains a direction/position vector through the engine trace
  callback and scales the returned components by the float at
  `0x100BA4AC`.
- It adds the scaled vector to the Zombie's origin and validates the
  destination with helper `0x58A90`.

On successful route validation:
- sets `this+0x358 = 1`;
- calls `0x57710(this, 3, 3.0, &destination)`;
- if route initialization fails, clears route state, refreshes
  ideal activity and requests virtual slot `+0x198` with argument 30;
- schedules the next attempt at current time plus a random integer
  from 5 to 20 seconds;
- stores the current global skill value in `this+0x344`.

If route validation fails, it instead schedules a shorter retry by
adding the double constant at `0x100BA4D8` to global time and
stores that result in `this+0x340`.

The helper therefore periodically derives and attempts a new
target-relative destination route. Its exact AI behavior label and
the semantic identity of fields `+0x34c`, `+0x350`, `+0x358`
remain unresolved.


## 77. Correct the interpretation of ZombieVictoryDance activity values

The activity enum in the matching HLSDK activity table is zero-based.
Relevant values are:
- 17 = `ACT_CROUCH`
- 19 = `ACT_STAND`
- 65 = `ACT_VICTORY_DANCE`

However, the schedule stores these values as the `flData` of raw
task `0x3f`. The task's exact handler semantics in this particular
DLL have not yet been reconciled with the schedule dispatcher. It is
therefore **not** safe to claim that the values directly set
`m_IdealActivity` merely because they numerically match Activity IDs.

Keep the schedule's task records literal:
- one `(0x3f, 17)`;
- five repeated `(0x3f, 65)`;
- one `(0x3f, 19)`.

The numeric coincidence with ACT_CROUCH, ACT_VICTORY_DANCE and
ACT_STAND is a lead for the next handler trace, not a confirmed
mapping.

Likewise, raw task `0x14` numerically matches
`TASK_STRAFE_PATH` in the portable SDK header, but its original
binary handler must be identified before assigning that symbolic
name. The task table is version-specific and this DLL contains custom
task extensions.


## 78. Correct raw schedule-task IDs using the SDK task enum

A task-enum audit against `FWGS/hlsdk-portable/dlls/schedule.h`
reveals that several earlier interpretations of the Zombie schedules
were wrong. The following numeric correspondences are confirmed by
the portable SDK enum ordering, but their exact runtime dispatch in
this particular DLL must still be reconciled with its task runner.

| Raw ID | SDK task enum | Meaning |
|---:|---|---|
| `0x00` | `TASK_INVALID` | Invalid/placeholder task |
| `0x01` | `TASK_WAIT` | Wait for supplied duration |
| `0x07` | `TASK_MOVE_TO_TARGET_RANGE` | Move to target range |
| `0x13` | `TASK_WALK_PATH` | Walk current path |
| `0x14` | `TASK_STRAFE_PATH` | Strafe along current path |
| `0x1f` | `TASK_FACE_HINTNODE` | Face hint node |
| `0x22` | `TASK_RANGE_ATTACK1` | Range attack 1 |
| `0x24` | `TASK_MELEE_ATTACK1` | Melee attack 1 |
| `0x26` | `TASK_RELOAD` | Reload |
| `0x3a` | `TASK_SET_SCHEDULE` | Set schedule |
| `0x3b` | `TASK_SET_FAIL_SCHEDULE` | Set failure schedule |
| `0x3c` | `TASK_CLEAR_FAIL_SCHEDULE` | Clear failure schedule |
| `0x3d` | `TASK_PLAY_SEQUENCE` | Play sequence |
| `0x3e` | `TASK_PLAY_SEQUENCE_FACE_ENEMY` | Play sequence facing enemy |
| `0x3f` | `TASK_PLAY_SEQUENCE_FACE_TARGET` | Play sequence facing target |
| `0x47` | `TASK_FIND_NODE_COVER_FROM_ENEMY` | Find node cover from enemy |
| `0x49` | `TASK_FIND_FAR_NODE_COVER_FROM_ENEMY` | Find far node cover |
| `0x56` | `TASK_TURN_RIGHT` | Turn right |
| `0x57` | `TASK_REMEMBER` | Remember state |
| `0x59` | `TASK_WAIT_FOR_MOVEMENT` | Wait for movement completion |
| `0x5a` | `LAST_COMMON_TASK` sentinel in this SDK | Not a portable common task |
| `0x5b+` | No matching common task in this SDK | Version-specific extension or custom task |

### Corrected ZombieVictoryDance interpretation

The 14 records should be read as follows:

| Order | Raw task | Correct SDK-level interpretation |
|---:|---|---|
| 1 | `0x56, 0` | Turn right |
| 2 | `0x3d, 0` | Play sequence 0 |
| 3 | `0x01, 0.2` | Wait 0.2 seconds |
| 4 | `0x00, 0` | Invalid/placeholder task; runtime effect unresolved |
| 5 | `0x14, 0` | Strafe path |
| 6 | `0x5b, 0` | Version-specific task; unresolved |
| 7 | `0x1f, 0` | Face hint node |
| 8 | `0x3f, 17` | Play sequence 17 facing target |
| 9–13 | `0x3f, 65` | Play sequence 65 facing target (five distinct task records) |
| 14 | `0x3f, 19` | Play sequence 19 facing target |

This supersedes section 77: values 17, 65 and 19 are task data for
sequence playback, not direct activity IDs. The coincidence with
ACT_CROUCH/ACT_VICTORY_DANCE/ACT_STAND was misleading.

### Important dispatch caveat

The Zombie override at RVA `0xA9260` handles custom IDs 1–11 and
delegates other values to RVA `0x5AB50`. That base routine's visible
dispatch currently appears focused on task IDs in the 1000/2000
ranges, which does not straightforwardly explain the common task IDs
listed above. The common-enum mapping is therefore recorded as a
strong structural match, but the original binary's exact task-start
dispatch path remains an open issue. Do not implement these tasks
solely from enum-name coincidence until that path is traced.


## 79. Verify ZombieVictoryDance sequence indices against the actual model

The original archive's `zombie/models/zombie.mdl` was extracted and
its 77 sequence descriptors were parsed directly (GoldSrc MDL v10).
The sequence labels used by `ZombieVictoryDance` are:

| Sequence index | Model sequence label | FPS | Frames |
|---:|---|---:|---:|
| 0 | `idle1` | 15 | 31 |
| 17 | `limp_leg_idle` | 8 | 15 |
| 19 | `limp_leg_walk` | 15 | 22 |
| 65 | `sit_to_stand` | 30 | 91 |

This independently confirms that the `0x3f` task data values in
`ZombieVictoryDance` are sequence indices, not Activity IDs. In
particular, sequence 65 is `sit_to_stand`, not a victory-dance
activity. The schedule's name must not be used to rename the model
sequence or infer a different animation.

### Sequence 38 used by RiseAndFall

The same model table identifies sequence 38 as `kick_punch_wall`
(14 FPS, 66 frames). Therefore the two `(0x3f, 38)` entries in
`RiseAndFall` request sequence 38 facing the target, subject to
confirmation of the original task-dispatch path.

## 80. Model animation events for grenade arming

The `arm_grenade` sequence is model sequence 68:
- 25 FPS;
- 17 frames;
- event 0x0 at frame 8;
- event 0xB at frame 16.

The base monster animation-event handler at RVA `0x853F0` dispatches
event 0xA to RVA `0x85CEE` and event 0xB to RVA `0x85DEE`.
The sequence's actual event list therefore gives a concrete route from
the model animation to these base handler branches.

### Event 0xA — use linked target/goal route

RVA `0x85CEE`:
1. Clears the existing custom route with `0x574F0`.
2. Checks the handle at `this+0x16c`.
3. If valid, calls `0x57760(this, this+0x238, 1.0)` to start
   route handling using the current custom movement mode.
4. On success, emits the sentence/string at VA `0x100EA4D4`.
5. On failure or missing handle, emits the diagnostic at
   `0x100EA4B8`.

The exact symbolic identity of the handle at `+0x16c` and the
two sentence/diagnostic strings are still being mapped.

### Event 0xB — calculate a destination and validate a route

RVA `0x85DEE`:
1. Reads the Zombie's angle basis.
2. Reads the skill-data vector at `0x100F1954 + 0x28..0x30).
3. Scales each component by the float at `0x100BAD20`.
4. Subtracts the transformed vector from the stored target vector
   `this+0x25c..0x264`.
5. Calls `0x58A90` to validate the resulting destination.
6. On failure, emits the diagnostic string at VA `0x100EA498`.

This event is a route-destination validation step. It does not
directly spawn a grenade or headcrab. The model event name is only
identified by its sequence placement (`arm_grenade`); do not
conflate it with the separate Zombie-specific event 0x4E that creates
`monster_headcrab`.

## 81. Correct task ID mapping and current uncertainty

Section 78 records the portable SDK numeric task-name correspondence.
The actual Zombie model and schedule data now support sequence indices
for tasks `0x3d` and `0x3f`. However, the base StartTask call chain
still needs to be traced before treating every portable enum name as
the exact original DLL implementation. Keep the distinction between
verified schedule data, model sequence labels, and unresolved task
dispatch explicit.


## 82. Critical method-role correction: separate HandleAnimEvent, StartTask and RunTask

The CBaseMonster secondary vtable and the actual fallback calls now
establish the correct three-way method mapping.

| Role | Common base implementation | Normal Zombie override |
|---|---:|---:|
| `HandleAnimEvent(MonsterEvent_t*)` | RVA `0x5AB50` | RVA `0xA9260` |
| `StartTask(Task_t*)` | RVA `0x853F0` | RVA `0xA8A30` |
| `RunTask(Task_t*)` | RVA `0x84D50` | RVA `0xA8B60` |

Evidence:
- `0xA9260` dispatches animation event IDs 1–11 and falls back to
  `0x5AB50`. The base function's diagnostic string is
  `Unhandled animation event %d for %s\n`.
- `0xA8A30` reads a `Task_t` and handles task IDs `0x4E`
  and `0x00`; other tasks fall back to `0x853F0`.
- `0xA8B60` reads a `Task_t`, special-cases task `0x26`,
  and otherwise delegates to `0x84D50`.

This supersedes the earlier descriptions that called `0xA8A30`
an animation-event handler or treated the task-10/task-11 branches
inside `0xA9260` as StartTask operations.

### Animation event IDs 10 and 11

The following are **model animation events**, not schedule tasks:
- Event `0x0A`: set the model/body state with helper
  `0x57E0(this, 2, 1)`, set `this+0x35C = 1.0`, and play a
  random `zombie_nade_arm1.wav`–`zombie_nade_arm3.wav` sample.
- Event `0x0B`: call virtual slot `+0x198` with argument 1,
  which reaches the custom activity/sentence selector at RVA
  `0xA86D0`.

The `arm_grenade` model sequence 68 emits events `0x0A` and
`0x0B` at its embedded event frames, confirming this connection.

### StartTask task 0x4E: death/headcrab path

The custom StartTask override `0xA8A30` handles task `0x4E`:
1. If the per-instance guard `this+0x348` is clear, configure
   body/state through helpers `0x57E0` and `0x5810`.
2. Call `0xA8370`, which performs the custom destination-route
   behavior documented in section 75.
3. Call `0xA9F30`, which creates and launches a
   `monster_headcrab` above the Zombie, as documented in section 69.
4. Delegate to base StartTask `0x853F0`.

Base StartTask task `0x4E` dispatches to RVA `0x86256`, which:
- clears custom route state via `0x574F0`;
- obtains an activity/state value through virtual slot `+0x1F0`;
- writes that value to `m_IdealActivity` (`this+0x184`);
- sets the source entity's `deadflag` to 1.

This places the headcrab ejection in a task-driven death transition,
not in animation event `0x4E`. The actual Zombie model event `0x4E`
is not needed to explain this behavior.

### StartTask task 0

The other custom StartTask branch in `0xA8A30` computes a
destination from the stored target vector `this+0x25C` and the
skill-data offset vector, calls `0x58A90` to validate it, and then
sets the task-complete state or `COND_TASK_FAILED`. This is a
custom target-route task; it is not animation event 0.

## 83. Original base StartTask task map: schedule IDs are not the current SDK enum

The common StartTask dispatcher at RVA `0x853F0` indexes a
jump table at `0x10086528`. The key mappings used by the Zombie
and Fast Zombie schedules are:

| Raw task ID | StartTask target | Observed operation |
|---:|---:|---|
| `0x14` | `0x86056` | Store/validate a target-relative movement destination |
| `0x1F` | `0x85966` | Face/align toward a target or hint direction |
| `0x25` | `0x85BF8` | Custom task; see per-class override if present |
| `0x26` | `0x85BBC` | Base setup for the reload-like task path |
| `0x3A` | `0x862E8` | Invoke virtual slot `+0x208` |
| `0x3B` | `0x85C48` | Convert task data to integer and write `m_IdealActivity` |
| `0x3C` | `0x855C6` | Resolve Schedule type through virtual `+0x174`, then install it |
| `0x3D` | `0x864D5` | Store task data as integer at `this+0x294` |
| `0x3F` | `0x85588` | Convert task data to integer and write `m_IdealActivity` |
| `0x4E` | `0x86256` | Clear route, choose ideal activity, set deadflag |
| `0x5B` | `0x86207` | Check custom route-queue state via `0x57530` |

The same binary also has custom class overrides, so this table is the
base behavior only. In particular, task `0x4E` is intercepted by
normal Zombie before the base handler, and Fast Zombie intercepts
`0x25` and `0x5E`.

### Corrected ZombieVictoryDance interpretation

The schedule's `(0x3F, 17)`, five `(0x3F, 65)`, and
`(0x3F, 19)` entries call the original StartTask handler that writes
the integer value into `m_IdealActivity`. They are therefore activity
requests, not direct sequence indices. The activity values align with
the SDK's ACT_CROUCH, ACT_VICTORY_DANCE and ACT_STAND labels, but the
final model sequence is selected later by the activity-to-sequence
lookup.

This supersedes section 79's claim that these values directly select
MDL sequence indices 17, 65 and 19. The sequence-name table itself
remains accurate; only its earlier interpretation as the schedule
task's direct data is withdrawn.


## 84. Confirm task-failure schedule override and correct Zombie schedule decoding

The StartTask dispatcher branch for raw task `0x3D` writes the
integer task data to `this+0x294`. Cross-checking the value against
the GetScheduleOfType dispatch table and the schedule failure
fallback flow identifies this as the task-failure schedule override,
not an unidentified arbitrary integer field.

The original task `0x3C` is the schedule-switch operation:
- convert `flData` to an integer schedule type;
- call virtual `GetScheduleOfType(type)` at slot `+0x174`;
- install the returned schedule with helper `0x84A80`.

The original tasks `0x3B` and `0x3F` both write the integer
task data to `m_IdealActivity` (`this+0x184`). Task `0x3B`
also checks the task-failure condition before returning through the
common task status path; task `0x3F` performs the direct ideal-
activity assignment.

### Corrected schedule interpretation

| Schedule | Raw entry | Confirmed meaning |
|---|---|---|
| `RiseAndFall` | `(0x56, 0)` | Clear/reset custom route state |
|  | `(0x3F, 38)` | Set ideal activity 38 |
|  | `(0x01, 2)` | Wait 2 seconds |
|  | `(0x3A, 1)` | Invoke class virtual slot `+0x208` with the schedule's data path |
|  | `(0x3F, 38)` | Set ideal activity 38 again |
| `Follow` | `(0x07, 128)` | Move to target range 128 |
|  | `(0x3C, 15)` | Switch to schedule type 15 |
| `FaceTarget` | `(0x3B, 1)` | Set ideal activity 1 |
|  | `(0x22, 0)` | Original task handler at RVA `0x8591B`; keep raw pending full semantic decode |
|  | `(0x3B, 1)` | Set ideal activity 1 |
|  | `(0x3C, 16)` | Switch to schedule type 16 |
| `ZoIdleStand` | `(0x56, 0)` | Clear/reset custom route state |
|  | `(0x3B, 1)` | Set ideal activity 1 |
|  | `(0x01, 2)` | Wait 2 seconds |
| `ZombieVictoryDance` | `(0x56, 0)` | Clear/reset custom route state |
|  | `(0x3D, 0)` | Clear task-failure schedule override |
|  | `(0x01, 0.2)` | Wait 0.2 seconds |
|  | `(0x00, 0)` | Invalid/placeholder task; exact runtime behavior unresolved |
|  | `(0x14, 0)` | Original strafe-path task handler |
|  | `(0x5B, 0)` | Wait for custom route queue completion |
|  | `(0x1F, 0)` | Original target/hint-facing task handler |
|  | `(0x3F, 17)` | Set ideal activity 17 (`ACT_CROUCH`) |
|  | five `(0x3F, 65)` | Set ideal activity 65 (`ACT_VICTORY_DANCE`) five times |
|  | `(0x3F, 19)` | Set ideal activity 19 (`ACT_STAND`) |

This supersedes section 79's sequence-index interpretation and
section 78's tentative portable-enum mapping for these IDs. The MDL
sequence labels previously extracted are still accurate, but
`TASK_SET_ACTIVITY`-style schedule values are Activity IDs resolved
through the model's activity lookup, not direct sequence indices.

### Base task-failure fallback chain in the original binary

The Fast Zombie schedules use the same base task operations, and the
numeric types they set correspond to its confirmed overrides:
- `48 / 0x30` -> `FZombieJumpLand`;
- `45 / 0x2D` -> `FZombieExposed`;
- `46 / 0x2E` -> `FZombieJumpAttack`.

This validates the use of `this+0x294` as the failure-schedule
override field for this build.


## 85. Reclassify Zombie attack/heal/nade branches as animation events

The dispatch at RVA `0xA9260` is `HandleAnimEvent`, so the
branches previously called "Task 5", "Task 10" and "Task 11" are
**animation events 5, 10 and 11**, not schedule tasks.

Correct meanings:
- Event `0x05`: restore 2 health points when below max health and
  emit the green-blood-colored effect.
- Event `0x0A`: set the grenade-arm body/state, set
  `this+0x35C = 1.0), and play a random
  `zombie_nade_arm1.wav`–`zombie_nade_arm3.wav`.
- Event `0x0B`: call the activity/sentence selector through virtual
  slot `+0x198` with argument 1.

Likewise, the one-slash and both-slashes attack handlers at the
beginning of `0xA9260` are animation events 1, 2 and 3. They are
not StartTask operations.

The previous sections 69–70 are retained for their observed
instruction-level effects, but all occurrences of "Task 1/2/3/5/10/11"
in that context must be read as **animation event 1/2/3/5/10/11**.

### Headcrab ejection is a StartTask, not an animation event

The headcrab creation path `0xA9F30` is invoked by normal Zombie's
StartTask override `0xA8A30` when task `0x4E` is received. It is
not invoked by animation event `0x4E`. The latter is not handled by
the Zombie's `HandleAnimEvent` override and would fall through to
the common unhandled-animation-event handler.

The task `0x4E` then delegates to base StartTask `0x853F0`,
whose task-`0x4E` branch sets the death state. This confirms the
headcrab launch belongs to the death-task transition.


## 86. ZombieVictoryDance is actually the corpse-eating/healing sequence

The actual `zombie.mdl` sequence descriptors were parsed, including
their **activity field**, not just sequence indices. This resolves
the schedule's behavior:

| Activity ID | MDL sequence | FPS | Frames |
|---:|---|---:|---:|
| 17 (`ACT_CROUCH`) | `stand_to_eat` | 30 | 31 |
| 65 (`ACT_VICTORY_DANCE`) | `eat_body` | 15 | 41 |
| 19 (`ACT_STAND`) | `eatbodystand` | 30 | 61 |

The schedule `ZombieVictoryDance` sets ideal activity 17, repeats
activity 65 five times, then sets activity 19. The engine's
activity-to-sequence lookup therefore resolves it as:

```text
stand_to_eat
  -> eat_body
  -> eat_body
  -> eat_body
  -> eat_body
  -> eat_body
  -> eatbodystand
```

Despite the internal schedule name `ZombieVictoryDance`, the model
data proves this is a corpse-eating sequence, not a dance animation.

### Healing is embedded in the eat_body animation

The `eat_body` sequence contains two model animation events:
- frame 13: event `0x05`;
- frame 24: event `0x05`.

Normal Zombie HandleAnimEvent event `0x05` is the self-heal branch:
- add 2 HP if below max health;
- do not exceed max health;
- emit the green-blood-colored effect.

Therefore one complete `eat_body` cycle can trigger two +2 HP
healing events (up to 4 HP), subject to max-health clamping. Since
the schedule repeats ACT_VICTORY_DANCE five times, it can perform
multiple eating/healing cycles. Actual total healing depends on
whether the schedule completes all repetitions and how often the
max-health cap is reached.

This connects three previously separate findings:
1. the `ZombieVictoryDance` task array;
2. the MDL activity-to-sequence mapping;
3. animation event 5's +2 HP healing implementation.

### Related model activity mapping

Other useful activity entries in the same model:
- `ACT_WALK = 3` -> `walk`;
- `ACT_RUN = 4` -> `run`;
- `ACT_RANGE_ATTACK1 = 30` -> `attack1`, `attack2`,
  `attack3`;
- `ACT_MELEE_ATTACK1 = 31` -> limp-leg attack variants;
- `ACT_DIE_SIMPLE = 36` -> `diesimple`;
- `ACT_DIE_BACKWARD = 37` -> `diebackward`;
- `ACT_DIEFORWARD = 38` -> `dieforward`;
- activity 60 -> `arm_grenade`.

The sequence-index table from section 79 remains correct as a list
of sequence labels, but sequence index 65 (`sit_to_stand`) is not
the animation selected by ACT_VICTORY_DANCE. Activity 65 selects
sequence `eat_body`.


## 87. Trace common StartTask 0x14, 0x1F and 0x22 from the actual jump table

The jump table at VA `0x10086528` maps these raw task IDs to
separate handlers. Their behavior is class-independent base
`CBaseMonster::StartTask` behavior.

### Task 0x14 — choose movement/strafe activity from route geometry

Handler RVA `0x86056`:

1. Reads a movement-related value from `pev + 0x108`. If it equals
   5, temporarily writes 5 to the custom movement/activity field
   `this+0x238`.
2. Calls helper `0x5410(this, 3)`.
3. If the helper returns `-1`, sets `this+0x238 = 4`.
   Otherwise sets `this+0x238 = 3`.
4. Builds two horizontal direction vectors from the skill-data
   structure at `0x100F1954 + 0x40) and `+0x44`.
5. Projects the current movement direction against those vectors.
6. Depending on the projection result, writes either 11 or 12 to
   `this+0x238`.

The values 11 and 12 match the SDK activity constants
`ACT_STRAFE_LEFT` and `ACT_STRAFE_RIGHT`; values 3 and 4 match
`ACT_WALK` and `ACT_RUN`. This task therefore selects the
locomotion activity based on available movement mode and the
directional relationship between the current route and the Zombie's
orientation. It is not simply a generic "strafe along path" call.

Helper `0x5410` obtains the movement-related value from the engine
and passes it to helper `0x5A70`, which searches the entity's
navigation/movement data structure for a matching entry. The helper
returns an index or `-1`; this result controls the walk/run activity
choice.

### Task 0x1F — start route to the stored destination vector

Handler RVA `0x85966`:
- Copies `this+0x25C..0x264` (a stored Vector) to a temporary
  destination.
- Calls helper `0x5A770` with that destination.
- Calls helper `0x85380` to select an ideal activity based on
  movement conditions.

The common error path sets `COND_TASK_FAILED` when route startup
fails. The stored vector is used as a route destination; do not
identify it as a Fast Zombie jump vector (the latter is at
`this+0x2D4` in that different class).

### Task 0x22 — route toward the target handle

Handler RVA `0x8591B`:
1. Resolves the handle at `this+0x114`.
2. If valid, obtains the target entity's origin and passes it to
   helper `0x5A770`.
3. If the handle is absent, checks the custom route queue with
   `0x57530`. If queued route data exists, obtains the next
   destination from the route entry array at
   `this + 0x224 * 16 + 0x1A0` (the index is read from
   `this+0x224`) and passes that point to `0x5A770`.
4. If neither a target nor queued route is available, sets
   `COND_TASK_FAILED`.

This confirms that task `0x22` is a target/queued-destination route
initialization operation. Its exact symbolic task name is still not
asserted because the original task enum/header matching this DLL has
not been independently recovered.

### Route startup and activity selection helper

Helper `0x5A770` calculates the direction from the Zombie's origin
to the supplied destination and, according to `this+0x238`, derives
an ideal yaw/turn target. Modes 11 and 12 use the corresponding
left/right strafe angle calculation; mode 12 and mode 11 are handled
as distinct branches. Other modes use the normal destination-facing
calculation.

Helper `0x85380` checks the route distance/speed state and may
override `m_IdealActivity` with activity 16 or 15 when the
movement conditions require it. The exact activity names should be
taken from this DLL's matching activity enum rather than inferred
from the portable SDK revision.

## 88. Corrections to earlier schedule interpretations

The following previous interpretations are now superseded by the
actual StartTask jump-table behavior:

- Task `0x14` is not simply the portable SDK's generic
  `TASK_STRAFE_PATH`; it chooses movement activity (walk/run or
  left/right strafe) using movement data and route geometry.
- Task `0x1F` does not merely face a hint node; it initializes
  movement toward the stored vector `this+0x25C`.
- Task `0x22` is not safely described by the portable SDK enum
  name alone; its binary behavior resolves a target handle or a
  queued route point and starts route movement.
- The raw task IDs and data remain the authoritative schedule
  representation. Portable SDK enum names are only comparison
  references, not a substitute for this DLL's jump-table behavior.


## 89. Resolve task 0x3A and the Zombie activity selector's model-sequence role

### Task 0x3A is a no-op for this Zombie class

The common StartTask case at RVA `0x862E8` calls virtual byte
offset `+0x208` with the task's integer data.

In the normal Zombie vtable at VA `0x100D0C20`, slot 130
(`+0x208`) points to RVA `0x3590`, whose implementation is a
single `ret`. Thus the `(0x3A, 1)` entry in `RiseAndFall`
has no class-specific effect in this build. It is a virtual extension
hook that is empty for this Zombie class, not a proven special attack
or schedule transition.

### Activity selector RVA 0xA86D0

The normal Zombie's virtual method at vtable byte offset `+0x198`
(slot 102) is RVA `0xA86D0`. It accepts an integer selector and
uses a 69-entry byte lookup plus jump table to choose a custom
sentence/sequence behavior.

Confirmed branches include:

| Selector | Conditions | Behavior |
|---:|---|---|
| 1 | `this+0x34C == 1` and `this+0x350 == 1` | Play sentence group `limp_leg_walk` |
| 3 | same two fields equal 1 | Play `limp_leg_walk`; otherwise continue activity selection |
| 4 | same two fields equal 1 | Play `limp_leg_run` |
| 24 | depends on `this+0x34C` and `this+0x350` | Requests activity/sequence value `0x3C` |
| 30 | both fields equal 1 | Play `limp_leg_walk` |
| 31 | both fields equal 1 | Play `limp_leg_run` |
| 36–39, 66–69 | depends on the same state fields | Play `getup_headshot`, `getup`, or `getup_forward` sentence groups |
| 2, 5–23, 25–29, 32–35, 40–65 | fallback branch | Pass selector to helper `0x5410` |

Other explicit sentence groups selected by the function include:
- `run_grenade`
- `run_limp_right`
- `run_limp_left`
- `limp_leg_walk`
- `limp_leg_die`
- `idle_grenade`
- `getup_headshot`
- `getup`
- `getup_forward`

The sentence groups are passed to common sentence playback helper
`0x5470`. In the non-sentence branches, the method may set
`pev->sequence`, clear `pev->animtime`, call helper `0x54A0`,
and invoke virtual slot `+0x1A8` to refresh the resulting activity/
animation state.

The selector is therefore not a plain sentence index: it coordinates
Zombie-specific state-dependent vocal lines and animation selection.
The exact meaning of every selector value remains unassigned until
the full activity table and call sites are cross-referenced.

## 90. Confirmed vtable slot mapping for both custom Zombie classes

The actual vtable arrays provide this mapping:

| Virtual slot | Byte offset | Normal Zombie | Fast Zombie | Role |
|---:|---:|---:|---:|---|
| 66 | `0x108` | RVA `0xA9260` | RVA `0x31D30` | `HandleAnimEvent` |
| 91 | `0x16C` | RVA `0xA8A30` | RVA `0x32730` | `StartTask` |
| 92 | `0x170` | RVA `0xA8B60` | RVA `0x32770` | `RunTask` |
| 93 | `0x174` | RVA `0xA9B90` | RVA `0x32990` | `GetScheduleOfType` |
| 94 | `0x178` | RVA `0xA9C30` | RVA `0x32870` | `GetSchedule` |
| 102 | `0x198` | RVA `0xA86D0` | inherited/other | Zombie activity/sentence selector |

This independently confirms the method-role assignments in section
82. Do not confuse vtable byte offsets with slot numbers: e.g.
`+0x198` is slot 102, not slot 0x198.


## 91. Correction: activity-selector sentence groups are conditional branches, not a flat selector map

A byte-table decode of the full selector lookup at
`0x100A89C8` and the jump table at `0x100A89A8` refines
section 89. Several selectors share branches, and some branches
fall through to activity/sequence selection rather than always
playing a sentence.

Confirmed dispatch groups:

| Selector(s) | Branch RVA | Behavior |
|---|---:|---|
| 1 | `0xA87EC` | If `+0x34C == 1` and `+0x350 == 1`, play `limp_leg_walk`; otherwise continue to generic activity handling |
| 3 | `0xA87C6` | Same limp-state check; play `limp_leg_walk` when both flags are 1 |
| 4 | `0xA870C` | Handles limp/grenade running states; may play `limp_leg_run`, `run_grenade`, `run_limp_right`, or `run_limp_left` depending on `+0x34C`, `+0x350`, `+0x354`, `+0x35C`, and enemy-handle validity |
| 24 | `0xA88C0` | Uses `this+0x360` (values 35–39) to choose a get-up sentence group |
| 30 | `0xA8833` | Plays `limp_leg_walk` only when both limp-state fields equal 1; otherwise falls through to generic activity handling |
| 31 | `0xA8847` | Calls route helper `0xA8370`; then requests selector/activity 31 when both limp-state fields are 1, otherwise selector/activity 30 |
| 36–39, 66–69 | `0xA88A2` | Plays `limp_leg_die` when both limp-state fields equal 1; otherwise generic activity handling |

### Get-up sentence selection (selector 24)

The nested table reads `this+0x360`, subtracts 35 and indexes
five entries:
- 35 -> `getup_headshot`
- 36 -> `getup_headshot`
- 37 -> `getup`
- 38 -> `getup_headshot`
- 39 -> `getup_forward`

Other values fall back to the generic activity handler.

### Withdrawn interpretations

The earlier flat mapping in section 89 that assigned selectors
36–39/66–69 to get-up sentences is wrong; those selectors enter the
`limp_leg_die` conditional branch. Get-up strings are selected by
selector 24 using `this+0x360`.

Likewise selector 31 is not simply the `limp_leg_run` sentence.
It invokes route helper `0xA8370` and then requests activity 31 or
30 depending on the two state fields. The `limp_leg_run` sentence
belongs to selector 4's conditional running branch.

The remaining selectors in the byte table fall through to common
activity handling, except where other branches above are listed.


## 92. Definitive corpse-eating trigger: COND_ENEMY_DEAD + ACT_VICTORY_DANCE

The earlier analysis of helper `0x5410` as a movement/navigation
lookup was incorrect. Its implementation chain is now identified:

- `0x5410(this, activity)` obtains the model's studio header through
  the engine model callback and calls `0x5A70(studiohdr, activity)`.
- `0x5A70` walks the model's `mstudioseqdesc_t` array. Each
  sequence descriptor is 0xB0 (176) bytes; it compares the activity
  field at descriptor offset `+0x28`, sums the activity weights at
  `+0x2C`, and performs weighted random sequence selection.
- It returns the selected sequence index, or `-1` when the model
  has no sequence for that activity.

Thus `0x5410(this, 0x41)` tests whether the current model provides
`ACT_VICTORY_DANCE = 65`. It is an activity-to-sequence lookup,
not a navigation-node search.

### Exact AI trigger

The common `CBaseMonster::GetSchedule` branch at RVA `0x8673F`
does the following:

1. Tests condition bit `0x00100000`.
2. Calls `0x5410(this, 0x41)` to verify that the model has
   `ACT_VICTORY_DANCE`.
3. If the lookup succeeds (return value != -1), requests schedule
   type `0x0E` through virtual slot `+0x174`.
4. Otherwise continues through the normal combat schedule selection.

In the matching portable HLSDK condition definitions,
`0x00100000 = bits_COND_ENEMY_DEAD` (bit 20). This is the
condition set when the current enemy has died.

### Exact schedule chain

The normal Zombie's `GetScheduleOfType` at RVA `0xA9B90`
maps:
- type 14 -> custom `FaceTarget`;
- type 16 -> custom `ZombieVictoryDance` (it first calls the base
  type-16 resolver; if that result is not `ZoIdleStand`, it returns
  `ZombieVictoryDance`);
- type 43 -> `ZombieVictoryDance` directly.

The `FaceTarget` schedule at `0x100EF8F0` has four tasks:

```text
(0x3B, 1)
(0x22, 0)
(0x3B, 1)
(0x3C, 16)
```

Task `0x22` resolves `m_hTargetEnt` at object offset
`this+0x114` and starts a route toward that entity. The original
save-description table independently confirms:
- `m_hEnemy` is at `this+0x100`;
- `m_hTargetEnt` is at `this+0x114`.

After the target-relative route task, task `0x3C` switches to
schedule type 16, which resolves to `ZombieVictoryDance`.

The resulting behavior is therefore:

```text
COND_ENEMY_DEAD
  -> verify model supports ACT_VICTORY_DANCE
  -> FaceTarget
  -> move toward m_hTargetEnt
  -> ZombieVictoryDance
  -> stand_to_eat
  -> eat_body (five activity repetitions)
  -> eatbodystand
```

The target handle is confirmed to be `m_hTargetEnt`; the exact
assignment point and whether every game situation retains the dead
enemy there still need a separate write-site trace. The schedule
clearly routes to that handle before entering the eating animation.

### Verified model event table

The correct MDL event-table offset is the absolute file offset stored
in the sequence descriptor; it must not be added to the sequence
descriptor's own offset.

For `zombie.mdl`:
- sequence 51 `eat_body`, activity 65: event 5 at frame 13 and
  event 5 at frame 24;
- sequence 68 `arm_grenade`, activity 60: event 10 at frame 8
  and event 11 at frame 16.

Each event 5 adds 2 health, clamped to max health. Therefore a
complete `eat_body` sequence can restore up to 4 HP. Five
ACT_VICTORY_DANCE repetitions can trigger up to ten such events,
for a maximum of 20 HP per completed eating schedule, subject to
the max-health cap.

### Corrections to previous sections

- Section 87's claim that helper `0x5410` searches movement data or
  navigation entries is withdrawn. It selects a model sequence by
  Activity ID.
- Section 88's characterization of task `0x14` remains based on
  its own StartTask handler and is not affected by this helper
  correction.
- Section 89's generic activity-selector description remains valid
  only for virtual method `0xA86D0`; it is separate from the
  engine model activity lookup `0x5410`.
- The earlier statement that the eating trigger was not yet known is
  superseded by the confirmed `COND_ENEMY_DEAD` branch above.


## 93. Follow-up: exact Schedule type resolution and target-handle limits

The byte dispatch map in the normal Zombie's
`GetScheduleOfType` (RVA `0xA9B90`) was decoded directly:

| Requested type | Override result |
|---:|---|
| 14 | `FaceTarget` |
| 15 | `Follow` |
| 16 | Call base resolver `0x95670(16)`; if it returns `ZoIdleStand`, return that; otherwise return `ZombieVictoryDance` |
| 17–42 | Base resolver result |
| 43 | `ZombieVictoryDance` |

For this binary, base resolver `0x95670(16)` maps to the stock
`MoveAwayFollow` descriptor, not `ZoIdleStand`. Therefore the
normal Zombie's type-16 override resolves to `ZombieVictoryDance`
on this path.

The `FaceTarget` schedule's task `0x22` uses the saved
`m_hTargetEnt` handle at `this+0x114`. The save table identifies
the neighboring handles independently:
- `m_hEnemy`: offset `0x100`;
- `m_hTargetEnt`: offset `0x114`.

The read/resolve path is confirmed. A complete write-site trace for
`m_hTargetEnt` in the common monster AI has not yet been completed;
do not claim that it is always the dead enemy in every code path.
The strongest supported interpretation is that the
`COND_ENEMY_DEAD` response moves toward the current target entity
before entering the eating animation.

### Corrections to the earlier generic resolver description

The type-16 branch is not a generic "idle versus eat based on nearby
corpse" check. It compares the base schedule pointer against
`ZoIdleStand`, then otherwise substitutes `ZombieVictoryDance`.
No corpse-distance test occurs inside this override branch itself.
The dead-enemy condition and model Activity availability check occur
earlier in the base GetSchedule branch at RVA `0x8673F`.


## 94. Corpse-eating schedule interruption masks

The `Schedule_t` descriptors provide the exact interrupt masks:

| Schedule | Interrupt mask | Sound mask |
|---|---:|---:|
| `FaceTarget` | `0x10038300` | `0x20` |
| `ZombieVictoryDance` | `0x10010300` | `0x00` |
| `ZoIdleStand` | `0x30078300` | `0x79` |

Using the matching HLSDK condition-bit definitions:

### FaceTarget — 0x10038300

- `bits_COND_SPECIAL1` (bit 28)
- `bits_COND_HEAR_SOUND` (bit 17)
- `bits_COND_NEW_ENEMY` (bit 16)
- `bits_COND_HEAVY_DAMAGE` (bit 9)
- `bits_COND_LIGHT_DAMAGE` (bit 8)

Its sound mask is `0x20`; preserve this separately from the
condition mask when recreating the schedule.

### ZombieVictoryDance — 0x10010300

- `bits_COND_SPECIAL1` (bit 28)
- `bits_COND_NEW_ENEMY` (bit 16)
- `bits_COND_HEAVY_DAMAGE` (bit 9)
- `bits_COND_LIGHT_DAMAGE` (bit 8)

Its sound mask is zero. Once the Zombie has reached the target and
begun the eating sequence, the schedule is interrupted by a new
enemy, damage, or its class-specific SPECIAL1 condition; ordinary
sound notifications do not interrupt it through the schedule sound
mask.

This gives the native implementation a concrete interruption
contract rather than treating corpse-eating as an uninterruptible
animation.


## 95. Locate m_hTargetEnt write sites

A full disassembly search for writes to the class-relative EHANDLE
at `this+0x114`, followed by checking calls to the EHANDLE
assignment helper `0x18800`, found the relevant target assignments
in the common AI/movement code. The field is not assigned by the
Zombie's `GetSchedule` override itself.

### Common target-provider path A — RVA 0x71B20

The function:
1. Calls virtual byte offset `+0xCC) on the current monster.
2. If the returned pointer is non-null, assigns it to
   `m_hTargetEnt` at `this+0x114` via EHANDLE helper `0x18800`.
3. Reads the target's entity bounds and the monster's own bounds.
4. Builds a relative destination from the two bounding boxes.
5. Passes the resulting point and target data to helper
   `0xA11D0`.

The virtual slot's exact semantic name and each class's override
must be mapped separately. The binary proves that the returned
entity is installed as `m_hTargetEnt`; it does not yet prove that
the provider always returns the dead enemy.

### Common target-provider path B — RVA 0x71BF0

This path:
1. Clears the entity's current think callback.
2. Calls the same virtual slot `+0xCC`.
3. Assigns the returned entity (or null) to `m_hTargetEnt`.
4. Resolves the EHANDLE through `0x187F0`.
5. If no valid target exists, invokes virtual slot `+0x154`
   and returns.
6. If a target exists, installs think callback RVA `0x71CA0`,
   derives a point from the target bounds and the monster's bounds,
   and calls helper `0x93AF0`.

The callback at `0x71CA0` subsequently reads the same
`m_hTargetEnt` handle and updates the movement/aim destination
while the target remains valid.

### Common target-provider path C — RVA 0x71E30

When the preceding custom-target check succeeds and the auxiliary
field at `this+0x2C8` is clear, this path:
- sets the task-failure condition bit on the entity vars;
- calls virtual slot `+0xCC`;
- assigns the returned entity to `m_hTargetEnt`;
- validates the new EHANDLE;
- if valid, restores health to max health and enters path B.

The exact gameplay meaning of the `+0x2C8` guard and the virtual
slot `+0xCC` override is not yet proven. The health restoration is
directly visible in this branch, but it should not be conflated with
the normal corpse-eating event-5 healing path.

### What this establishes for corpse eating

- `m_hTargetEnt` is populated by common target/movement code, not
  directly by the Zombie's `GetSchedule` override.
- The eating chain's task `0x22` reads this handle and routes toward
  it.
- The current enemy handle `m_hEnemy` is a separate EHANDLE at
  `this+0x100`.
- The write sites use a virtual provider at byte offset `+0xCC`;
  until its override is identified for the actual Zombie class,
  do not hard-code `m_hTargetEnt = m_hEnemy`.

The next reverse-engineering step is to identify the relevant
`+0xCC` virtual implementation for the Zombie's actual vtable and
trace the point at which the corpse/target entity is selected.


## 96. Critical correction: vtable +0xCC is CBaseEntity::GetNextTarget

The actual Normal Zombie vtable at VA `0x100D0C20` has entry
`+0xCC` (slot 51) pointing to RVA `0x18CA0`. The same target
appears in the Fast Zombie vtable. Disassembly of `0x18CA0`
establishes its behavior:

1. Read `pev->target` (entvars offset `0x1C8`).
2. Call the engine's `FindEntityByString(NULL, "targetname",
   STRING(pev->target))`.
3. Validate the returned edict/private data.
4. Return the entity's `CBaseEntity*` private-data pointer
   (edict private-data field at offset `+0x7C`), or null.

This is the implementation of `CBaseEntity::GetNextTarget()`.
It follows the map-entity `target` -> `targetname` link. It is
not a "find dead enemy" or "best corpse" provider.

### Consequence for section 95

The three functions previously discussed are generic map-target /
scripted movement paths:
- `0x71B20` obtains the next map target with GetNextTarget, stores
  it in `m_hTargetEnt`, computes a destination near its bounds and
  starts the target-relative movement operation.
- `0x71BF0` repeats the same target-chain lookup, stores the result,
  and installs a think callback to continue following that target.
- `0x71E30` is a guarded variant of this target-chain behavior.

These functions do **not** prove that the eating schedule's
`m_hTargetEnt` is assigned from the dead enemy. Section 95's
suggestion that these were the corpse-target write sites is
withdrawn.

### Separate enemy reacquisition path: RVA 0x5C160

The base GetSchedule branch at RVA `0x867D5` handles
`COND_ENEMY_DEAD` by:
1. Clearing `m_hEnemy` at `this+0x100`.
2. Calling helper `0x5C160`.
3. If a new enemy is acquired, clearing the enemy-dead condition
   and asking the current class for a new schedule.
4. If no enemy is acquired, invoking helper `0x5C380(3)` and
   asking for a new schedule.

Helper `0x5C160` calls virtual slot `+0x134` (slot 77),
which the Normal Zombie vtable maps to RVA `0x5A670`. The
implementation scans candidate entities, checks their alive/
relationship/visibility state, and chooses a best visible enemy.
The helper compares that candidate with the current `m_hEnemy`,
updates the enemy handle when appropriate, and maintains the
last-known enemy position / enemy-memory state.

Thus `0x5C160` is the enemy reacquisition/update path; it does
not assign `m_hTargetEnt`.

### Current evidence boundary for the corpse-eating route

Still confirmed:
- Base GetSchedule detects `COND_ENEMY_DEAD`, verifies that the
  model has `ACT_VICTORY_DANCE`, and requests schedule type 14.
- Normal Zombie type 14 returns `FaceTarget`.
- `FaceTarget` task `0x22` reads `m_hTargetEnt` and attempts
  to route toward it.
- Type 16 then selects `ZombieVictoryDance`, whose activities
  map to the corpse-eating animations and event-5 healing.

Not yet confirmed:
- Which code path sets `m_hTargetEnt` for this specific
  enemy-death/eating transition.
- Whether the intended target is the dead enemy itself, another
  entity associated with it, or a map-authored target.
- What happens when `m_hTargetEnt` is null or invalid at task
  `0x22` time (the task's generic failure path is known, but its
  effect on this custom schedule needs a direct execution trace).

Do not implement an unconditional `m_hTargetEnt = m_hEnemy`
assignment until the actual write path is found.


## 97. Enemy-death handling: reacquire enemies before selecting the eating schedule

The base GetSchedule branch at RVA `0x867D5` is now traced
together with helper `0x5C160`:

1. If `COND_ENEMY_DEAD` is set, clear the current
   `m_hEnemy` EHANDLE at `this+0x100`.
2. Call `0x5C160` to run the best-visible-enemy reacquisition path.
3. If it finds a replacement enemy, clear `COND_ENEMY_DEAD`
   and ask the class GetSchedule override for a schedule with the
   updated enemy state.
4. If it does not find a replacement, call `0x5C380(3)` to set
   both current and ideal monster state to 3, then ask the class
   GetSchedule override for the next schedule.

Helper `0x5C160` calls virtual byte offset `+0x134` (slot 77).
The Normal Zombie vtable maps it to RVA `0x5A670`, which scans
candidate entities and selects a best visible enemy using alive,
relationship and visibility checks. The helper updates
`m_hEnemy` when a replacement is selected and maintains the
last-known enemy position.

This establishes that the corpse-eating branch is only reached
after the engine has failed to reacquire a replacement enemy. It
does not establish that the dead enemy is copied into
`m_hTargetEnt`.

### The +0xCC target chain is unrelated to enemy reacquisition

The method at vtable byte offset `+0xCC` is
`CBaseEntity::GetNextTarget`, which follows
`pev->target -> targetname` map links. Its use in generic target
movement functions at RVAs `0x71B20`, `0x71BF0` and
`0x71E30` is separate from the best-visible-enemy scan at
`0x5A670`.

This supersedes any interpretation that those `0x71xxx` paths
identify the corpse consumed by the Zombie.

### State value set by the no-replacement branch

Helper `0x5C380(3)` writes the supplied value to both
`m_MonsterState` (`this+0x18C`) and
`m_IdealMonsterState` (`this+0x190`). Thus this path sets both
states to raw value 3 before schedule selection. The exact enum
label for value 3 should be taken from the matching game build's
state enum; do not infer it from a different SDK revision.

### Remaining unknown

The exact assignment of `m_hTargetEnt` for
`FaceTarget -> ZombieVictoryDance` is still unresolved. The
current evidence supports this sequence:
- no replacement enemy is found;
- base AI selects schedule type 14 if the model supports
  ACT_VICTORY_DANCE;
- the Zombie override returns `FaceTarget`;
- task `0x22` attempts to route toward the current
  `m_hTargetEnt`;
- task `0x3C` switches to schedule type 16, resolving to
  `ZombieVictoryDance`.

The handle may have been retained from an earlier enemy movement
operation, but that is not yet proven. Do not force an assignment
from `m_hEnemy` or `GetNextTarget()` in the native port until
the write path is traced.


## 98. Additional m_hTargetEnt setter found: RVA 0x95AF0

A complete cross-reference pass over calls to the EHANDLE assignment
helper `0x18800` found another write to the monster-relative
`m_hTargetEnt` field at `this+0x114`.

### Setter RVA 0x95AF0

The function receives an entity pointer as its first explicit
argument and copies it into the EHANDLE at `this+0x114` using
`0x18800`. It then:
- copies the target EHANDLE words into custom fields
  `this+0x330` and `this+0x334`;
- clears condition bit `0x10000000` from `this+0xFC`;
- calls helper `0x84A40`;
- when a current enemy handle at `this+0x100` is still valid,
  sets `m_IdealMonsterState` (`this+0x190`) to raw value 2.

The function also performs cleanup of the custom route queue when
`this+0x220 == 1`, and clears the prior target handle before
returning on the relevant branch.

### Candidate-validation caller RVA 0x95C00

The caller at `0x95C00` passes its entity argument through these
checks before calling the setter:
1. Compares a time/state value at `this+0x31C` with the global
   skill-data value.
2. Calls `0x72300(candidate, 8)` and rejects the candidate if
   that indexed entity-state value is zero.
3. Rejects candidates whose field at `candidate+0x10` is nonzero.
4. Calls `0x95B90` to validate the monster's existing target state.
5. If valid, calls `0x94A00(10, candidate)` and then
   `0x95AF0(candidate)`.
6. Sets bit `0x08` in the custom field `this+0x2C8`.

The exact semantic names of the candidate-state table, field
`candidate+0x10`, and the 10-count helper are not established.
This is a real target-assignment path, but there is not yet evidence
that its caller is the enemy-death corpse-eating path.

### Current write-site picture

The confirmed normal-monster `m_hTargetEnt` assignments include:
- generic map-target movement at `0x71B20`, `0x71BF0` and
  `0x71E30`, using virtual `GetNextTarget()`;
- the candidate-validated setter path `0x95C00 -> 0x95AF0`.

The task `0x22` consumer at `0x8591B` only reads the handle and
starts movement; it does not assign it. The enemy-death branch
`0x867D5` clears/reacquires `m_hEnemy`, not `m_hTargetEnt`.

Do not equate the candidate argument at `0x95C00` with the dead
enemy until the upstream caller and its entity-selection logic are
identified. The exact link between this setter and the eating
schedule remains unresolved.
