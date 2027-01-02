# Recovered server behavior: fast zombie

This note records only behavior directly visible in the supplied Zombie Edition
1.01 `hl.dll` disassembly. It does not treat the stock HLSDK zombie as a
substitute for this entity.

## Entity and initialization

The server DLL registers the classname `monster_fast_zombie`. Its Spawn
routine begins at RVA `0x00031FF0`; its Precache routine begins at
`0x000320E0`.

The Spawn routine confirms:

| Property | Recovered value |
|---|---|
| Model | `models/fastzombie.mdl` |
| Hull mins | `(-16, -16, 0)` |
| Hull maxs | `(16, 16, 72)` |
| `pev->solid` | `3` (`SOLID_SLIDEBOX`) |
| `pev->movetype` | `4` (`MOVETYPE_STEP`) |
| `pev->effects` | `0` |
| `pev->health` | `60.0` |
| `pev->friction` | `1.0` |
| Blood color | `0xC3` (`BLOOD_COLOR_GREEN`) |
| `m_flFieldOfView` | `-0.7` |
| `m_afCapability` | raw value `0x2340` |

The Spawn routine writes `m_MonsterState = 0` and invokes a virtual initialization method after writing the entity and monster fields. It does not directly write `m_Activity` in the inspected body.

## Precache

The Precache routine registers:

- Model: `models/fastzombie.mdl`
- Hit sounds: `zombie/claw_strike1.wav`,
  `zombie/claw_strike2.wav`, `zombie/claw_strike3.wav`
- Miss sounds: `zombie/claw_miss1.wav`, `zombie/claw_miss2.wav`
- Additional sound: `debris/beamstart1.wav`

## Attack logic still to recover

Two separate routines at RVAs `0x00032170` and `0x00032380` perform
enemy-dependent range checks. Both inspect the stored enemy handle, calculate
a candidate trajectory, perform a hull trace, and store a resulting vector in
the custom object data. Their exact virtual-slot names and the complete
attack execution path remain to be mapped before implementing the fast zombie's
combat behavior.

The custom routine beginning at RVA `0x000325F0` is the fast-zombie `PrescheduleThink` override: it calls the base implementation, then updates the target render alpha. No Android fast-zombie class has been registered yet; the current portable SDK's stock `monster_zombie` is a separate entity and must not be mistaken for this class.


## 3. Recovered custom state and schedule identifiers

The original binary contains the following schedule names for the fast-zombie
class:

- `FZombieJumpLand`
- `FZombieJumpAttack`
- `FZombieJump`
- `FZombieHunt`
- `FZombieHide`
- `FZombieTakeCoverFromBestSound`
- `FZombieTakeCoverFromEnemy2`
- `FZombieTakeCoverFromEnemy`
- `FZombieExposed`
- `FZombieFail`

The class save/restore metadata also exposes these custom members:

- `m_iFrustration`
- `m_iTargetRanderamt` (spelling as stored in the binary)
- `m_vecJumpVelocity` (save-table offset `0x2d4`)
- `m_flNextJump` (save-table offset `0x2d0`)
- `m_flDiviation` (spelling as stored in the binary; save-table offset `0x2cc`)

This establishes that the fast zombie is not simply a reskinned stock zombie:
it has dedicated jump, landing, hunt, hide, and cover schedules, plus saved
jump-vector and jump-cooldown state.

## 4. Range-attack checks

The two range-check routines begin at RVAs `0x00032170` and `0x00032380`.
Both are independent boolean checks and both write a three-component vector
into the custom class data at `this + 0x2d4` when a leap solution is accepted.

Confirmed shared operations:

1. Read the next-jump timer at `this + 0x2d0` and compare it with global
   engine time.
2. Resolve the enemy handle stored at `this + 0x100`.
3. Build a candidate target point around the enemy. The code requests random
   horizontal offsets in the range -64 to +64 units.
4. Construct a hull trace toward the candidate point and reject blocked or
   unsuitable trajectories.
5. Read the `sv_gravity` cvar and use it in the ballistic calculation.
6. Normalize and store the resulting launch vector in the class data.

The second check additionally examines the enemy's `FL_ONGROUND` bit and
other state bits before attempting the same trajectory calculation. The
checks are not interchangeable: their entry conditions differ, even though
they share most of the leap-solving code.

The exact meaning of every threshold and custom condition bit is still being
mapped. The Android port should not replace these checks with a simple
distance-only jump condition.

## 5. StartTask, RunTask, and animation events

The class vtable confirms the following virtual methods:

| Method | RVA | Recovered behavior |
|---|---:|---|
| `HandleAnimEvent` | `0x00031D30` | Handles left/right slash events 1 and 2, and jump-launch event 3; forwards unrecognized events to the base animation-event handler at `0x0005AB50`. |
| `StartTask` | `0x00032730` | Handles task IDs `0x25` and `0x5e`; forwards other tasks to the base StartTask at `0x000853F0`. |
| `RunTask` | `0x00032770` | Recognizes task IDs `0x26` and `0x5e`; the custom path uses a separate vector at `this + 0x25c` for facing/animation transitions; the launch velocity is `m_vecJumpVelocity` at `this + 0x2d4`. |

`HandleAnimEvent` event 3 sets `pev->movetype` to 6 (`MOVETYPE_TOSS`), clears `FL_ONGROUND`, copies the calculated launch vector at `this + 0x2d4` into `pev->velocity`, and sets `m_flNextJump` to global time + 3.0 seconds. Events 1 and 2 are the left/right slash attack events; both invoke the melee trace/attack helper with a 70.0 damage parameter. The `StartTask` and `RunTask` handlers fall back to their corresponding base methods for unrecognized task IDs. The custom task ID `0x5e` appears in the `FZombieJumpAttack` schedule; its symbolic name is not present in the recovered string table.

A further custom routine begins at RVA `0x000325F0`. It first calls a base
monster routine and then updates fast-zombie-specific state, including a
skill-dependent integer timer and health/dead-state-related fields. Its exact
virtual name and complete semantics are not yet sufficiently certain to
reimplement safely.

## 6. Porting boundary

The Android server does not yet register `monster_fast_zombie`. The entity
must be implemented as its own `CFZombie`-equivalent class, including the
recovered schedules, leap checks, animation-event handlers, and saved custom
state. Registering the classname with only the stock `CZombie` AI would
produce a misleading partial implementation and is intentionally deferred.

## 7. Hard-difficulty transparency behavior

The `PrescheduleThink` override at RVA `0x000325F0` contains a separate stealth/visibility behavior:

- It starts with a target render amount of 255 (fully opaque).
- Only on skill level 3 does it consider fading. It requires a valid `m_hEnemy` handle, the enemy entity's `deadflag` to be alive, the class state field at `this + 0x180` not to equal 4, and the Fast Zombie's own `FL_ONGROUND` bit to be set.
- When those conditions hold, `m_iTargetRanderamt` at `this + 0x2F4` becomes 20; otherwise it is set to 255.
- The current `pev->renderamt` moves toward the target in steps of 10 per preschedule update. When fading down from exactly 255, it emits `debris/beamstart1.wav` once at the transition.
- It sets `pev->renderfx` to 2 while performing this alpha behavior.

This is a real custom behavior in the original class, not a stock-zombie property. The class-state field at `this + 0x180` maps to `m_Activity` in the portable monster layout; the comparison against 4 is a check for `ACT_RUN`.

## 8. Custom schedule dispatch

The method beginning at RVA `0x00032870` is the fast zombie's `GetSchedule` override. It selects dedicated jump schedules when its movement/activity state and conditions require them, including schedule-type values `0x2e`, `0x30`, `0x13`, `0x16`, and `0x09`; otherwise it falls back to the base monster schedule logic. It also tracks a custom frustration counter at `this + 0x2f8` when selected condition bits are present.

The schedule-type dispatcher begins at RVA `0x00032990` and returns pointers to the class's custom schedule tables. Its full enum-to-schedule mapping still needs to be matched against the schedule data tables before implementation.

The schedule table pointers can now be matched to their embedded names:

| Schedule table address | Embedded schedule name |
|---|---|
| `0x100de2a8` | `FZombieFail` |
| `0x100de2e0` | `FZombieExposed` |
| `0x100de338` | `FZombieTakeCoverFromEnemy` |
| `0x100de398` | `FZombieTakeCoverFromEnemy2` |
| `0x100de3e8` | `FZombieTakeCoverFromBestSound` |
| `0x100de420` | `FZombieHide` |
| `0x100de450` | `FZombieHunt` |
| `0x100de480` | `FZombieJump` |
| `0x100de4a8` | `FZombieJumpAttack` |
| `0x100de510` | `FZombieJumpLand` |

This maps all ten embedded custom schedule names to concrete schedule tables.

The following custom-member offsets are directly used by the recovered routines:

| Member | Observed class offset |
|---|---:|
| `m_vecJumpVelocity` | `this + 0x2d4` (launch vector; save-table confirmed) |
| `m_flNextJump` | `this + 0x2d0` (checked by both range-attack routines) |
| `m_iTargetRanderamt` | `this + 0x2f4` (target alpha written by `PrescheduleThink`) |
| `m_iFrustration` | `this + 0x2f8` (incremented by custom schedule logic) |

The `RunTask(0x5e)` routine reads a separate vector at `this + 0x25c` for yaw calculation. Its member name is not yet established; it must not be confused with `m_vecJumpVelocity`.

The task-list lengths recovered from the ten schedule structures are:

| Schedule | Task count |
|---|---:|
| `FZombieFail` | 4 |
| `FZombieExposed` | 4 |
| `FZombieTakeCoverFromEnemy` | 8 |
| `FZombieTakeCoverFromEnemy2` | 9 |
| `FZombieTakeCoverFromBestSound` | 7 |
| `FZombieHide` | 4 |
| `FZombieHunt` | 3 |
| `FZombieJump` | 3 |
| `FZombieJumpAttack` | 2 |
| `FZombieJumpLand` | 10 |

## 9. Additional vtable-confirmed methods

- `Classify` at RVA `0x00031D00` returns `7` (`CLASS_ALIEN_MONSTER`).
- `SetYawSpeed` at RVA `0x00031D10` writes `360.0` to `pev->yaw_speed`.
- `StartTask` at RVA `0x00031D30` owns the launch transition described above.
- The vtable places `PrescheduleThink`, both range-attack checks, `HandleAnimEvent`, `RunTask`, `GetScheduleOfType`, and `GetSchedule` at the RVAs documented in the preceding sections. This confirms their virtual roles rather than relying only on code-shape guesses.


## 10. Complete special-task dispatch in StartTask

A fresh instruction-level pass over RVA `0x00031D30` resolves all three
special task IDs. The dispatch compares the incoming task ID against 1, 2,
and 3; other values are passed to the base `StartTask`.

| Task ID | Embedded sentence | Confirmed operations |
|---:|---|---|
| 1 | `"Slash left!\\n"` | Performs a 70-unit hull attack using slash damage `int(skillDataValue + 10.0)`. If the victim has `FL_MONSTER` or `FL_CLIENT`, applies punch angles `z=+18, x=5` and adds `gpGlobals->v_right * 100` to victim velocity. |
| 2 | `"Slash right!\\n"` | Performs the same 70-unit hull attack and damage calculation. If the victim has `FL_MONSTER` or `FL_CLIENT`, applies punch angles `z=-18, x=5` and subtracts `gpGlobals->v_right * 100` from victim velocity. |
| 3 | no slash sentence | Calls the position helper with the entity origin plus `0x50`, sets `MOVETYPE_FLY`, clears `FL_ONGROUND`, copies the precomputed vector at `this + 0x2d4` to `pev->velocity`, and sets `m_flNextJump` to engine time plus the recovered constant. |

The strings are confirmed in the original data section at
`0x100de66c` and `0x100de67c`. The disassembly shows that task 1 is the
left slash and task 2 is the right slash. The earlier interpretation of
`+0x70` and `+0x68` as unnamed entity fields was incorrect: those offsets
belong to the victim's `entvars_t` punch-angle vector in the HLSDK layout.
The third vector component is written at `+0x70` (z), and the first at
`+0x68` (x).

Both branches test the returned victim's flags with mask `0x28`
(`FL_MONSTER | FL_CLIENT`) before applying the punch-angle and lateral
knockback effects. The attack helper receives a 70-unit distance, slash
damage formed by converting the global skill-data float plus 10.0 to an
integer, and damage type `4` (`DMG_SLASH`). A missing victim skips the
victim effects and follows the miss-sound path. These are complete melee
attack tasks, not merely animation setup.

The task-3 launch branch adds exactly **3.0 seconds** to global engine time
for `m_flNextJump`. The referenced double-precision constant at
`0x100bade0` decodes to 3.0. This is the launch-task cooldown assignment;
the separate entry-time checks in the two range-attack methods still need to
be traced to determine whether they impose any additional timing constraints.


## 11. Ballistic multiplier and attack-check gates

The x87 sequence shared by both range-check methods can now be reduced without
guessing the engine's vector-helper semantics. The cvar lookup obtains
`sv_gravity` as `g`; the subsequent operations are:

```text
duplicate g
multiply duplicate by 0.5
compute 160.0 / (g * 0.5)
square root
multiply by original g
multiply by 0.00625
```

The resulting scalar is algebraically:

`sqrt(320 * g) * 0.00625 = sqrt(g / 80)`.

At the common gravity value of 800, this is approximately 3.1622777. The
routine multiplies each component of its prepared three-component displacement
vector by this scalar, then stores the resulting vector at `this + 0x2d4`.
The launch task copies that exact vector to `pev->velocity`. This is the
actual binary operation; the displacement vector's semantic endpoints and
the reason for the selected constants remain under investigation, so this
should not yet be rewritten as a conventional fixed-speed ballistic solver.

Additional entry gates recovered from the two functions:

- Both methods receive two stack arguments and compare the second argument
  against the float constant 128.0 at `0x100ba84c`. If that comparison
  takes the low-value branch, they additionally test bit `0x80000000` in
  the monster's field at `this + 0x254`.
- Both require a valid `m_hEnemy` handle and a jump timer that has elapsed.
- The second method first resolves the enemy and checks `FL_ONGROUND`
  (bit `0x200` in the enemy flags). If the enemy is airborne, it normally
  rejects the check. There is a separate early-success branch when the
  monster field at `this + 0xfc` has bit `0x20` set and the second
  argument passes the comparison against the small float constant at
  `0x100bad28` (approximately 0.0090625); that branch returns before the
  shared trajectory and hull-trace work.
- The shared trace path rejects a non-clear trace and a trace whose fraction
  is below the binary's full-fraction threshold of 1.0.

The launch cooldown is **3.0 seconds**, not 2.125 seconds. This value is
read as a double at `0x100bade0` and added directly to global engine time
in `StartTask` task 3.


## 12. Task-enum compatibility warning

The raw task IDs in the original schedule tables were compared with
`FWGS/hlsdk-portable/dlls/schedule.h`. The current portable header is **not
safe to use as a direct symbolic decoder for this binary**: its shared enum
assigns IDs 1, 2, and 3 to generic wait tasks, while the original fast-zombie
`StartTask` explicitly dispatches those same IDs to the left-slash,
right-slash, and leap-launch behaviors documented above. The numeric overlap
is therefore a version/enum compatibility issue, not proof that those
original tasks have the portable SDK meanings.

Consequently, no symbolic names from the current portable `schedule.h` are
assigned to the original schedule-table IDs in this document. In particular:

- `0x5a`, `0x5b`, and `0x5e` are present in the original schedule data;
  the first is the portable header's `LAST_COMMON_TASK` boundary, while the
  latter two exceed it. This comparison alone does not establish their
  original symbolic names.
- `0x5e` is confirmed to be custom-handled by the original fast-zombie
  `RunTask` method and appears in `FZombieJumpAttack`.
- The original class's complete task enum must be recovered from its own
  binary's dispatch logic and task-table references before C++ schedule
  definitions are written. Do not copy task names by numeric index from the
  current portable header.


## 13. Confirmed custom schedule-type dispatch

The byte lookup table at `0x10032A58` and its indirect jump table at
`0x10032A34` map the original `GetScheduleOfType` input values to these
custom schedules. The input range is 8 through 48; values not listed below
fall back to the base implementation.

| Original schedule type | Returned schedule | Additional condition |
|---:|---|---|
| `0x08` | `FZombieHide` | Only when the monster-state field at `this + 0x18c` equals 2; otherwise base fallback. |
| `0x09` | `FZombieHunt` | Unconditional custom return. |
| `0x12` | `FZombieTakeCoverFromEnemy` or `FZombieTakeCoverFromEnemy2` | If `pev->health` is greater than 30.0, returns `FZombieTakeCoverFromEnemy`; if health is less than or equal to 30.0, returns `FZombieTakeCoverFromEnemy2`. |
| `0x13` | `FZombieTakeCoverFromBestSound` | Unconditional custom return. |
| `0x17` | `FZombieJumpAttack` | Unconditional custom return. |
| `0x29` | `FZombieFail` | Only when the monster-state field equals 2; otherwise base fallback. |
| `0x2d` | `FZombieExposed` | Unconditional custom return. |
| `0x2e` | `FZombieJumpAttack` | Unconditional custom return. |
| `0x2f` | `FZombieJumpAttack` | Unconditional custom return. |
| `0x30` | `FZombieJumpLand` | Unconditional custom return. |

The ten schedule structures include `FZombieJump`, but this dispatcher
contains no case returning its table at `0x100de480`. Its lookup path is now
identified: the class overrides `ScheduleFromName` at RVA `0x00032140`, scans
the ten-entry schedule list at `0x100de524`, and falls back to the base
`ScheduleFromName` when no custom name matches. `FZombieJump` is therefore
reachable through schedule-name lookup; no `GetScheduleOfType` value is
assigned to it by the recovered switch.

The `GetSchedule` override at RVA `0x32870` uses these values directly:
it requests `0x30` or `0x2e` in the special movement/attack state path,
`0x13` in the enemy/sound condition path, `0x16` when the corresponding
condition bit is present, and `0x09` in the alternate enemy-state path.
Because `0x16` is not a custom case in the dispatcher, it deliberately
falls back to the base schedule implementation. The state and condition
fields are retained as raw offsets/bits here; their exact semantic names
remain unverified.

## 14. RunTask custom jump-attack transition and animation event

A further instruction-level pass over `RunTask` (RVA `0x00032770`) resolves
the custom task `0x5e` as an orientation and animation-transition path rather
than a direct velocity application.

1. The routine copies the separate target/direction vector at `this + 0x25c` to a temporary
   `Vector` and passes it to helper RVA `0x0005A770`.
2. That helper derives a direction relative to the entity's current
   `pev->origin`, calls the engine's vector-to-yaw function, and writes the
   result to `pev->ideal_yaw` (offset `+0xac`). A state value at
   `this + 0x238` selects one of three component-subtraction paths; the
   identity of that field and the semantic difference between those paths
   remain unconfirmed.
3. The task converts `pev->yaw_speed` to an integer and calls vtable offset
   `+0x118`. This matches the `CBaseMonster::ChangeYaw(int)` virtual in
   the portable SDK declaration. It is a turn-toward-target operation, not
   a launch-velocity write.
4. If the class field at `this + 0x74` is nonzero, the routine selects an
   animation sequence from the current `pev->frame`: frame equal to or below
   zero selects `fly_up`; frame greater than zero selects `fly_down` and
   resets the frame to zero. It resolves the sequence by
   name, runs the sequence-reset helper, then calls vtable offset
   `+0x1a8` (the class's `SetYawSpeed()` override).
5. When `pev->flags` contains `FL_ONGROUND` and condition bit
   `0x40000000` at `this + 0xfc` is clear, the routine writes `4` to
   `this + 0x194`. The exact member name for this field is retained as
   unresolved rather than assigning it a task-status name from inference.

The vector at `this + 0x25c` is a separate target/direction vector consumed
by the yaw calculation; it is not the saved `m_vecJumpVelocity` member.
The original save table identifies `m_vecJumpVelocity` at `this + 0x2d4`,
which is also the vector produced by the range-attack checks and copied by
`StartTask` into `pev->velocity`.

The corresponding `HandleAnimEvent` behavior is also now explicit:

- Event `0x25` writes `4` to `this + 0x194` when condition bit
  `0x40000000` is clear, then requests schedule type `0x2e`
  (`FZombieJumpAttack`).
- Event `0x5e` returns immediately and performs no additional operation.
- Other event IDs fall back to the base `HandleAnimEvent`.

## 15. Custom schedule-name lookup

The virtual routine at RVA `0x00032140` is the fast-zombie
`ScheduleFromName` override. It passes the requested name, the schedule
pointer array at `0x100de524`, and a count of 10 to helper RVA
`0x00028380`. That helper compares the requested string against each
schedule's name and returns the matching table. If no custom schedule matches,
the override delegates to the base `ScheduleFromName` routine at RVA
`0x00028360`.

The ten-entry array order is:

1. `FZombieFail`
2. `FZombieExposed`
3. `FZombieTakeCoverFromEnemy`
4. `FZombieTakeCoverFromEnemy2`
5. `FZombieTakeCoverFromBestSound`
6. `FZombieHide`
7. `FZombieHunt`
8. `FZombieJump`
9. `FZombieJumpAttack`
10. `FZombieJumpLand`

This resolves the earlier `FZombieJump` gap: its table is included in the
class's named-schedule lookup list, even though no recovered
`GetScheduleOfType` switch case returns it directly. The evidence supports
name-based lookup; it does not establish which external caller requests
`FZombieJump` by name.
## 16. Follow-up corrections: animation branch and task 0x5b

The frame comparison in the Fast Zombie `RunTask(0x5e)` branch was rechecked
against the x87 status flags and the zero-valued float constant at
`0x100ba490`. The branch direction is:

- `pev->frame <= 0.0`: resolve and set sequence `fly_up`.
- `pev->frame > 0.0`: resolve and set sequence `fly_down`, then write
  zero to `pev->frame`.

The sequence-reset helper is called in either path.

Task `0x5b` is not handled by the Fast Zombie's custom `RunTask` override.
The override only intercepts `0x26` and `0x5e`; all other IDs, including
`0x5b`, are delegated to the original base `CBaseMonster::RunTask` at
RVA `0x00084D50`.

The base method's dispatch accepts IDs 1 through `0x5b` and has a dedicated
jump-table target for `0x5b` at RVA `0x0008509D`. That branch:

1. Checks the integer field at `this + 0x220`; if nonzero, it returns
   without completing the task.
2. Tests condition bit `0x40000000` at `this + 0xfc`.
3. If that condition bit is clear, writes `4` to `this + 0x194`.
4. Calls the base task-state helper at RVA `0x000574F0`. That helper clears
   `this + 0x220`, resets the auxiliary counters/fields at `this + 0x1ac`
   and `this + 0x224`, sets the activity-valued field at `this + 0x238`
   to 1, and clears bit `0x20` in the integer at `this + 0x254`.

This establishes that `0x5b` is a base-runner task in the original binary,
not the vector-facing task suggested by the unrelated method at RVA
`0x00024030`. The latter method has a separate vtable reference and is not
the Fast Zombie's `RunTask` implementation. The exact symbolic enum name
for original task ID `0x5b` remains unresolved. Although the current portable
SDK places `LAST_COMMON_TASK` at `0x5a`, the original binary's base runner
explicitly dispatches `0x5b`; this is a version-specific task-table extension,
not evidence that the numeric ID can be renamed using the current header.

The vector read by Fast Zombie `RunTask(0x5e)` at `this + 0x25c` remains
a separate target/direction vector. The save table identifies the actual
`m_vecJumpVelocity` at `this + 0x2d4`.

## 17. Activity-field cross-check

The portable SDK `activity.h` defines activity values 11 and 12 as `ACT_STRAFE_LEFT` and `ACT_STRAFE_RIGHT`. The fast-zombie yaw helper's special branches for values 11 and 12 therefore correspond to those two activity values; they are not arbitrary numeric state IDs.

The surrounding binary code also reads `this + 0x238`, compares it with `this + 0x184`, and copies it into `this + 0x184` when they differ. In the portable `CBaseMonster` declaration, `m_Activity` and `m_IdealActivity` are consecutive `Activity` members. Independently, the fast-zombie visibility routine compares `this + 0x180` with 4 (`ACT_RUN`), supporting the mapping `this + 0x180` = `m_Activity` and `this + 0x184` = `m_IdealActivity` for this class layout.

This makes `this + 0x238` an activity-valued field that feeds the base `m_IdealActivity`; its exact original member name is still not recovered. The yaw helper's special handling for `ACT_STRAFE_LEFT` and `ACT_STRAFE_RIGHT` is consistent with selecting a facing direction while the monster is strafing. Keep the raw offset in the port until the custom member's declaration or save metadata identifies its name.


## 18. Save-table offsets: authoritative member mapping

The original class save table near VA `0x100de220` stores each custom member's type, name pointer, byte offset, and element count. Reading those descriptors directly confirms the following offsets (the names preserve the binary's spelling):

| Member | Save-table type | Offset | Count |
|---|---:|---:|---:|
| `m_flDiviation` | `FIELD_FLOAT` (0) | `0x2cc` | 1 |
| `m_flNextJump` | `FIELD_TIME` (15) | `0x2d0` | 1 |
| `m_vecJumpVelocity` | `FIELD_VECTOR` (7) | `0x2d4` | 1 |
| `m_iTargetRanderamt` | `FIELD_INTEGER` (10) | `0x2f4` | 1 |
| `m_iFrustration` | `FIELD_INTEGER` (10) | `0x2f8` | 1 |

This is the authoritative mapping for the named saved members and supersedes any earlier offset inferred only from code use. In particular, `this + 0x25c` is read as a vector by `RunTask(0x5e)`, but it is not the save-table member `m_vecJumpVelocity`; its own symbolic name remains unknown. The launch vector at `this + 0x2d4` is the one populated by the two range-check methods and consumed by `StartTask` task ID 3.

The `0x5b` task in Fast Zombie schedules is dispatched by the original base `CBaseMonster::RunTask` implementation after the Fast Zombie override falls through. The separate method at RVA `0x24030` is unrelated and must not be used to infer the Fast Zombie task's behavior.


## 19. Producer of the separate target vector at +0x25c

A cross-reference pass found a routine at RVA `0x00020D80` that writes the
three-component vector at `this + 0x25c`. This is separate from the Fast
Zombie's range-check launch vector `m_vecJumpVelocity` at `+0x2d4`.

The relevant path is:

1. The routine validates the monster's current health/state and invokes a
   virtual eligibility check at vtable offset `+0x88`.
2. It reads the enemy handle at `this + 0x100`. When an enemy is present,
   it obtains an enemy target point through a virtual call at vtable offset
   `+0xEC` and builds a target point from that result.
3. In the alternate branch it constructs a target point from the enemy's
   origin plus a fixed, gravity-scaled offset.
4. It writes the resulting three floats to `this + 0x25c`, then passes
   that vector to helper RVA `0x0005A770`, which derives
   `pev->ideal_yaw`.
5. It compares the resulting angular/dot value against two constants and
   sets condition bits `0x100` and/or `0x200` in `this + 0xfc`.

This identifies a real producer for the target/direction vector used by
Fast Zombie `RunTask(0x5e)`: the vector is not the launch velocity and is
not synthesized by the `0x5e` task itself. However, the current cross-
references do not yet prove that RVA `0x20D80` is invoked on the Fast Zombie
instance in the exact `FZombieJumpAttack` path. Treat the producer/consumer
relationship as a strong candidate pending call-chain confirmation, rather
than hardwiring it into the port.

The first task in `FZombieJumpAttack` remains raw ID `0x3d` with
`flData = 48.0`. Its original base-task dispatch still needs to be mapped;
the portable SDK's numeric task enum is not a safe substitute.


## 20. Reassessment of the +0x25c vector producer and task 0x3d

The previous section's tentative attribution of the vector producer to RVA
`0x20D80` needs a stricter qualification.

- RVA `0x20D80` is a shared routine with many call sites across the DLL.
  Its internal path includes code that can write a vector at `this+0x25c`
  and then call `0x5A770` to update ideal yaw.
- A call-site search found no direct call to `0x20D80` from the Fast
  Zombie methods around RVAs `0x31D00–0x32Axx`.
- Therefore it is **not established** that this shared routine produces
  the Fast Zombie's `+0x25c` value during `FZombieJumpAttack`. The
  earlier claim that it was the confirmed producer is withdrawn.

A separate dispatch inconsistency was exposed while tracing the first
`FZombieJumpAttack` task:

- Fast Zombie's `StartTask` override at RVA `0x31D30` handles raw IDs
  1, 2, and 3; all other IDs are passed to RVA `0x5AB50`.
- The routine at `0x5AB50` has explicit dispatch for task IDs in the
  1000–1010 range and several IDs above 2000. A raw value of `0x3d`
  does not match those cases and reaches its fallback diagnostic path.
- Yet the schedule data previously decoded as `FZombieJumpAttack`
  contained task ID `0x3d` with parameter `48.0`, followed by
  `0x5e`. These observations do not yet form a consistent execution
  path if `0x3d` is passed unchanged to this StartTask implementation.

Consequently, the semantics of `0x3d` and the exact producer of
`+0x25c` remain unresolved. The next step is to verify the schedule
structure layout and the task-ID representation at the point where the
current task is loaded, rather than assigning a guessed symbolic name or
assuming that the decoded raw table value is passed unchanged.


## 21. Verifying the FZombieJumpAttack schedule record layout

The schedule descriptor and its task array were re-read directly from the
original DLL's data section. This confirms that the earlier `0x3d` value
was not caused by starting the decode at the wrong address.

For `FZombieJumpAttack`:

- Descriptor address: `0x100DE4A8`.
- Task-array pointer stored at descriptor `+0x00`: `0x100DE498`.
- Task count at descriptor `+0x04`: `2`.
- Name pointer at descriptor `+0x10`: `0x100DE55C` (`FZombieJumpAttack`).
- The two task records are each 8 bytes:
  - `0x100DE498`: `iTask = 0x3d`, `flData = 48.0f`.
  - `0x100DE4A0`: `iTask = 0x5e`, `flData = 0.0f`.

The adjacent `FZombieJump` descriptor at `0x100DE480` has a task count
of 3 and points to its own task array at `0x100DE468`. This confirms the
descriptor layout is consistent across these two schedules.

The schedule getter returns the descriptor address `0x100DE4A8` for
schedule types `0x17`, `0x2e`, and `0x2f`; it does not rewrite the task
records. The stored `0x3d` is therefore genuinely present in the
returned schedule data.

The unresolved issue is now narrower: the task scheduler's execution path
must explain how this stored task ID is handled, because the Fast Zombie
`StartTask` override at `0x31D30` only intercepts IDs 1–3 and delegates
`0x3d` to `0x5AB50`, whose inspected dispatch does not contain a case
for `0x3d`. No task-ID remapping has been observed yet. Do not silently
replace `0x3d` with a guessed portable-HLSDK task constant.


## 22. Corrected virtual-method mapping: StartTask and HandleAnimEvent were swapped

A re-check of the call targets and diagnostic strings exposed an important
method-label error in the earlier vtable analysis.

- Fast Zombie RVA `0x31D30` calls RVA `0x5AB50` for unhandled IDs.
  The latter prints the literal diagnostic
  `"Unhandled animation event %d for %s\n"`. Therefore `0x31D30`
  is the Fast Zombie's `HandleAnimEvent` override, and `0x5AB50`
  is the base animation-event handler—not base `StartTask`.
- Fast Zombie RVA `0x32730` handles task-like IDs `0x25` and `0x5e`,
  and delegates other IDs to RVA `0x853F0`. The latter is the base
  task-start dispatcher, so `0x32730` is `StartTask`.
- Fast Zombie RVA `0x32770` handles IDs `0x26` and `0x5e`, and
  delegates other IDs to RVA `0x84D50`, the base task-run dispatcher.
  Thus `0x32770` is `RunTask`.

This corrects the earlier labels in the vtable notes:
`StartTask = 0x32730`, `RunTask = 0x32770`,
`HandleAnimEvent = 0x31D30`.
The previously reported RVA `0x31D30` cases 1, 2, and 3 are animation
events, not StartTask task IDs. Its left/right slash traces therefore
belong to the animation-event path.

### Consequence for FZombieJumpAttack task 0x3d

The apparent dispatch contradiction is resolved: `0x3d` is passed by
Fast Zombie `StartTask` at RVA `0x32730` to base StartTask RVA
`0x853F0`, whose dispatch table covers task IDs 1 through `0x5a`.
The prior claim that `0x3d` fell into the default diagnostic branch
of `0x5AB50` was based on the swapped method labels and is withdrawn.

The exact base StartTask jump-table target for task `0x3d` still needs
to be decoded to identify what the `48.0` parameter does.


### Task 0x3d decoded: set the task-failure schedule

The base StartTask jump table at RVA `0x853F0` uses index
`taskId - 1`. For task ID `0x3d` (index `0x3c`), the table resolves
to RVA `0x864D5`.

That handler performs:

1. Read the task's `flData` float from task record `+0x04`.
2. Convert it to an integer through helper RVA `0xAA320`.
3. Store the integer at monster member `this + 0x294`.
4. Check the task-failed condition bit `0x40000000` and continue the
   common StartTask completion path.

The consumer of `this+0x294` is visible in the schedule/task-failure
handling code at RVA `0x84C35`: when the task-failed condition is set
and the current/ideal schedule fields match, it reads `this+0x294`.
If nonzero, it passes that value to virtual slot `+0x174`
(`GetScheduleOfType`); if zero, it requests schedule type `0x29`.

Therefore, for `FZombieJumpAttack` the first task
`(0x3d, 48.0)` sets the task-failure schedule override to integer 48
(`0x30`). Fast Zombie's `GetScheduleOfType(0x30)` returns
`FZombieJumpLand`. This is not a jump-velocity or distance parameter:
it selects the recovery/landing schedule if the jump-attack task fails.

The field at `this+0x294` is consequently identified by behavior as the
task-failure schedule override. Its exact original C++ member name has
not yet been recovered.

This resolves the first half of `FZombieJumpAttack`:
- Task `0x3d, 48.0`: configure failure schedule as `FZombieJumpLand`.
- Task `0x5e, 0`: enter the Fast Zombie's custom jump-attack task path;
  its per-frame behavior is handled by `RunTask(0x5e)`.


## 23. Confirmed Fast Zombie producer for the +0x25c target vector

The earlier uncertainty about the producer can now be narrowed substantially.
The Fast Zombie vtable contains the pointer `0x10020D80` at vtable byte
offset `0x2c` (slot 11). This is the same routine that writes
`this+0x25c`, `+0x260`, and `+0x264`.

Inside RVA `0x20D80`:

- It first calls virtual slot `+0x88` as an eligibility check.
- It examines the supplied entity/trace arguments.
- On one valid-target branch, it copies a three-float point from the
  supplied object at `+0x08` into the Fast Zombie's `this+0x25c`.
- On the alternate branch, it constructs a point from the monster origin
  plus a scaled direction vector, then stores that point in the same
  three-float field.
- It calls `0x5A770` with the stored point to update ideal yaw.
- It sets condition bits `0x100` and/or `0x200` based on the supplied
  distance/angle value.

This proves that RVA `0x20D80` is present in the Fast Zombie vtable and
is a genuine producer of the vector consumed by `RunTask(0x5e)`. The
symbolic C++ method name and the exact caller that supplies its arguments
are still not established. The previous statement that no direct Fast
Zombie vtable connection existed is superseded by this vtable evidence.

## 24. Corrected frame threshold in RunTask(0x5e)

The frame comparison in Fast Zombie `RunTask` RVA `0x32770` uses the
64-bit floating-point constant at `0x100BA490`, which decodes to
`0.8`, not zero.

- It compares `pev->frame` (`pev + 0x128`) against `0.8`.
- If frame is less than or equal to 0.8, it resolves and assigns sequence
  `fly_up`.
- If frame is greater than 0.8, it resolves and assigns sequence
  `fly_down`, then explicitly resets `pev->framerate` (`pev + 0x130`)
  to zero.
- Both branches then call the sequence/activity update helpers and the
  virtual method at vtable offset `+0x1A8` when the associated entity
  pointer at `this+0x74` is non-null.

This supersedes the earlier note that used a zero frame threshold and
reversed the sequence branch interpretation.

After the sequence handling, the task checks the entity flags at
`pev + 0x1A4`: if `FL_ONGROUND` (bit `0x200`) is set and the
task-failure condition bit `0x40000000` is clear, it writes `4` to
`this+0x194`. This is the observed task-failure/state transition gate;
the symbolic member name at `+0x194` remains unconfirmed.


## 25. Correction: the 0.8 frame comparison branches the opposite way

A direct re-read of the x87 condition flags in `RunTask(0x5e)` RVA
`0x32770` shows that the previous section's sequence branch direction
was reversed.

The code executes:

```asm
fld     dword ptr [pev+0x128] ; frame
fcomp   dword ptr [0x100BA490] ; 0.8
fnstsw  ax
test    ah, 0x41
jne     fly_down_branch
```

For `frame <= 0.8`, x87 sets C0 and/or C3, so `AH & 0x41` is nonzero
and execution selects `fly_down`. For `frame > 0.8`, those bits are
clear and execution selects `fly_up`.

Correct behavior:

- `frame <= 0.8`: resolve and assign `fly_down`, then set
  `pev->framerate = 0`.
- `frame > 0.8`: resolve and assign `fly_up`; framerate is not
  explicitly zeroed in this branch.

This supersedes the branch direction stated in section 24. The constant
is still confirmed as 0.8.

## 26. More precise evidence for the +0x25c vector method

The Fast Zombie vtable at `0x100C078C` has RVA `0x20D80` at slot 11
(byte offset `0x2c`). Its body confirms writes to all three components
of `this+0x25c`:

- When the first pointer argument is non-null and passes its validity
  checks, the method copies the three-float point beginning at
  argument-pointer `+0x08` into `this+0x25c`.
- Otherwise, it constructs a point by adding a scaled global direction
  vector to the monster's origin, then stores the resulting three floats
  at `this+0x25c`.
- It calls `0x5A770` with that stored vector and sets condition bits
  `0x100` / `0x200` according to the distance-like float argument
  compared with constants.

The method has four stack arguments (`ret 0x10`). It also performs
additional checks on entity flags, an entity/trace pointer, and monster
state before reaching the vector-write path. The exact C++ method name
and the semantic names of all four parameters remain unknown.

The vtable entry proves the method belongs to the Fast Zombie's virtual
interface. It does not by itself identify which AI schedule/task invokes
it at runtime; the call path remains an open item.


## 27. Fast Zombie's think callback and target-search helper

The Fast Zombie Spawn path assigns its entity think callback to RVA
`0x0000A0B0` (the callback pointer is written to the entity's think
member at `this+0x1c`). This callback is part of the same custom logic
that consumes the saved Fast Zombie fields.

Evidence from the callback:

- It reads `m_flDiviation` at `this+0x2cc` and compares it with the
  current global time. When the value is active and has expired, it
  performs a virtual call at target-entity vtable offset `+0x2c` and
  sets `m_flNextJump` at `this+0x2d0` to `3.0`.
- In a different path, it invokes helper RVA `0x0000A840`, passing an
  output float pointer. This helper builds a candidate search volume
  around the monster's origin (with a vertical offset), calls entity
  search helper RVA `0x000A01F0`, and iterates the returned candidates.
- Candidate filtering rejects the Fast Zombie itself, checks a virtual
  relationship/eligibility method at offset `+0x120`, and rejects
  candidates whose pev deadflag at `+0x170` is nonzero. It returns the
  first candidate that passes.
- The caller uses the returned candidate together with the custom
  fields `this+0x2d4` and `this+0x2dc`; if a suitable candidate and
  required state are present, it updates target-related state and
  proceeds through the jump/attack preparation path. If not, it updates
  the corresponding retry/approach state.

The helper `0xA840` is therefore a candidate-entity search/filter,
not the range-attack velocity constructor previously analyzed in the
Fast Zombie range-check methods. Its exact symbolic method/helper name
and the precise meaning of its output float remain unknown.

### Relationship to the target vector at +0x25c

The think callback contains a virtual call through an entity pointer's
vtable offset `+0x2c`, but the call receiver is the resolved candidate/
target entity, not unambiguously the Fast Zombie instance. It is not
sufficient evidence that this call populates the Fast Zombie's own
`+0x25c` vector. The confirmed facts remain:
- RVA `0x20D80` writes its own instance's `+0x25c` vector.
- Fast Zombie's vtable has RVA `0x20D80` at slot 11.
- The exact runtime caller that invokes this method on the Fast Zombie
  itself is still unresolved.

Do not merge the candidate-search helper's output with
`m_vecJumpVelocity` (`+0x2d4`) or the target/direction vector
(`+0x25c`).


## 28. Full Think callback target-selection and approach state (RVA 0xA0B0)

A complete pass over RVA `0xA0B0` and its call to candidate search helper
`0xA840` reveals the following control flow.

### Initial target validation

- The callback resolves the current target through the monster's handle
  at `this+0x100`.
- It invokes the target's virtual method at vtable offset `+0x88`.
- If the target fails this check, the callback clears `this+0x2d8`,
  clears the target handle through helper `0x18800`, and returns.
- If the target passes, it rechecks the target and its pev deadflag
  (`pev+0x170`). A nonzero deadflag causes the same target-clear path.

### Existing target: approach/height correction

When the target remains valid, the callback reads the target origin and
builds an adjusted point using the target's yaw (`pev+0x54`), sine and
cosine, and fixed scale constants. It updates the custom float at
`this+0x2c8` by subtracting a fixed step, and adjusts the temporary
target point's vertical component by the corresponding fixed step.

It then compares a vertical difference against a constant. If the
difference exceeds the threshold, it:
- clears `this+0x2d8`;
- calls the global entity/trace creation helper with a fixed parameter
  set (including `0.8`, `1.0`, and `100`);
- calls the target's virtual method at vtable offset `+0x44`;
- sets `this+0x2cc` to current time plus a fixed delay;
- if the returned entity pointer is non-null, calls its virtual method
  at offset `+0x1e4` with the Fast Zombie entity pointer;
- requests schedule type `0x23` through the Fast Zombie's vtable slot
  `+0x198`.

If the vertical difference is within the threshold, it calls helper
`0xA11D0` with the Fast Zombie pev and target pev, then continues into
the common approach/turn code.

### No current target: retry and state selection

If there is no current target, the callback invokes the target's
virtual method at offset `+0x44` on the resolved target candidate path.
When the saved time at `this+0x2cc` is not the sentinel `-1.0` and
has not expired, it takes the wait/retry branch. Once expired, it can
call the target's virtual method at `+0x2c` and set
`this+0x2d0 = 3`.

When no candidate is available, the callback asks the global game-rule
helper for state values and selects among several sound/sentence paths.
The selected sentence is played with the same sound-emission helper;
the exact sentence meanings are retained as string references in the
original DLL and are not inferred here.

### Candidate accepted: jump/attack preparation

After helper `0xA840` returns a candidate:

1. The callback checks raw member `this+0x2d4` for nonzero.
2. It calls candidate vtable slot `+0xE8`; a false result returns to
   the common approach logic.
3. It plays the candidate-acquired sentence and calls helper
   `0x58530` with another embedded sentence.
4. It writes `-20.0` to `this+0x2dc`.
5. It resolves the candidate's pev and sets the candidate pev field
   at `+0x108` to `5`.
6. It copies two global three-float vectors into candidate pev offsets
   `+0x20` and `+0x2c`, and copies the Fast Zombie pev origin
   components into candidate pev origin offsets `+0x08` and
   `+0x0c` (the third component is handled by the preceding target
   vector operation).
7. It sets `this+0x2d8 = 1`, resets `this+0x2cc = -1.0`, calls
   candidate vtable slot `+0xF0` with an output vector, and stores
   Fast Zombie origin Z minus the returned Z value in `this+0x2c8`.

If no candidate is accepted, the callback compares `this+0x2c8` with
the vertical search output. Depending on the comparison, it either
clears raw `this+0x2d4` and increments `this+0x2c8` by a fixed step,
or sets raw `this+0x2d4 = 1` and copies the output float into
`this+0x2c8`.

The callback then passes `-(this+0x2dc + this+0x2c8)` to helper
`0x5650`, followed by a call to helper `0x52E0` with constant
`0.1`.

### Important unresolved layout issue

The range-attack code and save table identify `this+0x2d4` as the
12-byte `m_vecJumpVelocity`. However, Think RVA `0xA0B0` also tests
and writes the first 32-bit word at `this+0x2d4` as a boolean-like
0/1 state. The raw instructions are clear, but the apparent overlap
cannot yet be explained safely. It may reflect a union/state reuse or
an incomplete understanding of the class layout/call context. Do not
implement this field as both a vector and a boolean until its lifetime
and write sites are reconciled.

Likewise, offsets `+0x2c8`, `+0x2d8`, and `+0x2dc` are accessed by
this callback but are not among the five custom members previously
identified in the save table. Their symbolic names remain unknown.


### Correction to candidate pev field interpretation (section 28)

The candidate pev writes in RVA `0xA0B0` were previously described too
loosely. Using the standard GoldSrc `entvars_t` layout:

- `pev+0x108` is the Y component of `mins`, not `movetype`.
  The callback sets this component to `5.0`.
- The three-float block at `pev+0x20` is `oldorigin`.
- The three-float block at `pev+0x2c` is the beginning of `velocity`.
- The callback copies the two global vectors into those respective
  three-float blocks.
- It copies only the Fast Zombie's origin X and Y values into the
  candidate's origin X and Y fields (`pev+0x08`, `pev+0x0c`);
  this code path does not write candidate origin Z.

This is a direct field-layout correction; the exact gameplay intent of
the unusual candidate pev modifications is still not named.


## 29. Reconcile +0x2d4: it is a vector with a separate boolean-like use

A direct comparison of the Fast Zombie's range-check methods, Think
callback, save table, and StartTask code clarifies the apparent overlap.

### Range-check writes a full vector

Both `CheckRangeAttack1` (RVA `0x32170`) and
`CheckRangeAttack2` (RVA `0x32380`) calculate a three-component
trajectory/displacement vector and write all 12 bytes at
`this+0x2d4`, `+0x2d8`, and `+0x2dc`. They return true after the
write. The save table independently declares this 12-byte member as
`FIELD_VECTOR` named `m_vecJumpVelocity`.

### StartTask(3) consumes all three components

Fast Zombie `StartTask` is RVA `0x32730`. Its task-ID-3 branch:
- calls helper `0xA05E0` with the entity's pev field at `+0x50`;
- writes `6` to pev offset `+0x108`;
- clears `FL_ONGROUND` in pev flags at `+0x1a4`;
- copies all 12 bytes of `this+0x2d4` into pev offset `+0x20`;
- sets `m_flNextJump = current time + 3.0`.

The destination is **pev+0x20**, not pev+0x2c. Under the standard
GoldSrc `entvars_t` layout this is the `oldorigin` vector, whereas
`velocity` begins at `pev+0x2c`. Therefore the earlier statement that
StartTask(3) copies `m_vecJumpVelocity` directly into `pev->velocity`
is incorrect and is withdrawn. The exact reason the original code places
this vector in `oldorigin` while setting pev+0x108 to 6 still needs
further mapping; do not translate the destination to velocity.

### Think uses the first component as a state test

Think RVA `0xA0B0` checks the DWORD at `this+0x2d4` for zero/nonzero
before accepting a candidate. In the no-candidate branch it writes
`0` or `1` to that first DWORD while leaving the other two components
untouched. This is a boolean-like use of the vector's X component, but
does not invalidate the saved `FIELD_VECTOR` declaration or the
range-check writes to all three components.

The safe interpretation is that the original class reuses the first
component as a state gate in this Think path, while the same 12-byte
storage is populated as a vector by successful range checks. Whether
this is intentional union/lifetime reuse or a compiler-level class
layout artifact remains unresolved. Keep the raw 12-byte storage and
preserve the exact write order; do not model it as a standalone bool.

### The 0x23 virtual call is not yet a proven schedule request

Think's height-mismatch branch pushes `0x23` and calls vtable byte
offset `+0x198`. In the Fast Zombie vtable this slot points to RVA
`0x5C500`. That method calls base RVA `0x84B20`, reads
`this+0x18c`, tests monster condition bits, and updates/returns
`this+0x190`. It does not visibly consume the stack argument `0x23`
in its body.

Therefore the earlier description of this operation as an established
"request Schedule type 0x23" is too strong. The raw call is confirmed,
but its semantic meaning and the reason the caller pushes `0x23`
remain unresolved. Do not implement it as `GetScheduleOfType(0x23)`
without further proof.


## 30. Identify the vtable +0x198 call target and retract the Schedule 0x23 claim

The Fast Zombie vtable entry at byte offset `+0x198` resolves to RVA
`0x5C500`. Its body calls RVA `0x84B20`, then uses:

- `this+0x18c` as the current monster-state value;
- `this+0x190` as the ideal-state result;
- condition bits at `this+0xfc` and the condition-mask data at
  `this+0x198`.

The base helper `0x84B20` reads the condition-mask record and intersects
its mask with `this+0xfc`. The override then selects/updates
`this+0x190` from the current monster state and matching conditions.
The virtual call is therefore part of state resolution, not a confirmed
`GetScheduleOfType` call.

The caller at Think RVA `0xA0B0` pushes `0x23` before invoking this
slot, but RVA `0x5C500` does not read a stack argument. The previous
claim that this requests Schedule type `0x23` is withdrawn. The raw
argument/call sequence is preserved as an unresolved calling-context
detail; do not reproduce it as a schedule-type request.

## 31. Corrected interpretation of StartTask(3) storage

The Fast Zombie `StartTask` override at RVA `0x32730` has a distinct
task-ID-3 branch. It copies the three floats from
`this+0x2d4..0x2dc` to the entity's pev offset `+0x20`, which is
`entvars_t::oldorigin` in the standard GoldSrc layout. It does **not**
write those values to pev velocity at `+0x2c`.

The same branch writes integer `6` to pev offset `+0x108` and clears
bit `0x200` in pev flags at `+0x1a4`. The meaning of pev offset
`+0x108` has not been independently verified against the exact
original SDK structure used by this DLL, so it is retained as a raw
offset/value pair.

This also means the previous correction in section 28 calling
`pev+0x108` the Y component of mins was unsupported and is withdrawn.
Likewise, the earlier claim that Think's write to candidate
`pev+0x108` sets `mins.y` is withdrawn. Until the precise entvars
layout is matched, describe both as writes to raw pev offset `+0x108`.

### Current proven lifecycle of the 12-byte member

1. Range-check methods write a complete three-float vector to
   `this+0x2d4..0x2dc`.
2. Think tests the first DWORD at `this+0x2d4` as a nonzero gate.
3. Some Think branches write only `0` or `1` to that first DWORD.
4. StartTask task 3 copies all 12 bytes to pev `oldorigin`.

The save-table type remains `FIELD_VECTOR`; do not collapse the field
to a boolean or redirect it to pev velocity.


## 32. Exact entvars_t offset mapping: restore the velocity interpretation

The previous sections 28–31 incorrectly mapped the GoldSrc pev offsets.
This was caused by shifting the vector-field offsets by 0x0c. The
portable HLSDK `engine/progdefs.h` `entvars_t` declaration was checked
field-by-field, and the observed Zombie Edition writes independently
match its layout:

| pev offset | entvars_t field | Validation in this DLL |
|---:|---|---|
| `+0x08` | `origin.x` | Think writes candidate X |
| `+0x0c` | `origin.y` | Think writes candidate Y |
| `+0x20` | `velocity.x` | StartTask(3) copies the jump vector here |
| `+0x2c` | `basevelocity.x` | Think copies a global vector here |
| `+0x68` | `punchangle.x` | slash event applies hit reaction |
| `+0x70` | `punchangle.z` | slash event applies hit reaction |
| `+0x108` | `movetype` | Spawn writes 3; StartTask(3) writes 6; Think writes 5 |
| `+0x10c` | `solid` | Spawn writes 3 (`SOLID_SLIDEBOX`) |
| `+0x1a4` | `flags` | code tests/clears `FL_ONGROUND` |

This mapping also matches the original Spawn code: it writes `0` to
pev `movetype` (`+0x108`) and `3` to pev `solid` (`+0x10c`).
Do not substitute the later task-time movement values into Spawn.

### Correct StartTask(3) behavior

Fast Zombie `StartTask` RVA `0x32730`, task ID 3:
1. Calls helper `0xA05E0` with pev angles at `+0x50`.
2. Writes `6` to pev `movetype` (`+0x108`), i.e. `MOVETYPE_TOSS`
   under the HLSDK constants.
3. Clears `FL_ONGROUND` in pev flags at `+0x1a4`.
4. Copies all 12 bytes of `this+0x2d4..0x2dc` to pev velocity
   `+0x20..+0x28`.
5. Sets `m_flNextJump = current time + 3.0`.

Thus the original does copy `m_vecJumpVelocity` into `pev->velocity`.
The withdrawal in sections 29 and 31 was incorrect and is superseded.

### Correct Think candidate mutation

In Think RVA `0xA0B0`, the accepted candidate entity is modified as
follows:
- `pev+0x108 = 5`: `MOVETYPE_FLY`.
- `pev+0x20..+0x28`: copied from global vector at
  `0x100F16F0..0x100F16F8` (candidate velocity).
- `pev+0x2c..+0x34`: copied from the same global vector
  (candidate basevelocity).
- `pev+0x08` and `pev+0x0c`: candidate origin X/Y are replaced with
  the Fast Zombie's origin X/Y. This path does not write candidate Z.

The earlier claims that `pev+0x20` is `oldorigin`,
`pev+0x2c` is `velocity`, or `pev+0x108` is a mins component are
withdrawn. Section 31's claim that StartTask(3) does not set velocity
is also withdrawn.

### Meaning of the +0x2d4 state test

The save table and both range-check methods establish
`this+0x2d4..+0x2dc` as a 12-byte vector. Think checks its first
component for nonzero as a readiness gate, and some no-candidate paths
write only that first component to 0 or 1. Successful range checks then
replace the entire vector with the calculated jump vector. This is
consistent with a vector whose first component is also used as a
boolean-like validity marker at certain points in the AI lifecycle; it
does not justify changing the field's type to bool.


## 33. Think's final per-frame calls: bone controller and frame advance

The two helpers at the end of Think RVA `0xA0B0` are now identified
from their actual engine-facing behavior.

### Helper RVA 0x5650

- Resolves the entity's studio model through the engine model interface.
- Passes the model/controller metadata, controller index and requested
  value to helper RVA `0x5F20`.
- `0x5F20` locates the requested bone controller in the model
  controller table, converts the requested value into the controller's
  0–255 range, clamps it, and writes the byte into
  `pev->controller[index]` (pev offset `+0x13c`).

Therefore Think's call:
`0x5650(-(this+0x2dc + this+0x2c8), 0)`
updates a studio bone-controller value. The exact controller index is
read from the Fast Zombie instance's member at `this+0x68`; its
symbolic name and corresponding model bone/controller label remain
unverified.

### Helper RVA 0x52E0

This helper updates the animation fields:
- `pev+0x130`: frame
- `pev+0x134`: animtime
- `pev+0x138`: framerate

It compares the supplied interval against the animation timing state,
clamps/advances the frame, and updates animtime. Think calls it with
`0.1`, so this is the Fast Zombie's per-think animation frame-advance
step.

This explains why `this+0x2dc` and `this+0x2c8` are combined before
the call to `0x5650`: the result is an animated controller input, not
a direct movement vector or a request to change the schedule.

### Combined Think behavior now established

The end of Think performs:
1. Compute the controller value from `-(+0x2dc + +0x2c8)`.
2. Apply it to the configured studio bone controller.
3. Advance the model animation using a 0.1-second interval.

The member at `this+0x2dc` is therefore used as a controller baseline
in Think, even though the save table also includes it as the Z component
of the 12-byte `m_vecJumpVelocity` vector. This is another observed
reuse of the same storage across AI/animation phases; preserve the raw
member and its phase-specific accesses.


### 30.1 Identify slot +0x198 as GetIdealState

The method at vtable byte offset `+0x198` (RVA `0x5C500`) matches
the portable HLSDK virtual `CBaseMonster::GetIdealState()` signature
and behavior: it evaluates current monster state and condition masks,
then returns/updates `m_IdealMonsterState`. The base helper at RVA
`0x84B20` performs the condition-mask intersection used by this
decision.

Accordingly, the call in Think RVA `0xA0B0` is a call to
`GetIdealState`, not a schedule-selection function. The extra pushed
constant `0x23` is not read by the override body and must not be
interpreted as a schedule ID. The corresponding Spawn call pushes
`1` before invoking the same slot; that value is likewise not consumed
by the override.

This identifies the method despite the unexplained extra stack values:
the method body itself has no stack-argument reads and returns the
ideal-state value in `this+0x190`.


## 34. Critical correction: RunTask(0x5e) selects flight animation from vertical velocity, not frame

The instruction at RVA `0x327D7` reads `[pev+0x28]`. In the
confirmed GoldSrc `entvars_t` layout, this is `velocity.z`, not
`frame` (frame is at `pev+0x130`).

The comparison against `0.8` therefore means:

- `velocity.z > 0.8`: select sequence `fly_up`.
- `velocity.z <= 0.8`: select sequence `fly_down`, then explicitly
  set `pev->framerate = 0`.

This is a flight-direction animation choice based on vertical velocity.
All earlier statements that this branch compares `pev->frame`, or that
the threshold is a frame-position threshold, are withdrawn.

The remainder of custom RunTask(0x5e) is unchanged:
- Copy the target/direction vector at `this+0x25c` into a temporary
  vector and call `0x5A770` to update ideal yaw.
- Read `pev->yaw_speed` at `+0xb0`, convert it through
  `0xAA320`, and call virtual `ChangeYaw` at vtable byte offset
  `+0x118`.
- If the associated entity pointer at `this+0x74` is non-null, update
  the flight sequence and activity.
- When `FL_ONGROUND` is set and condition bit `0x40000000` is clear,
  write `4` to `this+0x194`, allowing the task runner to advance.

Also, the initial compare in custom RunTask RVA `0x32770` sends task
ID `0x26` directly to base `CBaseMonster::RunTask` at RVA
`0x84D50`. Only task ID `0x5e` is handled by the custom flight branch;
the prior wording that both IDs are custom-handled is inaccurate.

## 35. Verified jump launch and landing loop

The Fast Zombie custom `StartTask` is RVA `0x31D30` (vtable slot 66).
Its task ID 3 branch is the actual jump-launch operation:

1. Calls helper `0xA05E0` with `pev->angles` at `+0x50`.
2. Sets `pev->movetype = 6` (`MOVETYPE_TOSS`).
3. Clears `FL_ONGROUND`.
4. Copies the full `m_vecJumpVelocity` (`this+0x2d4..0x2dc`)
   into `pev->velocity` (`pev+0x20..0x28`).
5. Sets `m_flNextJump` to current time + 3.0 seconds.

The custom jump-attack schedule is:
`FZombieJumpAttack = [(0x3d, 48), (0x5e, 0)]`.

- Task `0x3d` is the base StartTask operation that stores failure
  schedule type 48 in `this+0x294`.
- Task `0x5e` is the custom RunTask flight controller. It continuously
  turns toward `this+0x25c`, selects `fly_up`/ `fly_down` from
  vertical velocity, and completes after the entity is grounded.
- The task-failure/ground transition uses the existing condition bit
  `0x40000000` and writes `4` to `this+0x194` when the landing
  completion gate passes.

Schedule type `0x30` resolves to `FZombieJumpLand`. The landing
schedule's first task `(0x3d,45)` therefore installs failure schedule
45 before the remaining landing tasks execute. The remaining raw tasks
are still being mapped individually; do not assign guessed symbolic
names to `0x3b`, `0x59`, `0x49`, `0x13`, `0x5a`, `0x5b`,
or `0x1f`.


## 36. First landing-schedule task IDs mapped to their base StartTask effects

The base `StartTask` jump table at RVA `0x853F0` was indexed using
the original task IDs from `FZombieJumpLand`. The following effects are
directly visible in the selected branches:

| JumpLand task | Data | Base StartTask target | Confirmed effect |
|---|---:|---:|---|
| `0x3d` | 45 | `0x864D5` | Converts data to integer and stores it in `this+0x294` (failure schedule type) |
| `0x3b` | 1 | `0x85C48` | Converts data to integer and stores it in `this+0x184` (ideal activity) |
| `0x59` | `-2147483648.0` | `0x8547A` | Converts data to an integer bit mask and ORs it into `this+0x254` |
| `0x5a` | `-2147483648.0` | `0x8549F` | Converts data to an integer bit mask and clears those bits from `this+0x254` |

The paired `0x59` / `0x5a` operations set and then clear the same
bit-mask value in the custom member at `this+0x254`. For the supplied
data, the float-to-int helper is asked to convert the signed
`-2147483648.0` sentinel; the resulting machine-level mask should be
preserved exactly rather than replaced with a guessed named condition.

The base StartTask dispatch table is version-specific: these raw IDs do
not line up reliably with the current portable SDK's shared-task enum.
Do not label `0x3b`, `0x59`, or `0x5a` using current SDK enum names.

### Remaining JumpLand tasks

- `0x49` (data 0): resolves the current target handle, queries target
  virtual methods at vtable byte offsets `+0x1b8` and `+0x1b0`,
  passes target/monster origin vectors to helper `0x5B780`, and sets
  `this+0x17c` to current time plus task data when the helper succeeds.
  Exact symbolic task name remains unknown.
- `0x13` (data 0): calls helper `0x05410` with value 4, updates
  `this+0x238` to 4 or 3 according to its return, and may mark task
  status `this+0x194 = 4` when the task-failure bit is clear.
- `0x1f` (data 0): enters the base StartTask branch at RVA `0x85966`,
  which uses the monster's stored vector at `this+0x25c` and continues
  through shared target/route helpers. Its exact symbolic task name
  remains unresolved.
- `0x5b` (data 0): is outside the base StartTask dispatch range
  (`0x01..0x5a`). Its execution in the landing schedule therefore
  relies on the engine's task dispatch/failure behavior or an alternate
  path; do not assume it is handled by base StartTask. Its base
  RunTask branch at RVA `0x8509D` is separately confirmed.

The landing schedule's final `0x3d,22` overwrites the failure schedule
with type 22 after the preceding landing tasks have run.


## 37. Landing task 0x5b is a wait-for-custom-route completion gate

The base `RunTask` branch for raw task ID `0x5b` at RVA
`0x8509D` can now be described precisely:

1. If `this+0x220` is nonzero, return without completing the task.
2. Otherwise, if `COND_TASK_FAILED` (`0x40000000`) is clear, write
   `TASKSTATUS_COMPLETE = 4` to `this+0x194`.
3. Call helper `0x574F0` to clear the custom movement state.

Helper `0x574F0` calls `0x57520`, which clears `this+0x1ac` and
`this+0x224`; it then clears `this+0x220`, clears bit `0x20` in
`this+0x254`, and sets `this+0x238 = 1`.

The state setup helper family confirms that `+0x220` represents an
active custom movement/route operation:
- `0x57760` stores its first argument in `+0x238`, second argument
  in `+0x228`, sets `+0x220 = 1`, then calls `0x57560`.
- `0x57790` stores mode/state in `+0x238`, flags in `+0x228`,
  sets `+0x220 = 0x20`, copies a supplied destination vector to
  `+0x22c`, then calls `0x57560`.
- `0x57530` checks the current custom route entry using
  `+0x224` and the route array rooted at `+0x1ac`; it reports
  unavailable/completed when there is no active entry or no active
  movement state.

Thus task `0x5b` is a completion wait for the custom movement/route
operation, not an ordinary animation task. Its exact original enum
name remains unknown, but its behavior is established.

## 38. Landing task 0x49 starts a custom movement operation

Base StartTask task `0x49` dispatches to RVA `0x85A14`. The branch:

1. Resolves the target handle at `this+0x114`.
2. Reads the target origin and computes planar distance from the
   monster's current origin.
3. Compares that distance with the task's `flData` and a fixed
   threshold; if the test fails, it follows the failure/condition path
   at RVA `0x85490`.
4. Copies the target's three-dimensional origin into
   `this+0x22c`.
5. Calls helper `0x57760(this, 3, 0x40000000)`.

Helper `0x57760` sets:
- `this+0x238 = 3` (custom movement mode/state);
- `this+0x228 = 0x40000000` (associated flags);
- `this+0x220 = 1` (operation active);
- then calls `0x57560` to initialize/process the custom route.

The helper's own writes prove that task `0x49` starts a custom
movement operation toward the copied target point. The precise meaning
of the distance threshold and the route mode's symbolic name are not
yet established.

## 39. Landing task 0x1f aims at the stored target vector and chooses a turn activity

Base StartTask task `0x1f` dispatches to RVA `0x85966`. It copies
`this+0x25c..0x264` to a temporary vector, calls `0x5A770` to update
ideal yaw, then calls helper `0x85380`.

Helper `0x85380`:
- calls `0x5A880` to calculate the angular difference between current
  yaw and ideal yaw;
- compares the result with fixed angle thresholds;
- calls helper `0x5410` with activity-like values `0x10` or `0x0f`;
- when the helper succeeds, writes the selected value to
  `this+0x184` (`m_IdealActivity`).

This is an aim/turn preparation task using the Fast Zombie's stored
target vector. It does not itself launch a jump or set velocity.
The exact symbolic task enum for raw `0x1f` remains unresolved.

### Landing schedule implications

The previously opaque tail of `FZombieJumpLand` now has a coherent
behavioral sequence:
- task `0x49` starts a custom route/movement operation toward a target
  point;
- task `0x5b` waits until that custom operation is no longer active,
  then clears its route state;
- task `0x1f` updates ideal yaw toward the stored target vector and
  chooses an appropriate turn activity.

The schedule still includes other tasks and a final failure-schedule
override; those remain independently preserved as raw IDs.


## 40. Route executor 0x57560: custom movement mode dispatch

The custom route executor at RVA `0x57560` begins by clearing the
route-list head and current route index through helper `0x57520`, then
dispatches on `this+0x220` (the movement-operation mode/flags).

For the mode used by JumpLand task `0x49`:

- Task `0x49` calls `0x57760(this, 3, 0x40000000)`.
- `0x57760` writes `this+0x238 = 3`, `this+0x228 = 0x40000000`,
  and `this+0x220 = 1`, then calls `0x57560`.
- The `+0x220 == 1` branch in `0x57560` obtains a route/waypoint
  list from the entity stored at `this+0x08`, iterates up to eight
  entries, copies each waypoint's position into a 16-byte route record
  rooted at `this+0x1ac`, and calls the waypoint/entity virtual method
  at vtable byte offset `+0xcc` to validate/activate it.
- Invalid route entries are marked by setting bit `0x80` in the
  route-record flags. The helper counts accepted entries and returns
  whether route setup produced usable movement data.

The route list uses 16-byte records; the current record index is
`this+0x224`. Helper `0x57530` returns "still active" only while
the current record exists and `this+0x220` is nonzero. This is the
condition polled by base RunTask `0x5b`.

The actual per-frame route processing continues in helper RVA
`0x57800`, which consumes the route records, evaluates movement
progress and advances the current index. It is not a standard
GoldSrc navigator route; it is a custom route representation owned by
this Zombie Edition monster class.

## 41. JumpLand task 0x13 sets the post-route movement/activity mode

Base StartTask task `0x13` dispatches to RVA `0x86012`. Its exact
operations are:

1. Set local argument `edi = 4`.
2. Call helper `0x5410(this, 4)`.
3. If the helper returns `-1`, write `this+0x238 = 3`.
4. Otherwise, write `this+0x238 = 4`.
5. If `COND_TASK_FAILED` is clear, write `TASKSTATUS_COMPLETE = 4`
   to `this+0x194`.

This does not directly set `m_IdealActivity` (`+0x184`); it updates
the custom movement/activity mode field `+0x238`. The values 3 and 4
are retained as raw modes pending full mapping of helper `0x5410`.

## 42. Route-mode state transitions and task completion

The custom route helpers use these exact mode values in `this+0x220`:

| Value | Confirmed source/meaning |
|---:|---|
| `0` | No active custom route |
| `1` | Route setup/operation started by helper `0x57760` |
| `2` | Separate route mode set by helper `0x576E0` |
| `0x20` | Destination-vector operation set by helper `0x57790` |
| `0x40` | Alternate destination-vector operation set by helper `0x57710` |

The task `0x5b` branch at RVA `0x8509D` waits while
`this+0x220 != 0`; once route execution has cleared that field, it
marks the task complete (unless `COND_TASK_FAILED` is set), then calls
`0x574F0` to clear the route list and associated state. This confirms
the task's role as a wait-for-custom-route-completion gate.


## 43. Route processor 0x57800: route-record filtering and movement probes

The per-frame custom route processor at RVA `0x57800` has now been
traced beyond its entry loop.

### Route record format

Each record is 16 bytes and begins at `this+0x1ac + index*0x10`.
The first DWORD is a flags/type field; the next three DWORDs are a
three-float position. The active index is `this+0x224`.

The processor:
- refuses to process an index >= 8;
- counts remaining records and checks the record flags;
- copies route points into temporary 16-byte records;
- uses helper `0x577E0` to reject route entries that do not pass
  movement/height constraints;
- invokes the monster's virtual method at vtable byte offset
  `+0x140` with candidate route records and temporary position data;
- interprets return value 2 as the accepted/usable movement result;
- marks accepted route records by clearing mask `0x180` and setting
  bit `0x08`;
- when a candidate is rejected, preserves/copies the original record
  and continues evaluating later entries.

The method also constructs interpolated/offset candidate positions
from adjacent route points, using the constant at
`0x100BA4A4`, before passing them through the same virtual movement
probe. This is a geometric route validation/smoothing step, not a
simple waypoint counter.

### Route list rebuild and index reset

After evaluating the remaining records, the processor rebuilds the
route list in temporary storage, copies the accepted records back to
`this+0x1ac`, clears unused trailing records, and resets
`this+0x224 = 0`.

This is why `0x57530` checks both the current route record and the
active mode field `this+0x220`: route availability is determined by
the rebuilt list and active custom movement mode together.

### Evidence boundary

The virtual method at slot `+0x140` is the movement/route probe used
by this processor. Its exact C++ name and return-value enum are not
yet identified, so return value 2 is described only as the observed
accepted result. The precise geometric meaning of constant
`0x100BA4A4` is also left unresolved pending direct data decoding.


## 44. Correct the route-filter description and identify the vtable movement probe

A direct disassembly of helper RVA `0x577E0` shows that it is not a
geometric or height validator. It is a route-record flag filter.

For its single DWORD argument:
- It masks off bit `0x80` from the low byte.
- It rejects the record when the remaining value equals `0x10`.
- It also rejects the record when bit `0x100` is set.
- Otherwise it returns 1.

Therefore section 40's statement that `0x577E0` itself checks
movement/height constraints is withdrawn. Geometric/movement validation
is performed by the virtual probe at vtable byte offset `+0x140`.

### Fast Zombie virtual slot +0x140

The Fast Zombie vtable entry at byte offset `+0x140` points to RVA
`0x585C0`. This method receives two 3D position pointers plus
additional scalar/flag arguments. It:

- computes the displacement between the two supplied points;
- derives a normalized/directional representation through engine math
  helpers `0xA11C0` and `0xA11D0`;
- checks the monster's ground/movement flags;
- performs additional distance and movement-state checks;
- returns an integer result consumed by route code.

Both `0x57800` and `0x58A90` treat return value 2 as the accepted
route/movement result. The method is therefore the actual movement
probe used by the route planner, rather than `0x577E0`.

The exact symbolic C++ name and enum meanings of return values 0/1/2
remain unverified.

## 45. Route processing is also used by the general movement update

The call-site scan shows RVA `0x57800` is not exclusive to
`FZombieJumpLand`. It is called from:
- RVA `0x24D7E` and `0x24F21`, within a larger movement/update
  routine that also advances route progress and updates the movement
  timer at `this+0x17c`;
- RVA `0x58B83` and `0x58BD8`, inside route initialization/
  validation helper `0x58A90`;
- RVA `0x59A2F`, another route-related path.

The route subsystem is consequently a shared custom navigation layer
used by multiple AI behaviors. The landing schedule's `0x49` and
`0x5b` tasks are clients of that subsystem, not the entire subsystem.

### Route smoothing constant

The float at `0x100BA4A4` is `0.1f`. RVA `0x57800` uses it when
forming intermediate candidate positions from adjacent route points.
The exact geometric intent of the weighting is not assigned a symbolic
name yet; retain the literal 0.1 multiplier in a faithful reimplementation.


## 46. Route movement task executor at RVA 0x24A50

The caller around RVA `0x24A50` is the per-task movement executor that
consumes the custom route records. This connects the route planner to
actual monster movement.

### Entry and failure handling

- Calls `0x57530` to test whether the custom route has no active
  current record or no active movement mode.
- If the helper reports unavailable/completed, it logs a diagnostic
  and sets `COND_TASK_FAILED` (`0x40000000`) in `this+0xfc`.
- Otherwise, it compares the movement deadline at `this+0x17c`
  against global time. If the deadline has not expired, it returns
  without advancing the route.

### Movement toward the current route point

When the movement timer permits another update:

1. Reads the current route record at
   `this+0x1ac + (this+0x224)*0x10`.
2. Reads the monster's current origin from pev `+0x08`.
3. Computes the 3D displacement and distance to the route point.
4. Builds a normalized movement direction; zero-length displacement
   falls back to the vertical unit vector in the observed code path.
5. Computes the desired movement distance from the frame interval and
   the custom movement speed at `this+0x6c`.
6. Uses the Fast Zombie vtable movement probe at `+0x140` (RVA
   `0x585C0`) to test the candidate movement segment.
7. On an accepted probe result (2), updates route timing/progress and
   continues through the movement state checks.
8. If the probe does not accept the segment, it asks the vtable
   movement-state method at `+0x154` to resolve the failure/alternate
   movement state.

The routine also checks entity/relationship state and elapsed time
before allowing the current route step to continue. It does not simply
teleport the monster to the waypoint; it validates a movement segment
and schedules the next progress interval.

### Shared route subsystem confirmed

The custom route subsystem therefore consists of distinct layers:

- `0x57560`: initialize route records according to movement mode.
- `0x57800`: validate/rebuild route records and candidate points.
- `0x24A50`: execute movement along the current route point and
  manage its timer/failure state.
- `0x57530`: report whether a current route operation is still active.
- `0x574F0`: clear route state after completion/failure.

This is a complete structural connection between the landing schedule's
task `0x49` (route setup) and task `0x5b` (wait for route completion).
The exact task enum names and some movement-probe result meanings
remain unresolved.


## 47. Critical correction: custom route record layout

Re-reading the address arithmetic in both the movement executor
(`0x24A50`) and route processor (`0x57800`) shows that the previous
route-record field order was reversed.

The route array begins at `this+0x1a0`, not `this+0x1ac`.
Each record is 16 bytes:

| Record offset | Field |
|---:|---|
| `+0x00` | waypoint position X |
| `+0x04` | waypoint position Y |
| `+0x08` | waypoint position Z |
| `+0x0c` | flags/type DWORD |

The flags field of record N is therefore at
`this+0x1ac + N*0x10`, which explains the reads/writes previously
observed at `+0x1ac). The waypoint vector itself is at
`this+0x1a0 + N*0x10`.

This supersedes sections 37 and 43 where the first DWORD was described
as flags and the following 3 DWORDs as position. The 16-byte stride and
maximum of eight records remain correct.

## 48. Identify the movement virtuals used by RVA 0x24A50

The Fast Zombie vtable entries involved in route execution resolve as:

| Vtable byte offset | Target RVA | Confirmed behavior |
|---:|---:|---|
| `+0x140` | `0x585C0` | Candidate movement/segment probe |
| `+0x148` | `0x59BD0` | Advance along current route point |
| `+0x14c` | `0x59BB0` | Scalar threshold predicate (compares argument against 8.0) |
| `+0x154` | `0x03430` | Calls slot `+0x150` and stores result in `m_IdealActivity` (`+0x184`) |

Therefore the earlier description of slot `+0x154` as a movement-state
resolver is withdrawn. It is an ideal-activity update wrapper. The
movement step itself is handled by slot `+0x148`.

### Slot +0x148 / RVA 0x59BD0

This method:
- copies custom movement mode `this+0x238` into
  `m_IdealActivity` (`this+0x184`);
- calculates a movement distance from
  `pev->framerate * this+0x6c * supplied_time`;
- applies a lower/upper clamp using the original double constants;
- obtains the current route vector at
  `this+0x1a0 + this+0x224*0x10`;
- calls helper `0xA01B0` with the entity, route point, distance, and
  movement mode 0;
- subtracts the amount consumed from the remaining movement interval
  and repeats while time remains.

Helper `0xA01B0` copies the route point and forwards the operation to
the engine function pointer at `0x100F174C`. Its four arguments match
the GoldSrc engine `pfnMoveToOrigin(edict, goal, distance, moveType)`
interface. Thus the original custom route system ultimately moves the
monster through the engine's MoveToOrigin operation, not by directly
writing origin coordinates.

### Slot +0x140 / RVA 0x585C0

This probe receives two 3D position pointers plus an entity/context
pointer and an optional output-float pointer. It:
- computes the displacement between the two points;
- derives a horizontal direction (using a vertical unit fallback for
  near-zero horizontal distance);
- checks the monster's movement flags;
- calls engine-provided trace/visibility helpers;
- checks vertical separation against the double constant 64.0;
- returns one of the raw results 0, 1, or 2.

The route executor treats result 2 as its accepted movement segment.
Result 1 enters an alternate progress/timeout path; result 0 enters
route-failure/recovery handling. The precise semantic labels for the
three return values remain unverified, so preserve them as raw results.

### Route executor's movement step

RVA `0x24A50` computes:
- requested frame distance = `global_frametime * this+0x6c`;
- if `this+0x6c <= 0`, it substitutes speed 100.0;
- direction = normalized (current waypoint - monster origin);
- candidate endpoint = monster origin + direction * step;
- candidate probe distance is capped at 200.0 units.

It passes the candidate endpoint and relevant target entity to slot
`+0x140`. When accepted, it calls slot `+0x148` with the movement
time slice, which reaches `pfnMoveToOrigin` through helper
`0xA01B0`. This closes the path from the custom route waypoint to
actual GoldSrc movement.


## 49. Route movement distance is subdivided into <=16-unit MoveToOrigin calls

A closer read of virtual slot `+0x148` (RVA `0x59BD0`) shows the
actual movement subdivision:

1. Compute requested distance as
   `pev->framerate * this+0x6c * supplied_time`.
2. If the result is <= 0.001, return without moving.
3. Clamp each individual movement chunk to at most 16.0 units.
4. Call helper `0xA01B0(entity, current_waypoint, chunk_distance, 0)`.
5. Helper `0xA01B0` forwards the call to the engine's
   `pfnMoveToOrigin` function pointer.
6. Subtract the consumed chunk from the remaining requested distance
   and repeat until the remaining distance is <= 0.001.

This means a large movement interval is split into multiple small
engine movement calls, each capped at 16 units. It is not a single
large movement step.

The route executor at RVA `0x24A50` separately caps its candidate
probe distance at 200 units. These are two different limits:
- 200 units: candidate segment distance considered by the route probe.
- 16 units: maximum distance per individual `pfnMoveToOrigin` call.

## 50. Movement speed field +0x6c is adjusted toward 100

RVA `0x24A50` uses `this+0x6c` as the custom movement speed:
- if the value is <= 0, it initializes it to 100.0;
- after a route update, values above 100 are reduced by 40;
- values below 100 are increased by 10;
- exactly 100 is left unchanged.

This is a coarse convergence controller toward a nominal movement speed
of 100.0, with asymmetric adjustment steps. The movement call then
scales this value by `pev->framerate` and the supplied time interval.

## 51. Clarify vtable slot +0x154 and the +0x14c predicate

The Fast Zombie vtable entries have these verified effects:

- `+0x14c` -> RVA `0x59BB0`: returns 1 when the supplied scalar
  satisfies the original comparison against 8.0, otherwise 0.
- `+0x150` -> RVA `0x03420`: returns integer 1.
- `+0x154` -> RVA `0x03430`: calls virtual `+0x150` and stores
  its result in `this+0x184` (`m_IdealActivity`).

Thus the `+0x154` call from route execution is a small ideal-activity
refresh wrapper. It is not a movement-state resolver. The actual
movement operation is vtable `+0x148` -> `0x59BD0`.

## 52. Movement probe result semantics: retain raw codes

The route probe at RVA `0x585C0` computes the planar displacement
between its two position arguments and derives a normalized horizontal
direction. It then performs movement/environment checks using the
monster's pev flags and engine-provided trace/visibility callbacks.
A vertical separation comparison uses the double constant 64.0.

The probe can return 0, 1, or 2. In the route executor:
- 2 takes the accepted-segment movement path;
- 1 takes a secondary progress/timeout path;
- 0 takes the failure/recovery path.

The function's four stack arguments include two position pointers and
an optional output-float pointer; another argument supplies entity/
context for the engine-side checks. Do not rename the return codes to
semantic enum labels until all call sites and engine callback signatures
have been reconciled.


## 53. Identify the engine callbacks inside movement probe 0x585C0

The indirect engine-function calls in RVA `0x585C0` can be identified
by matching their addresses against the portable HLSDK `enginefuncs_t`
layout.

The engine-function table base is `0x100F1720`:
- `0x100F174C` = base + `0x2c` = `pfnMoveToOrigin`.
- `0x100F1788` = base + `0x68` = `pfnDropToFloor`.
- `0x100F178C` = base + `0x6c` = `pfnWalkMove`.

This confirms the exact engine operations used by the custom route code.

### Probe 0x585C0

The movement probe:
1. Computes the planar direction and distance between the supplied
   positions.
2. Uses `pfnDropToFloor` on the relevant entity in the branch where
   the monster's movement flags require ground correction.
3. Calls `pfnWalkMove` with move mode `2`, which is
   `WALKMOVE_CHECKONLY` in the HLSDK.
4. Evaluates the WalkMove result together with ground flags, target
   context and vertical separation (64.0 threshold).
5. Returns raw result 0, 1 or 2 to the route executor.

Because the WalkMove mode is `WALKMOVE_CHECKONLY`, this probe tests
whether the candidate horizontal movement is possible without
performing the actual movement. Actual movement is subsequently
performed by slot `+0x148` -> `0x59BD0` -> `pfnMoveToOrigin`.

This establishes a two-stage movement model:
- `pfnWalkMove(..., WALKMOVE_CHECKONLY)`: test candidate route segment.
- `pfnMoveToOrigin(...)`: execute the accepted route movement in
  bounded distance chunks.

The earlier description of the probe as a generic trace/visibility
callback is superseded by these identified engine API calls.

### Engine callback reference

The callback indices match `enginefuncs_t` in
`FWGS/hlsdk-portable/engine/eiface.h`, and
`WALKMOVE_CHECKONLY = 2` matches
`FWGS/hlsdk-portable/common/const.h`.


## 54. JumpLand route mode 1 copies the entity goal chain into route records

The mode-1 branch of route initializer RVA `0x57560` (selected when
`this+0x220 == 1`) has now been traced:

1. Read the first linked goal entity from `this+0x08`.
2. For each entity, up to eight records:
   - copy its `pev->origin` (pev `+0x08..+0x10`) into the route
     record's first 12 bytes at `this+0x1a0 + index*0x10`;
   - initialize the record flags DWORD at `+0x1ac + index*0x10`
     to `0x10`;
   - call that entity's virtual method at vtable byte offset
     `+0xcc` to obtain the next linked goal entity;
   - if there is no next entity, set bit `0x80` in the current
     record's flags to mark the terminal entry.
3. Stop when the chain ends or eight records have been copied.

The object member at `this+0x08` is the CBaseEntity goal-entity
pointer (`m_pGoalEnt`) in the portable HLSDK base layout. The
`+0xcc` virtual method is confirmed as the chain-advance operation
because its return value becomes the next entity pointer; its exact
symbolic method name is not yet proven.

### Consequence for the landing task 0x49

Task `0x49` calls `0x57760(this, 3, 0x40000000)`, which selects
route mode 1 and invokes `0x57560`. The route used by the landing
schedule is therefore not generated from arbitrary world navigation
nodes at this point: it copies an already-established linked goal
entity chain into the custom 8-entry route buffer.

The movement executor then consumes those copied positions, tests each
segment with `pfnWalkMove(..., WALKMOVE_CHECKONLY)`, and advances
along accepted segments using `pfnMoveToOrigin`.

## 55. Route progress advances the linked goal chain at waypoint boundaries

Helper RVA `0x588E0`, called by the route movement executor after
a movement slice, checks the current route record's flags at
`this+0x1ac + index*0x10`.

When the current record's base type (after masking terminal bit
`0x80`) is `0x10`, it advances the linked goal entity pointer:
- reads `this+0x08` (`m_pGoalEnt`);
- calls that entity's vtable method at byte offset `+0xcc`;
- stores the returned next entity back into `this+0x08`.

It then evaluates the current and following route-record flags,
updates the current route index `this+0x224`, and updates the movement
deadline `this+0x17c` when an accepted route segment has a timing
entry.

This confirms that the custom route buffer is a cached copy of a live
goal-entity chain, and that the chain pointer and route index advance
together as the monster progresses through the landing route.


## 56. Correct the exact precondition for landing task 0x49

The base StartTask branch at RVA `0x85A14` was re-read with the
correct task record and EHANDLE calling convention. Its distance check
does **not** compare against the task's `flData`.

Exact behavior:

1. Resolve the handle at `this+0x114` to an entity.
2. Read that entity's origin and the monster's current origin.
3. Calculate full 3D Euclidean distance.
4. Compare the distance against the literal float `1.0`
   (`0x100BA4A8`).
5. If distance is greater than 1.0, take the task-failure path.
6. If distance is <= 1.0, copy the target entity's origin into
   `this+0x22c` and call
   `0x57760(this, 3, 0x40000000)`.
7. If route initialization fails, set `COND_TASK_FAILED`.

This corrects section 38's statement that the distance check compares
against task `flData` and an unspecified threshold. For
`FZombieJumpLand`, task `(0x49, 0)` uses the fixed 1.0-unit
arrival threshold.

The route initializer then selects mode 1 and copies the linked goal
entity chain from `this+0x08` into the 8-entry route buffer. Thus
task 0x49 only begins this route phase after the current target handle
is within 1 unit of the monster.

## 57. Mode-1 route flags and linked path nodes

The mode-1 route initializer writes `0x10` into each record's flags
DWORD, then adds `0x80` to the final record when the linked goal
entity chain ends. In the movement updater, flags with base value
`0x10` cause `this+0x08` to advance through the entity's virtual
`+0xcc` method.

The original DLL also contains the entity class strings
`path_track` and `path_corner`, and the diagnostic
`Bad sequence of path_tracks from %s`. This is consistent with the
goal chain being used for path-track navigation, but the exact runtime
class of every node in the Fast Zombie's `m_pGoalEnt` chain has not
yet been proven. Keep the implementation based on the observed
linked-entity interface rather than hardcoding only `path_track`.


## 58. Identify activity lookup and the exact landing turn choices

Helper RVA `0x5410` is the original model-activity lookup routine.
It calls engine `pfnGetModelPtr` (enginefuncs offset `0x128`,
table address `0x100F1848`) and then helper `0x5A70`, which scans
the model's sequence/activity table and returns a matching sequence
index or `-1`.

This identifies two previously raw activity-selection paths:

### Landing task 0x13

Base StartTask task `0x13` calls
`LookupActivity(ACT_FLY = 4)`.

- If the model has no ACT_FLY sequence (`-1`), set custom mode
  `this+0x238 = 3`.
- If the model has ACT_FLY, set custom mode
  `this+0x238 = 4`.
- If task-failed is clear, mark the task complete.

So the landing route selects WALK or RUN as its custom movement/activity
mode depending on whether the model actually supports the RUN activity.
This is not an arbitrary numeric mode choice.

### Landing task 0x1f / helper 0x85380

Helper `0x85380` obtains the yaw difference from helper `0x5A880`
and selects a turn activity only when the difference reaches 45 degrees:

- yaw difference <= -45 degrees: look up `ACT_TURN_RIGHT = 16`;
- yaw difference >= +45 degrees: look up `ACT_TURN_LEFT = 15`;
- between -45 and +45 degrees: do not replace the current ideal
  activity through this helper.

If the model has the selected activity sequence, its activity ID is
written to `this+0x184` (`m_IdealActivity`). If the model lacks the
sequence, the helper leaves the current ideal activity unchanged.

This resolves the raw activity values `0x10` and `0x0f` in section
39 and explains the landing schedule's final turn toward the stored
target vector.


### Correction to section 58: task 0x13 checks ACT_RUN, not ACT_FLY

The portable HLSDK activity enum was re-counted from its zero-based
definition:
- `ACT_WALK = 3`
- `ACT_RUN = 4`
- `ACT_FLY = 5`

Therefore `LookupActivity(4)` in task `0x13` checks for `ACT_RUN`.
The mode selection is:
- no RUN sequence: `this+0x238 = 3` (`ACT_WALK`);
- RUN sequence available: `this+0x238 = 4` (`ACT_RUN`).

The previous sentence identifying value 4 as ACT_FLY is withdrawn.


## 59. Correct distinction between m_afMemory and m_afCapability

The earlier attribution of `this+0x254` to `m_afCapability` was incorrect. The save/restore descriptor identifies this member as **`CBaseMonster::m_afMemory`**.

The two bitmasks are separate:

- `m_afMemory` is at `this+0x254`. Fast Zombie range-attack checks read this field and test bit `0x80000000`.
- `m_afCapability` is at `this+0x278`. Fast Zombie Spawn initializes this separate field to `0x2340`.
- Helper `0x574F0` clears bit `0x20` from `m_afCapability` at `+0x278`; that operation is unrelated to JumpLand's temporary memory bits.

### Tasks 0x59 and 0x5A

The original StartTask handlers write `this+0x254`:

- Task `0x59`: OR integer-converted task data into `m_afMemory`.
- Task `0x5A`: clear integer-converted task-data bits from `m_afMemory`.

In `FZombieJumpLand`, the high bit is set before the far-cover/movement sequence and cleared after the movement-activity task. Both range-attack checks test `m_afMemory & 0x80000000` when the enemy is farther than 128 units. The bit therefore enables the long-range trajectory check.

The separate task `(0x59, 2)` sets bit `0x2` in `m_afMemory`; its symbolic meaning has not been established. It must not be named `bits_CAP_JUMP` without further evidence.

## 60. Reconstructed FZombieJumpLand schedule, task by task

With the base StartTask handlers, custom RunTask handler, capability
mask and route subsystem now mapped, the complete ten-entry landing
schedule has the following evidence-backed behavior:

| Order | Raw task | Effect |
|---:|---|---|
| 1 | `0x3d, 45` | Set failure schedule type 45 |
| 2 | `0x3b, 1` | Set `m_IdealActivity = ACT_IDLE` |
| 3 | `0x59, -2147483648` | Set `m_afMemory` bit `0x80000000` (permits range attack checks beyond 128 units) |
| 4 | `0x49, 0` | Enemy-relative far-cover/navigation search using `m_hEnemy`; not a `m_hTargetEnt` arrival check |
| 5 | `0x13, 0` | Select `ACT_WALK` or `ACT_RUN` based on whether the model has an ACT_RUN sequence |
| 6 | `0x5a, -2147483648` | Disable the custom high capability bit |
| 7 | `0x5b, 0` | Wait until the custom route operation ends, then clear route state |
| 8 | `0x59, 2` | Set `m_afMemory` bit `0x2` (symbolic meaning unresolved) |
| 9 | `0x1f, 0` | Face the stored target vector; select left/right turn activity when yaw error reaches 45 degrees |
| 10 | `0x3d, 22` | Set failure schedule type 22 for the subsequent state |

This resolves the schedule's task behavior without relying on current
SDK task enum numbering. The raw IDs are retained because the original
binary's task table is version-specific.

### Landing schedule execution model

The schedule is not merely a landing animation. It combines:
- temporary capability changes;
- target-arrival gating;
- traversal of a linked goal-entity route;
- model-dependent WALK/RUN activity selection;
- route-completion waiting;
- jump capability restoration;
- final facing alignment and failure-schedule handoff.

The exact original C++ enum names for raw task IDs `0x49`,
`0x5b`, and `0x1f` are still not assigned, but their runtime effects
are mapped sufficiently to implement their behavior directly.


## 61. FZombieJump is registered for name-based schedule lookup

The Fast Zombie vtable method at byte offset `+0x168` (RVA
`0x32140`) is a schedule-name resolver, separate from
`GetScheduleOfType`.

It searches the ten-entry pointer array at `0x100DE524`. For each
schedule descriptor it reads the name pointer at descriptor `+0x10`
and compares it with the supplied string. If no custom schedule matches,
it falls back to the common schedule-name table through helper
`0x28360`.

The ten custom descriptors in that registry are:
- `FZombieFail`
- `FZombieExposed`
- `FZombieTakeCoverFromEnemy`
- `FZombieTakeCoverFromEnemy2`
- `FZombieTakeCoverFromBestSound`
- `FZombieHide`
- `FZombieHunt`
- `FZombieJump`
- `FZombieJumpAttack`
- `FZombieJumpLand`

This explains why `FZombieJump` is present in the class's custom
schedule registry even though `GetScheduleOfType` has no case that
returns its descriptor. It is retrievable by schedule name through
the separate virtual resolver. Several generic AI call sites invoke
this resolver with a caller-supplied string; the exact caller that
requests the literal `FZombieJump` has not yet been identified.

### Resolver mechanics

- RVA `0x32140` passes the supplied name, custom schedule array
  `0x100DE524`, and count 10 to helper `0x28380`.
- Helper `0x28380` compares the input string with each
  `Schedule_t::pName` at descriptor offset `+0x10`.
- On match, it returns that schedule descriptor pointer.
- If no custom schedule matches, RVA `0x32140` calls helper
  `0x28360`, which performs the same lookup against the common
  schedule-name registry.

Do not implement `FZombieJump` as a numeric Schedule type. It is a
named custom schedule in the original DLL.


## 62. FZombieJump is the launch bridge into FZombieJumpAttack

The three raw tasks in the named `FZombieJump` schedule now resolve:

```text
FZombieJump:
  (0x56, 0)
  (0x3f, 7)
  (0x3c, 47)
```

### Task 0x56 — reset custom movement state

Base StartTask target RVA `0x85552`:
- if `m_IdealActivity` equals the custom mode at `this+0x238`,
  call virtual slot `+0x150` and replace the ideal activity with its
  return value (Fast Zombie's implementation returns `ACT_IDLE = 1`);
- call `0x574F0` to clear custom route state, clear the
  `bits_CAP_CLIMB` capability bit, and reset custom mode to
  `ACT_IDLE`.

### Task 0x3f — set HOP activity

Base StartTask target RVA `0x85588` converts `flData = 7.0` to an
integer and writes it to `m_IdealActivity`. In the HLSDK activity enum,
7 is `ACT_HOP`.

### Task 0x3c — switch to Schedule type 47

Base StartTask target RVA `0x855C6`:
1. Converts `flData = 47.0` to integer 47.
2. Calls Fast Zombie `GetScheduleOfType(47)`.
3. The GetScheduleOfType case `0x2f` returns descriptor
   `FZombieJumpAttack`.
4. Calls helper `0x84A80` to install that schedule as the current
   schedule, reset task index/status, clear conditions, and clear the
   task-failure schedule override.

Therefore `FZombieJump` is a short launch bridge: it resets movement,
requests the HOP activity, and then switches directly into
`FZombieJumpAttack`. It is not itself the schedule that performs the
full jump trajectory.

### Complete jump schedule chain

The original flow is now:

```text
named schedule lookup: "FZombieJump"
  -> reset route/activity (0x56)
  -> set ACT_HOP (0x3f, 7)
  -> SetSchedule(47)
       -> GetScheduleOfType(0x2f)
       -> FZombieJumpAttack
            -> set failure schedule 48
            -> custom jump-flight task 0x5e
                 -> landing/failure path
                      -> FZombieJumpLand
```

This establishes how the otherwise-unreferenced `FZombieJump`
descriptor participates in the actual launch flow: it is resolved by
name, then its final task transitions into numeric Schedule type 47.


## 63. Jump attack and landing have a staged failure-schedule chain

The numeric schedule IDs at the two `TASK_SET_FAIL_SCHEDULE`-like
operations can be resolved through the existing GetScheduleOfType map
and the stock schedule enum.

### Jump attack failure

`FZombieJumpAttack` begins with `(0x3d, 48)`.
- 48 decimal = schedule type `0x30`.
- Fast Zombie `GetScheduleOfType(0x30)` returns
  `FZombieJumpLand`.

Thus any task failure during the jump-attack schedule transfers to
the landing schedule.

### Landing failure before route completion

`FZombieJumpLand` begins with `(0x3d, 45)`.
- 45 decimal = schedule type `0x2d`.
- Fast Zombie `GetScheduleOfType(0x2d)` returns
  `FZombieExposed`.

This is the early fallback while the landing schedule is being set up.

### Landing failure after the final task

The final landing task is `(0x3d, 22)`.
- 22 decimal = stock `SCHED_MELEE_ATTACK1` in the portable HLSDK
  schedule enum.
- Schedule type `0x16` is not overridden by Fast Zombie, so it falls
  back to the base monster schedule implementation.

The fallback progression is therefore:

```text
FZombieJumpAttack failure
  -> FZombieJumpLand
       early failure -> FZombieExposed
       after final fallback override -> SCHED_MELEE_ATTACK1
```

This is an intentional staged recovery policy rather than one fixed
failure schedule for the entire jump/landing sequence.


## 64. FZombieExposed is the recovery bridge after early landing failure

The schedule descriptor `FZombieExposed` contains:

```text
(0x56, 0)
(0x24, 0)
(0x3d, 46)
(0x3c, 18)
```

The base StartTask handlers establish:

1. `0x56`: clear the custom route/movement state and restore the
   idle custom activity mode.
2. `0x24, 0`: set `m_IdealActivity = 0x1c`, which is
   `ACT_RANGE_ATTACK1` in the HLSDK activity enum.
3. `0x3d, 46`: set the failure schedule override to type 46
   (`0x2e`), which Fast Zombie maps to `FZombieJumpAttack`.
4. `0x3c, 18`: immediately install schedule type 18
   (`0x12`). Fast Zombie maps this to
   `FZombieTakeCoverFromEnemy` when health >30, otherwise
   `FZombieTakeCoverFromEnemy2`.

Thus the early landing-failure path is:

```text
FZombieJumpLand early failure
  -> FZombieExposed
       reset route
       request ACT_RANGE_ATTACK1
       set failure fallback = FZombieJumpAttack
       switch to health-dependent take-cover schedule
```

The task IDs remain raw in the document; their runtime effects above
are based on the base StartTask jump-table targets and the confirmed
Fast Zombie GetScheduleOfType mappings.


## 65. Decode the cover schedules used by FZombieExposed

The two custom cover schedules selected by
`GetScheduleOfType(0x12)` share several mapped operations.

### Shared wait task 0x01

Base StartTask task `0x01` dispatches to RVA `0x859D0`. It stores:

`this+0x178 = gpGlobals->time + flData`.

For both cover schedules, `flData = 0.2`, so this is a 0.2-second
wait/deadline before the next cover operation. This is distinct from
the custom route deadline at `this+0x17c`.

### Cover schedule Enemy: task 0x47

Base StartTask task `0x47` dispatches to RVA `0x85754`. It:
- resolves the current enemy handle (or uses the monster pev fallback);
- obtains target and monster position/angle data;
- calls helper `0x5B780` to build and validate a candidate cover
  position using the monster's hull/position data and engine trace
  operations;
- when a candidate is accepted, stores a movement deadline in
  `this+0x17c`;
- otherwise falls through to alternate target/movement validation
  using virtual slots `+0x1b8` and `+0x1b0`.

This is the cover-position acquisition stage for
`FZombieTakeCoverFromEnemy`; its exact internal candidate ranking
and symbolic task enum are still unresolved.

### Cover schedule Enemy2: task 0x4b

Base StartTask task `0x4b` dispatches to RVA `0x85662`. It:
- requires a valid enemy handle;
- queries enemy/monster directional data through virtual slot
  `+0x1b8`;
- obtains target and monster origin vectors;
- calls virtual slot `+0x1b0` with those vectors to validate the
  candidate;
- sets task-failure/continuation state according to the result.

The schedule supplies `flData = 384.0`; the handler uses that value
as an input to the target/candidate validation path. Do not equate it
with a portable SDK task enum or assume it is a simple radius until
the full call signature is mapped.

### Shared post-cover operations

Both cover schedules then:
- use task `0x13` to select ACT_WALK or ACT_RUN depending on model
  activity availability;
- use task `0x5b` to wait for the custom route operation to finish;
- use task `0x59, 2` to set `bits_CAP_JUMP`;
- use task `0x1f` to face the stored target vector.

This is consistent with the recovery chain from `FZombieExposed`:
the Fast Zombie falls back to a health-dependent cover schedule, uses
the custom route subsystem to reposition, then restores jump capability
and faces the target.


## 66. Cover task 0x47 selects a cover point and starts route mode 0x40

The deeper tail of helper `0x5B780` resolves the previously
unidentified route transition in base StartTask task `0x47`.

Helper `0x5B780` evaluates up to five candidate cover positions:
1. Builds candidate positions from the monster's current origin,
   enemy-relative geometry and a global direction/offset vector.
2. Performs hull/position traces through engine helper `0xA1000`.
3. Calls the Fast Zombie virtual position validator at slot
   `+0x1B4` with the candidate.
4. Calls movement probe slot `+0x140`; only result 2 is accepted.
5. For an accepted candidate, calls
   `0x57710(this, 4, 0, &candidate)`.

Helper `0x57710` sets:
- `this+0x238 = 4` (`ACT_RUN`);
- `this+0x228 = 0`;
- `this+0x220 = 0x40`;
- `this+0x22c = candidate position`;
- then calls route initializer `0x57560`.

The `0x40` route-initializer branch delegates to helper
`0x58A90` using the stored destination vector. This is a direct
destination-based route, distinct from mode 1's linked
`m_pGoalEnt` chain.

Therefore cover task `0x47` does not merely calculate a cover point:
it searches several candidates, validates the geometry, and starts a
custom route in RUN mode toward the first accepted point. This connects
the exposed-recovery cover schedule to the same custom movement
executor used by the landing schedule, but through route mode `0x40`
rather than mode 1.


## 67. Correct the cover helper virtual calls and identify the graph-search method

The Fast Zombie vtable entries used by cover task `0x4b` and helper
`0x5B780` were resolved directly:

| Vtable byte offset | Target RVA | Observed behavior |
|---:|---:|---|
| `+0x1b0` | `0x5A0F0` | Complex graph/path query using global navigation data |
| `+0x1b4` | `0x03480` | Unconditionally returns 1 |
| `+0x1b8` | `0x03490` | Returns float constant 784.0 |

### Correction to section 66

The call to slot `+0x1b4` inside `0x5B780` is not a meaningful
candidate validator for Fast Zombie: this class's implementation
simply returns 1. The actual acceptance checks are the helper's
engine hull traces and the movement probe at slot `+0x140`, which
must return 2 before route mode `0x40` is started.

### Task 0x4b

The `FZombieTakeCoverFromEnemy2` task `(0x4b, 384)` calls:
- Fast Zombie slot `+0x1b8`, which supplies the 784.0 scalar;
- the target handle resolver to obtain the enemy entity;
- the enemy's `pev->view_ofs` and `pev->origin`;
- Fast Zombie slot `+0x1b0` (RVA `0x5A0F0`), passing those
  vectors together with the schedule's 384.0 parameter and the
  784.0 scalar.

RVA `0x5A0F0` checks that the global navigation graph structures are
available, queries graph data through helpers `0x658B0` and
`0x64F20`, and evaluates candidate graph positions relative to the
enemy/monster vectors. It returns a success/failure result to the
StartTask branch, which then sets the task-failure condition as
appropriate.

This identifies task `0x4b` as the graph-based cover/navigation
variant, distinct from task `0x47`'s local multi-candidate geometric
cover search. The exact semantic units of the 384.0 parameter and the
784.0 method return remain raw numeric inputs until the graph helper's
complete parameter contract is recovered.


## 68. Task 0x4b is a bounded navigation-graph cover-node search

The full body of Fast Zombie slot `+0x1b0` / RVA `0x5A0F0` shows
that task `(0x4b, 384)` performs a graph-node search rather than a
single visibility test.

### Graph data

The method requires these global navigation structures:
- `0x100F2060`: navigation graph object/interface;
- `0x100F2064`: associated graph data pointer;
- `0x100F206C`: node-record array;
- `0x100F2078`: node count.

Node records are traversed with an 88-byte stride. The function obtains
nearest/relevant node indices through helpers `0x658B0` and
`0x64F20`, then iterates graph nodes and compares their positions
against the enemy/monster-relative search point.

### Search distance bound

The call inputs include:
- task data `384.0`;
- Fast Zombie virtual slot `+0x1b8`, which returns `784.0`.

The method halves the 784.0 value to 392.0 and clamps the supplied
384.0 bound against it. The effective search distance cap is therefore
384.0 units for this schedule entry.

### Candidate acceptance

For each graph node within the accepted distance range, the method:
1. Builds a candidate position from the node record.
2. Runs an engine hull trace through `0xA1000`.
3. Rejects blocked candidates.
4. Calls the Fast Zombie slot `+0x1b4` (which returns 1).
5. Calls `0x57710(this, 4, 0, &candidate)` to start route mode
   `0x40` in `ACT_RUN` toward the selected node.
6. Returns success when route initialization succeeds.

This confirms the distinction between the two cover tasks:
- `0x47`: local geometric candidate generation (up to five points)
  through helper `0x5B780`;
- `0x4b`: search the global navigation-node graph, bounded to
  384 units, then route to an accepted node.

The graph's exact node type names and the ranking/cost interpretation
of helpers `0x658B0` / `0x64F20` remain unresolved, but the
384-unit search cap and route-mode transition are directly supported
by the code.


## 69. Audit correction: several earlier schedule task interpretations were wrong

The raw schedule task IDs were compared against the zero-based task
enum in `FWGS/hlsdk-portable/dlls/schedule.h`. This exposes major
misinterpretations in earlier sections of this document. The portable
enum correspondence is a strong reference, but this DLL has custom
extensions and its exact task-start dispatch must be checked before
assigning every symbolic name.

| Raw ID | Portable SDK task | Consequence |
|---:|---|---|
| `0x01` | `TASK_WAIT` | Wait |
| `0x02` | `TASK_WAIT_FACE_ENEMY` | Wait while facing enemy |
| `0x13` | `TASK_WALK_PATH` | Walk path |
| `0x1f` | `TASK_FACE_HINTNODE` | Face hint node |
| `0x24` | `TASK_MELEE_ATTACK1` | Melee attack task |
| `0x3a` | `TASK_SET_SCHEDULE` | Set schedule |
| `0x3b` | `TASK_SET_FAIL_SCHEDULE` | Set failure schedule |
| `0x3c` | `TASK_CLEAR_FAIL_SCHEDULE` | Clear failure schedule |
| `0x3d` | `TASK_PLAY_SEQUENCE` | Play sequence |
| `0x3f` | `TASK_PLAY_SEQUENCE_FACE_TARGET` | Play sequence facing target |
| `0x47` | `TASK_FIND_NODE_COVER_FROM_ENEMY` | Find node cover |
| `0x49` | `TASK_FIND_FAR_NODE_COVER_FROM_ENEMY` | Find far node cover |
| `0x56` | `TASK_TURN_RIGHT` | Turn right |
| `0x57` | `TASK_REMEMBER` | Remember state |
| `0x59` | `TASK_WAIT_FOR_MOVEMENT` | Wait for movement |
| `0x5a` | `LAST_COMMON_TASK` sentinel | Version-specific boundary |
| `0x5b` and above | No portable common-task match | Custom/version-specific task |

### Required withdrawals

The following earlier claims are withdrawn:
- Task `0x56` is **not** a generic custom-route reset task; the
  portable SDK mapping is `TASK_TURN_RIGHT`.
- Task `0x3d` is **not** a failure-schedule setter; it maps to
  `TASK_PLAY_SEQUENCE`.
- Task `0x3b`, not `0x3d`, maps to
  `TASK_SET_FAIL_SCHEDULE`.
- Task `0x3c` maps to `TASK_CLEAR_FAIL_SCHEDULE`, not
  `TASK_SET_SCHEDULE`.
- Task `0x3f` maps to `TASK_PLAY_SEQUENCE_FACE_TARGET`; its
  data is sequence-related, not a direct activity assignment.
- Task `0x5a` is not a confirmed portable task; it equals the
  current SDK's `LAST_COMMON_TASK` sentinel.
- Earlier section 62's claimed automatic transition from named
  `FZombieJump` to schedule type 47 through task `0x3c` is
  unsupported and withdrawn.
- Earlier sections 63–65's interpretations of task `0x3d` as
  failure-schedule setup and task `0x3c` as schedule switching are
  withdrawn.
- Earlier sections 66–68's semantic labels for task `0x47` and
  `0x4b` must be treated as unresolved until the exact original
  task dispatcher mapping is confirmed. Their observed helper calls
  remain valid, but the portable enum names cannot override the
  binary evidence.

### Re-read of the schedule arrays

For example, `FZombieJump` is stored as:
```text
(0x56, 0)
(0x3f, 7)
(0x3c, 47)
```

At the portable-enum level this resembles:
- turn right;
- play sequence 7 facing target;
- clear failure schedule (data 47).

It does **not** establish a SetSchedule(47) transition. The previous
claimed jump-to-`FZombieJumpAttack` bridge must be re-derived from
actual schedule/task execution, not inferred from the numeric data.

Likewise, `FZombieJumpAttack` begins with `(0x3d, 48)`, which
corresponds to play sequence 48, followed by custom task `0x5e`.
`FZombieJumpLand` begins with `(0x3d, 45)`, corresponding to
play sequence 45, followed by `(0x3b, 1)`, which corresponds to
setting a failure schedule under the portable enum.

Do not implement the earlier schedule behavior summaries until the
original task dispatcher and task completion paths are reconciled.


## 70. Critical correction: RVA 0x853F0 is HandleAnimEvent, not StartTask or RunTask

A fresh control-flow check against both class vtables and call sites
establishes that RVA `0x853F0` is the common
`CBaseMonster::HandleAnimEvent(MonsterEvent_t*)` implementation.

Evidence:
- Fast Zombie's `HandleAnimEvent` override at RVA `0x32730`
  delegates unhandled model events to `0x853F0`.
- Normal Zombie's `HandleAnimEvent` override at RVA `0xA8A30`
  also delegates unhandled model events to `0x853F0`.
- The function reads the first DWORD of the supplied
  `MonsterEvent_t` as an event number and dispatches values 1 through
  `0x5b` through an event jump table at `0x10086528`.

This means the earlier sections that interpreted branches inside
`0x853F0` (including RVAs `0x8509D`, `0x85552`,
`0x85588`, `0x85662`, and `0x85754`) as StartTask or RunTask
handlers were incorrect. Those addresses are animation-event handlers.

### Withdrawn task interpretations

The following previous claims are withdrawn:
- Section 60's claim that the `0x49` schedule task is handled by
  the branch at `0x85A14` and starts the linked-goal route.
- Section 62's claim that `FZombieJump` task `0x3c` installs
  schedule type 47 and automatically transitions to
  `FZombieJumpAttack`.
- Section 63's mapping of `0x3d` entries to failure-schedule
  transitions.
- Section 64's attribution of `0x3d` and `0x3c` branches to
  failure and schedule switching.
- Sections 65–68's attribution of branches at `0x85662` and
  `0x85754` to schedule tasks `0x4b` and `0x47`.
- The previous identification of the base handler at RVA
  `0x8509D` as `CBaseMonster::RunTask(0x5b)`. It is animation
  event `0x5b` in the common HandleAnimEvent jump table.

The observed route/navigation code at those addresses is real, but
its trigger is a model animation event, not the similarly numbered
schedule task. Keep the event ID and task ID namespaces separate.

### What remains valid

- The raw custom schedule descriptors and task arrays previously
  extracted remain valid.
- Fast Zombie's own `RunTask` override at RVA `0x32770`
  still explicitly special-cases task IDs `0x26` and `0x5e`.
- Fast Zombie's own `HandleAnimEvent` override at RVA
  `0x32730` still has its separate custom event `0x5e` branch.
- The common HandleAnimEvent event `0x5b` and the schedule task
  `0x5b` are separate uses of the same numeric value.
- The route helpers `0x57560`, `0x57800`, `0x24A50`,
  `0x574F0`, and the engine movement calls remain valid findings;
  only the previous attribution of their callers to schedule-task
  IDs is withdrawn.

## 71. Verify Fast Zombie model events before attributing common event paths

The original `models/fastzombie.mdl` (GoldSrc MDL v10) contains
11 sequences. Its event table contains only these event IDs:

| Sequence | Model label | Event IDs |
|---:|---|---|
| 2 | `attack_left` | `0x01` |
| 3 | `attack_right` | `0x02` |
| 4 | `death_during_run` | `0x7d1` |
| 5 | `die_backwards` | `0x7d1` |
| 6 | `die_simple` | `0x7d1` |
| 7 | `jump1` | `0x03` |

No sequence in this model emits common animation events `0x47`,
`0x4b`, or `0x5b`. Therefore those common event branches cannot
be assumed to be part of Fast Zombie's normal model-driven behavior.
Their call source would need separate proof (e.g. scripted event
dispatch or another model).

This model-event audit also reinforces that the custom event `0x5e`
handled by Fast Zombie's override is not present in this model's
embedded event list; its invocation source remains unresolved.


## 72. Correct Fast Zombie's three task/event virtual methods

The CBaseMonster secondary-vtable layout and direct fallback calls
establish the correct roles:

| Role | Common base implementation | Fast Zombie override |
|---|---:|---:|
| `HandleAnimEvent(MonsterEvent_t*)` | RVA `0x5AB50` | RVA `0x31D30` |
| `StartTask(Task_t*)` | RVA `0x853F0` | RVA `0x32730` |
| `RunTask(Task_t*)` | RVA `0x84D50` | RVA `0x32770` |

This corrects section 70:
- `0x853F0` is **StartTask**, not HandleAnimEvent.
- `0x5AB50` is the base HandleAnimEvent implementation; its
  fallback diagnostic is `Unhandled animation event %d for %s\n`.
- `0x84D50` is **RunTask**.
- Fast Zombie's `0x31D30` handles animation events 1, 2 and 3,
  then delegates to `0x5AB50`.
- Fast Zombie's `0x32730` handles StartTask IDs `0x25`
  and `0x5E`, then delegates to `0x853F0`.
- Fast Zombie's `0x32770` handles RunTask IDs `0x26`
  and `0x5E`, then delegates to `0x84D50`.

### Fast Zombie StartTask task 0x25

RVA `0x32730`:
1. Checks `COND_TASK_FAILED` (bit `0x40000000`).
2. If clear, marks the current task complete
   (`this+0x194 = 4`).
3. Calls `GetScheduleOfType(0x2E)` through virtual slot
   `+0x174`.

The confirmed Fast Zombie mapping for type `0x2E` is
`FZombieJumpAttack`. Thus task `0x25` is a class-specific
transition into the jump-attack schedule when the current task has
not failed.

### Fast Zombie task 0x5E spans StartTask and RunTask

- StartTask `0x32730` accepts `0x5E` and returns without extra
  initialization.
- RunTask `0x32770` handles `0x5E` as the custom jump-flight
  execution:
  - aims toward the stored vector `this+0x25C..0x264`;
  - updates yaw through virtual slot `+0x118`;
  - chooses `fly_up` when frame <= 0;
  - chooses `fly_down` when frame > 0, then resets frame to 0;
  - checks the custom high capability bit and may set the custom
    activity/state field.

This is a task, not an animation event. The fact that Fast Zombie's
model has no embedded event `0x5E` is therefore irrelevant; remove
the model-event-based objection in section 71.

## 73. Restore the original jump schedule transition and failure chain

The common StartTask dispatcher at RVA `0x853F0` confirms that raw
task `0x3C` is a schedule switch:
1. Converts task data to integer.
2. Calls `GetScheduleOfType(data)` through virtual slot
   `+0x174`.
3. If a schedule is returned, installs it using helper
   `0x84A80`.

Therefore the named `FZombieJump` schedule's final entry
`(0x3C, 47)` really does switch to schedule type 47
(`0x2F`), which returns `FZombieJumpAttack`. The previous
withdrawal of this transition in section 70 was incorrect.

The common StartTask task `0x3D` writes its integer data to
`this+0x294`. Cross-checking its values against the confirmed
schedule map identifies this as the task-failure schedule override:

| Schedule | Task entry | Stored fail-schedule type | Result |
|---|---|---:|---|
| `FZombieJumpAttack` | `(0x3D, 48)` | 48 / `0x30` | `FZombieJumpLand` |
| `FZombieJumpLand` | `(0x3D, 45)` | 45 / `0x2D` | `FZombieExposed` |
| `FZombieExposed` | `(0x3D, 46)` | 46 / `0x2E` | `FZombieJumpAttack` |
| `FZombieVictoryDance` equivalent | `(0x3D, 0)` | 0 | No custom failure schedule |

The failure-schedule field is written by StartTask and later consumed
by the common task-failure handling. This validates the staged
jump/landing recovery chain previously described.

### Task 0x5B route-wait behavior, now correctly attributed

- StartTask `0x86207` calls helper `0x57530`, which checks the
  custom route queue state using `this+0x224`, `this+0x1AC`
  and `this+0x220`.
- RunTask `0x8509D` waits while `this+0x220` is nonzero.
- When route mode becomes zero, it checks `COND_TASK_FAILED` and
  marks the task complete if no failure is pending.

Thus task `0x5B` is the custom wait-for-route-completion task.
The earlier behavioral finding was correct; only its method-role
attribution had been confused.


## 74. Restore the StartTask-based cover/navigation findings

Sections 65–68 analyzed branches in the common StartTask dispatcher
`0x853F0`. Those findings remain valid. Their later withdrawal in
section 70 was based on the mistaken assumption that `0x853F0`
was HandleAnimEvent; that withdrawal is now itself withdrawn.

The relevant base StartTask table entries are:

| Task ID | StartTask target | Confirmed behavior |
|---:|---:|---|
| `0x47` | `0x85754` | Local geometric cover search via `0x5B780`; accepted candidate starts route mode `0x40` |
| `0x4B` | `0x85662` | Graph-based cover-node search; task data bounds the search; accepted node starts route mode `0x40` |
| `0x49` | `0x856DC` | Enemy-relative far-cover/navigation search; uses enemy handle, graph/position queries and the movement validator |
| `0x13` | `0x86012` | Select custom movement activity mode: sets `this+0x238=4` when ACT_RUN is available, otherwise 3 (ACT_WALK) |
| `0x5B` | `0x86207` | Check custom route-queue state; paired with RunTask `0x8509D` to wait for route completion |
| `0x59` | `0x8547A` | OR task data into `m_afMemory` |
| `0x5A` | `0x8549F` | Clear task-data bits from `m_afMemory` |
| `0x3C` | `0x855C6` | Resolve and install a schedule by numeric schedule type |
| `0x3D` | `0x864D5` | Set the task-failure schedule override in `this+0x294` |
| `0x3F` | `0x85588` | Set `m_IdealActivity` from task data |
| `0x3B` | `0x85C48` | Also sets `m_IdealActivity`, with the task-failure condition check |

### Restored cover-search conclusions

- Task `0x47` uses the local multi-candidate cover search described
  in section 66.
- Task `0x4B` uses the global navigation graph search described in
  sections 67–68. Its schedule data is `384.0`, and the method
  clamps this against half of the class-provided `784.0` value,
  leaving a 384-unit maximum.
- Task `0x49` is a separate enemy-relative far-cover search. The
  old section 60 description that treated it as a simple linked-goal
  arrival check is withdrawn; it is a StartTask navigation operation.

### Corrected schedule execution meaning

The original Fast Zombie schedules now decode coherently:
- `FZombieJump` uses `(0x3F, 7)` to request ideal activity 7
  (`ACT_HOP`), then `(0x3C, 47)` to switch to schedule type 47,
  which returns `FZombieJumpAttack`.
- `FZombieJumpAttack` uses `(0x3D, 48)` to set its failure
  schedule to type 48 (`FZombieJumpLand`), then task `0x5E`
  runs the custom jump-flight state machine.
- `FZombieJumpLand` uses `(0x3D, 45)` to set failure fallback
  to type 45 (`FZombieExposed`).
- `FZombieExposed` uses `(0x3D, 46)` to set failure fallback
  to type 46 (`FZombieJumpAttack`), then `(0x3C, 18)`
  installs the health-dependent cover schedule.

The earlier portable SDK task-name table in section 69 is not an
authoritative enum for this DLL. Use the original StartTask and
RunTask jump tables above for implementation.


## 75. Fast Zombie model event 3 is the actual launch impulse

The corrected `HandleAnimEvent` mapping makes the jump sequence
more precise:

- Event `0x01`: first claw-strike attack path.
- Event `0x02`: second claw-strike attack path.
- Event `0x03`: jump launch impulse.

Event `0x03` is handled by Fast Zombie's
`HandleAnimEvent` override at RVA `0x31D30`:
1. Calls the position/floor helper with `pev + 0x50`.
2. Sets `pev->movetype = MOVETYPE_FLY`.
3. Clears `FL_ONGROUND`.
4. Copies the saved `m_vecJumpVelocity` at `this+0x2D4`
   into `pev->velocity`.
5. Sets `m_flNextJump = gpGlobals->time + 3.0`.

This is the actual point where the previously computed jump velocity
is applied to the entity. The separate StartTask/RunTask `0x5E`
path controls the in-flight state and its completion/landing behavior;
it is not itself a model animation event.

The earlier section 71 statement that the source of `0x5E` was
unresolved because it did not appear in the MDL event list is
withdrawn: `0x5E` is a schedule task ID, while model event `0x03`
launches the jump.


## 76. Fast Zombie MDL activity mapping confirms the launch/attack sequence

The actual `fastzombie.mdl` sequence descriptors confirm these
activity mappings:

| Activity | Sequence label | Events |
|---|---|---|
| `ACT_IDLE = 1` | `idle` | none |
| `ACT_RUN = 4` | `run1` | none |
| `ACT_HOP = 7` | `jump1` | event `0x03` at frame 4 |
| `ACT_RANGE_ATTACK1 = 30` | `attack_left` | event `0x01` at frame 9 |
| `ACT_RANGE_ATTACK1 = 30` | `attack_right` | event `0x02` at frame 6 |
| `ACT_DIE_SIMPLE = 36` | `die_simple` | event `0x7D1` |
| `ACT_DIE_BACKWARD = 37` | `die_backwards` | event `0x7D1` |
| `ACT_DIEFORWARD = 38` | `death_during_run` | event `0x7D1` |

This ties the jump schedule to the model:
- `FZombieJump` sets ideal activity 7, selecting `jump1`.
- The model emits event 3 near the end of that sequence.
- Fast Zombie HandleAnimEvent event 3 applies the saved launch
  velocity and switches to `MOVETYPE_FLY`.
- The custom RunTask `0x5E` then manages the flight state and
  landing transition.

Likewise, the two attack animation sequences emit events 1 and 2,
which are handled by the same class-specific HandleAnimEvent method.


## 77. Distinguish the inherited enemy and target-entity handles

The original `hl.dll` is now available locally from the shared `ZombieEd11.rar` archive and the save-table descriptors have been rechecked directly against that binary.

The descriptor records containing the name pointers establish two distinct inherited members:

| Member | Field type | Object offset | Count |
|---|---:|---:|---:|
| `m_hEnemy` | `FIELD_EHANDLE` (4) | `0x100` | 1 |
| `m_hTargetEnt` | `FIELD_EHANDLE` (4) | `0x114` | 1 |

This resolves an important naming ambiguity in the earlier notes:

- Fast Zombie's think callback at RVA `0x0000A0B0` resolves the handle at `this + 0x100`; this is `m_hEnemy`, not `m_hTargetEnt`.
- The landing-schedule task `0x49` resolves `this + 0x114`, which is the separately saved `m_hTargetEnt` member.
- The callback's custom state at `this + 0x2d8` is also separate. The callback clears and tests it independently of the `m_hEnemy` handle. It must not be renamed `m_hTargetEnt` merely because it participates in target-selection logic.
- The two jump-velocity/aim vectors remain separate again: `m_vecJumpVelocity` is at `+0x2d4`, while the vector consumed by `RunTask(0x5e)` is at `+0x25c`.

The save table proves the member identity and offsets, but does not by itself prove which Fast Zombie call path assigns `m_hTargetEnt`. A generic code sequence elsewhere in the DLL writes data at offset `+0x114`, but its receiver has not been tied to the Fast Zombie vtable/call chain. That sequence is therefore not accepted as the assignment source. The next reverse-engineering pass must trace writes to the Fast Zombie instance's `+0x114` from its own methods and the schedule/task callers before the Android port uses this handle.

### Binary provenance for this pass

- Archive: `ZombieEd11.rar` (50,387,707 bytes).
- Extracted server DLL: `zombie/dlls/hl.dll` (1,093,687 bytes).
- PE32 i386, image base `0x10000000`, timestamp `2008-11-22 14:59:50`.
- Server DLL SHA-256: `0b1cbc9788f513626b3e45c5e9ca1d1bf5148f77d90665b85b868919deb506d7`.


## 78. Fast Zombie candidate latch is not an entity handle

The full candidate-acceptance branch in Think RVA `0x0000A0B0` was rechecked against the extracted server DLL. It confirms that `this + 0x2d8` is used as a boolean-like state latch in this callback:

- Invalid current enemy: the callback writes zero to `+0x2d8` and clears the inherited `m_hEnemy` handle at `+0x100` through the EHANDLE helper.
- Candidate accepted by helper `0x0000A840`: after the candidate's eligibility checks and target setup, the callback writes one to `+0x2d8`.
- The callback later tests `+0x2d8` to choose the existing-target versus candidate-acquisition path.

This is stronger than merely observing a pointer-sized access: the accepted-candidate branch explicitly writes the integer constant `1`, while the invalidation branch writes `0`. Therefore `+0x2d8` must be treated as a latch/state field in this Think routine, not as `m_hTargetEnt` or as the candidate entity pointer.

The candidate entity itself is returned transiently by helper `0xA840` in `EAX` and consumed by the caller for eligibility checks and setup. The inherited `m_hTargetEnt` at `+0x114` remains a third, separate field. Its assignment source in the Fast Zombie execution chain remains unresolved; the next pass must trace the actual writes to that inherited handle rather than equating it with either `m_hEnemy` or the candidate latch.


## 79. Corrected task-ID mapping: JumpLand task 0x49 reads m_hEnemy, not m_hTargetEnt

A fresh decode of the base StartTask jump table at VA `0x10086528` corrects the earlier attribution in this section. The task list for `FZombieJumpLand` at VA `0x100DE4C0` contains task ID `0x49`, but the jump-table entry for task ID `0x49` points to RVA `0x000856DC`, not `0x00085A14`.

The actual `0x49` branch at RVA `0x000856DC`:

1. Resolves the EHANDLE at `this + 0x100`, which the save table identifies as `m_hEnemy`.
2. Uses the enemy's entity data and the monster's virtual position/size methods to construct a hull/position check.
3. Calls the inherited monster check at RVA `0x0005B780` and updates the movement/task timer state. It does not read `this + 0x114`.

The previously analyzed branch at RVA `0x00085A14` is task ID `7` (jump-table index 6), not task ID `0x49`. That branch does resolve `m_hTargetEnt` at `this + 0x114`, computes full three-dimensional Euclidean distance between the target and monster origins, compares against exactly `1.0`, and on success copies the target origin to `this + 0x22C` before calling `0x00057760(this, 3, 0x40000000)`. It does not read task `flData`.

Therefore the exact distance-gate analysis remains valid for base StartTask task ID `7`, but it must not be described as the `FZombieJumpLand` task `0x49`. The JumpLand task `0x49` uses `m_hEnemy` at `+0x100`. The Fast Zombie `m_hTargetEnt` producer remains unresolved.


## 80. Excluding a misleading +0x114 writer: Nihilanth energy-ball initialization

A cross-reference pass found a routine at RVA `0x000635C0` that writes EHANDLE members at offsets `+0x100`, `+0x114`, and `+0x2DC` through the common EHANDLE assignment helper at RVA `0x00018800`. It initially looked like a possible producer for Fast Zombie's inherited `m_hTargetEnt`, but the caller identity rules it out.

The only direct caller found in this path is RVA `0x00062829`. Immediately before that call, the caller invokes helper `0x00019270` with the classname string at VA `0x100E74B0`. The string in the original DLL is exactly `nihilanth_energy_ball`. The returned entity pointer is kept in `EDI` and passed as the `this` pointer to `0x000635C0`; the original caller's entity and its resolved `m_hEnemy` are passed as arguments.

Therefore, `0x000635C0` initializes a newly created Nihilanth energy-ball entity and copies target-related handles into that entity's own fields. It is not evidence that the Fast Zombie instance's `this + 0x114` is assigned there. The writes at `+0x114` are a same-offset false positive caused by another entity class using the same inherited layout.

This pass narrows the search rather than closing it: the Fast Zombie `m_hTargetEnt` producer remains unconfirmed. Future candidates must be tied to the Fast Zombie receiver (the instance using the Fast Zombie vtable/call chain), not merely match offset `+0x114` or call the generic EHANDLE assignment helper.


## 81. The targetname-based +0x114 setter is a separate vtable path

The routine at VA `0x10010200` does write an EHANDLE at `this + 0x114`, but its caller chain can now be distinguished from the Fast Zombie class.

- The routine is called directly from VA `0x10010680` (the call at `0x100106EB`).
- VA `0x10010680` is present in the function-pointer table beginning at VA `0x100BC1C8`.
- Fast Zombie's vtable begins at VA `0x100C078C`, with its Spawn and Precache entries at RVAs `0x31FF0` and `0x320E0`; this is a different table.
- The caller at `0x10010680` uses its own event-ID dispatch and passes a value obtained from its own `pev` data to `0x10010200`. The latter resolves a named entity and stores the resulting EHANDLE at its receiver's `+0x114`.

Consequently, the targetname-resolution routine is a real `+0x114` setter for the class represented by the `0x100BC1C8` vtable, but there is no evidence that this receiver is a Fast Zombie. It must not be cited as the Fast Zombie `m_hTargetEnt` producer.

This also corrects the proposed next-search lead: following `0x10010200` alone does not close the Fast Zombie assignment path. The Fast Zombie-specific producer remains unresolved; the search must continue from its own vtable methods and inherited base-method call chain.


## 82. Fast Zombie's own method bodies do not directly write m_hTargetEnt

A byte-level cross-reference pass over the Fast Zombie implementation region was performed against the original DLL. The class-specific method bodies include Spawn (`0x31FF0`), Precache (`0x320E0`), both leap checks (`0x32170`, `0x32380`), PrescheduleThink (`0x325F0`), HandleAnimEvent (`0x31D30`), StartTask (`0x32730`), RunTask (`0x32770`), GetSchedule (`0x32870`), and schedule dispatch (`0x32990`). None of these method bodies directly reads or writes `this + 0x114`.

The Fast Zombie Think callback at RVA `0xA0B0` does resolve and clear `this + 0x100` (`m_hEnemy`) through the EHANDLE helpers, but it does not assign `m_hTargetEnt`. This is consistent with the earlier separation of the active enemy handle, the candidate latch at `+0x2D8`, and the landing-task target handle at `+0x114`.

The Fast Zombie vtable at VA `0x100C078C` also contains many inherited/base-method entries (including entries pointing into low-RVA shared code), so absence of a write in the class-specific methods does not prove the member is never assigned. It instead narrows the likely producer to an inherited base-class method or a shared engine/gameplay helper invoked outside the class-specific method bodies.

No assignment source is claimed in this section. The next pass should map the inherited vtable slots to their base implementations and cross-reference those implementations' EHANDLE writes, especially any base monster target/schedule setup path that can execute on a Fast Zombie instance.


## 83. Corrected virtual-method identity: animation events versus StartTask

The original virtual-method names were previously swapped. The call and fallback behavior establishes the correct identities:

- RVA `0x00031D30` is `HandleAnimEvent`. It reads an animation event ID, handles IDs 1, 2, and 3 locally, and forwards other events to RVA `0x0005AB50`. The latter's default path prints the literal diagnostic `Unhandled animation event %d for %s`.
- RVA `0x00032730` is `StartTask`. It handles task IDs `0x25` and `0x5E` locally and forwards other task IDs to the base StartTask at RVA `0x000853F0`.
- RVA `0x00032770` is `RunTask`, with custom handling for task IDs `0x26` and `0x5E`.

This correction also changes the correct route for the `m_hTargetEnt` investigation: task dispatch must be followed from `0x00032730` into base StartTask `0x000853F0`, not from animation-event handler `0x00031D30` into base animation-event handler `0x0005AB50`. The base StartTask jump table confirms task ID `7` reads `m_hTargetEnt`, while the Fast Zombie JumpLand task ID `0x49` reads `m_hEnemy`.


## 84. Shared movement helpers distinguish m_hTargetEnt from m_hEnemy

Two further shared movement/route helpers were identified reading the inherited handles through different paths:

- In the routine containing RVA `0x00057620`, the code validates the EHANDLE at `this + 0x114`, resolves it, obtains the referenced entity's origin, and passes that position to the route/position helper at RVA `0x00058A90`. This is a direct consumer of `m_hTargetEnt` as a world-space movement destination.
- In the routine containing RVA `0x000598A4`, a movement-mode discriminator selects which handle is resolved: mode value 1 selects `this + 0x114`, while mode value 2 selects `this + 0x100`. The resolved entity is then used in the subsequent movement/trajectory calculation. This is another independent confirmation that `m_hTargetEnt` and `m_hEnemy` are intentionally distinct inputs, not duplicate aliases.

Neither helper assigns either handle; both call the EHANDLE resolver. These consumers make the role of `m_hTargetEnt` more precise: it is used as a separately selected target/destination entity for movement calculations, while `m_hEnemy` remains the active enemy reference used by combat and leap acquisition.

The assignment producer is still not proven. The targetname/event routine at `0x00010200` remains a separate setter path whose caller has not been tied to the Fast Zombie vtable. The Fast Zombie port must therefore preserve the two-handle distinction and must not synthesize `m_hTargetEnt = m_hEnemy` without further evidence.


## 85. JumpLand schedule explicitly invokes the m_hTargetEnt consumer task

The schedule table for `FZombieJumpLand` is stored at VA `0x100DE510`. Its task-array pointer is VA `0x100DE4C0`, and its task count is 10. Reading the ten 8-byte task records gives these task IDs and float parameters:

| Index | Task ID | Parameter |
|---:|---:|---:|
| 0 | `0x3D` | 45.0 |
| 1 | `0x3B` | 1.0 |
| 2 | `0x59` | bit pattern `0xCF000000` |
| 3 | `0x49` | 0.0 |
| 4 | `0x13` | 0.0 |
| 5 | `0x5A` | bit pattern `0xCF000000` |
| 6 | `0x5B` | 0.0 |
| 7 | `0x59` | 2.0 |
| 8 | `0x1F` | 0.0 |
| 9 | `0x3D` | 22.0 |

This directly links the previously analyzed base StartTask branch for task ID `0x49` (RVA `0x00085A14`) to the Fast Zombie's own `FZombieJumpLand` schedule. The task is not an unrelated generic code path: it is explicitly part of the Fast Zombie landing sequence and consumes `m_hTargetEnt` to set the movement destination.

The table establishes the task's schedule position and parameter value (zero). The StartTask implementation independently proves that the branch does not read `flData`; therefore the zero parameter does not supply the target or distance threshold. The target handle must already be valid when this task begins, or the base task will fail through its invalid/too-close path.

This narrows the producer search to code that prepares the landing schedule or its target handle before task index 3 executes. It still does not identify the setter itself.


## 84. Another +0x114 producer candidate at RVA 0x71B20

A broader cross-reference of calls to the EHANDLE assignment helper at RVA 0x18800 found a second relevant pattern in the function at RVA 0x71B20:

- It obtains an entity pointer by calling the receiver's virtual function at vtable byte offset +0xCC.
- If the returned entity is non-null, it assigns that pointer to the EHANDLE at receiver +0x114.
- It then reads the receiver and target entity bounds, constructs a spatial offset, and passes the geometry to helper RVA 0xA11D0.

This is a genuine setter-like path for the +0x114 member, unlike a coincidental raw integer write. However, the only data-table reference to function RVA 0x71B20 found in the original DLL is in the vtable region around VA 0x100C9AC4. It is not present in the Fast Zombie vtable beginning at VA 0x100C078C. The Fast Zombie table's corresponding slot is a different function.

Therefore this is recorded as a separate entity-class producer candidate, not as the Fast Zombie setter. The remaining question is whether the function can be reached indirectly through a shared base method or a callback on a Fast Zombie instance. Until that call path is demonstrated, the Fast Zombie assignment source remains unresolved.


## 85. Fast Zombie vtable slot +0xCC resolves its pev->targetname

The Fast Zombie vtable at VA 0x100C078C has function RVA 0x18CA0 at byte slot +0xCC. This method was disassembled rather than treated as an unknown inherited slot:

1. It reads the entity's targetname string pointer from pev offset +0x1C8.
2. If the pointer is null, it returns null.
3. Otherwise it adds the global time base to the stored targetname value and calls the engine entity-search function with the literal string "targetname".
4. It validates the returned entity and returns its entity target pointer (the edict's private-data pointer at +0x7C).

This establishes that the Fast Zombie's +0xCC virtual method is a targetname resolver. It does not itself assign m_hTargetEnt.

The separate candidate setter at RVA 0x71B20 calls the receiver's own virtual slot +0xCC and stores the returned entity in +0x114. The shared use of slot +0xCC makes the two routines conceptually related, but the candidate setter's vtable owner is not the Fast Zombie vtable and no direct call from Fast Zombie to RVA 0x71B20 has been found. The relationship is therefore a lead, not proof that the Fast Zombie uses that setter.


## 86. The 0x71BF0-0x71CA0 target-navigation routine family

Further disassembly around the +0x114 setter reveals a coherent neighboring routine family:

- RVA 0x71C00 clears a small state field at +0x1C, calls the receiver's virtual +0xCC resolver, and stores the returned entity in the EHANDLE at +0x114.
- It resolves that handle through helper 0x187F0. If invalid, it calls the receiver's virtual +0x154 fallback.
- If valid, it installs callback RVA 0x71CA0 at object offset +0xD8, computes a point using the target's bounds and the receiver's origin/bounds, and calls shared vector/trace helpers.
- RVA 0x71CA0 resolves +0x114 again, checks target state, and proceeds through the target-directed movement/interaction path; if the handle is invalid it again invokes virtual slot +0x154.
- RVA 0x71BF0 is a separate callback that uses the resolved target to update movement/interaction state; it is installed into object offset +0x1C by RVA 0x71CA0.

This shows that the +0x114 handle in this routine family is not an arbitrary saved reference: it is the target entity for a target-directed movement/interaction callback. The setter at RVA 0x71B20 also derives its target through virtual slot +0xCC and computes a bounds-relative destination.

However, the method family is still not proven to be part of Fast Zombie's call chain. Fast Zombie's own +0xCC implementation is a targetname resolver, which is compatible with the interface used here, but interface compatibility alone does not prove that Fast Zombie invokes these routines. The assignment source for the Fast Zombie instance therefore remains open.


## 87. Fast Zombie callback/fallback vtable slots compared with the target-navigation family

The Fast Zombie vtable at VA 0x100C078C resolves two relevant slots:

- Byte offset +0xD8 points to RVA 0x31E0. This is a generic callback thunk: it reads a function pointer from object offset +0x24 and, when non-null, forwards four stack arguments to it.
- Byte offset +0x154 points to RVA 0x3430. This method calls the receiver's virtual slot +0x150 and stores the return value at object offset +0x184.

The target-navigation family at RVA 0x71BF0 installs its callback at object offset +0xD8 and falls back through virtual slot +0x154 when the target handle is invalid. Thus its object protocol uses offsets and virtual slots that also exist in the Fast Zombie vtable layout.

This is stronger structural compatibility evidence than the earlier +0xCC comparison alone, but it still does not prove that the 0x71BF0 routine is invoked on a Fast Zombie. The Fast Zombie vtable does not contain 0x71BF0 as a direct entry. A direct caller, shared base implementation, or callback registration path must still establish the receiver identity before this routine can be treated as the Fast Zombie m_hTargetEnt producer.


## 88. The targetname-based +0x114 setter is overridden by Fast Zombie

The vtable comparison now identifies the exact virtual slot used by the separate target-navigation family:

- In the other class's vtable at VA 0x100C9AB0, byte slot +0xD4 points to RVA 0x71E30. That method resolves a target through virtual slot +0xCC, assigns the resulting entity to +0x114, and then enters the target-navigation callback path.
- In the Fast Zombie vtable at VA 0x100C078C, the same +0xD4 slot points instead to RVA 0x31C0.
- RVA 0x31C0 is a callback thunk: it reads a function pointer from object offset +0x20 and forwards the task argument to it. It does not execute RVA 0x71E30.

This closes an important false lead. The targetname-based +0x114 setter at RVA 0x71E30 belongs to a different virtual implementation; Fast Zombie overrides that slot with its callback thunk. The shared +0xCC resolver and compatible object offsets are not sufficient to transfer the setter behavior to Fast Zombie. The Fast Zombie-specific producer remains unresolved.


## 89. All ten Fast Zombie schedules avoid the inherited m_hTargetEnt task branches

The ten schedule tables were decoded directly from the original DLL, including their task-array pointers, task counts, task IDs, and task data. The task IDs present across all ten schedules are:

- FZombieFail: 0x56, 0x3B, 0x02, 0x3C
- FZombieExposed: 0x56, 0x24, 0x3D, 0x3C
- FZombieTakeCoverFromEnemy: 0x56, 0x01, 0x3D, 0x47, 0x13, 0x5B, 0x59, 0x1F
- FZombieTakeCoverFromEnemy2: 0x56, 0x01, 0x1F, 0x3D, 0x4B, 0x13, 0x5B, 0x59, 0x1F
- FZombieTakeCoverFromBestSound: 0x3D, 0x56, 0x46, 0x13, 0x5B, 0x59, 0x57
- FZombieHide: 0x56, 0x3B, 0x01, 0x3C
- FZombieHunt: 0x08, 0x13, 0x5B
- FZombieJump: 0x56, 0x3F, 0x3C
- FZombieJumpAttack: 0x3D, 0x5E
- FZombieJumpLand: 0x3D, 0x3B, 0x59, 0x49, 0x13, 0x5A, 0x5B, 0x59, 0x1F, 0x3D

The base StartTask jump table at VA 0x10086528 has four task branches that resolve the inherited EHANDLE at object offset +0x114: task IDs 0x07 (branch RVA 0x85A14), 0x22 (0x8591B), 0x52 (0x8640E), and 0x53 (0x86456). None of those four task IDs appears in any of the ten Fast Zombie schedules. In contrast, JumpLand task 0x49 maps to branch RVA 0x856DC and resolves m_hEnemy at +0x100.

This is the strongest evidence so far that m_hTargetEnt is merely an inherited CBaseMonster save-table member for this class, not an active Fast Zombie AI dependency. Its presence in the save/restore descriptor does not imply that the Fast Zombie's own schedules assign or consume it. Combined with the absence of +0x114 accesses in the Fast Zombie-specific methods, the current port should not invent a Fast Zombie target-handle assignment path. The field can remain part of the inherited layout unless further evidence shows an external/custom schedule invoking task IDs 0x07, 0x22, 0x52, or 0x53 on this entity.


## 90. JumpAttack task 0x5E and the jump-schedule trigger task 0x25

The Fast Zombie StartTask override at RVA 0x32730 handles task 0x25 by checking the airborne/state flag at object +0xFC. If the flag is not set, it writes 4 to +0x194, then calls virtual slot +0x174 with schedule type 0x2E. The schedule-type dispatcher at RVA 0x32990 maps type 0x2E to the FZombieJumpAttack table at VA 0x100DE4A8. This call is therefore an explicit JumpAttack-schedule request, not a generic FZombieJump request.

For task 0x5E, StartTask returns without additional setup. RunTask at RVA 0x32770 handles both task 0x26 and 0x5E through the custom path. It:

1. Copies the saved direction vector at object +0x25C into a temporary vector and calls helper 0x5A770 to update ideal yaw according to the current movement/activity state.
2. Reads the current animation frame from pev +0x28 and compares it with 0.0.
3. Selects the model sequence named fly_down when the frame is at or below zero, or fly_up when it is above zero; it writes the resolved sequence index to pev +0x128 and resets pev +0x130 to zero.
4. Calls the sequence/animation update virtual methods, then applies the activity/ground-state transition checks. Unrecognized task IDs fall back to base RunTask at RVA 0x84D50.

This distinguishes the two vectors used by the leap behavior: +0x25C is the facing/animation direction consumed by RunTask 0x5E, while +0x2D4 is the launch velocity consumed by the jump animation event and flight transition. The custom task does not access m_hTargetEnt.


## 91. Fast Zombie schedule-type dispatch map

The schedule-type dispatcher at RVA 0x32990 uses a byte lookup table at VA 0x10032A58 and a branch table at VA 0x10032A34. The relevant mappings recovered from the actual branch targets are:

| Schedule type | Returned schedule |
|---:|---|
| 0x08 | FZombieHide, when the state check at +0x18C equals 2; otherwise base fallback |
| 0x0C | FZombieHunt |
| 0x12 | FZombieTakeCoverFromEnemy or FZombieTakeCoverFromEnemy2, selected by the float condition in the branch |
| 0x13 | FZombieTakeCoverFromBestSound |
| 0x17 | FZombieJumpAttack |
| 0x29 | FZombieFail, when the state check at +0x18C equals 2; otherwise base fallback |
| 0x2D | FZombieExposed |
| 0x2E | FZombieJumpAttack |
| 0x2F | FZombieJumpAttack |
| 0x30 | FZombieJumpLand |

All other values in the dispatch range fall back to the base schedule-type handler at RVA 0x28410. In particular, the StartTask task 0x25 request for type 0x2E selects FZombieJumpAttack.

The FZombieJump schedule table at VA 0x100DE480 is present in the ten-entry schedule-name list passed by the method at RVA 0x32140, but the switch dispatcher at RVA 0x32990 does not return that table for any of the observed schedule types. The list-based helper at RVA 0x28380 compares schedule names, so the table remains discoverable through that list interface; no normal GetScheduleOfType route to FZombieJump has been demonstrated. Treat it as registered schedule data whose ordinary runtime selection is still unproven, rather than assuming it is the schedule selected by type 0x2E.


## 92. Corrected leap trajectory origin: the candidate point is relative to the Fast Zombie

The two leap-check routines were re-traced with the base pointer and entvars pointer tracked explicitly. In both functions, the pointer used to build the candidate vector is loaded from `this + 0x4` (the Fast Zombie's own `pev`) and then advanced to `pev->origin`. The random offsets and +160 Z displacement are therefore applied to the monster's own origin, not to the enemy's origin. The earlier description of a randomized point around the enemy is withdrawn.

The trace uses the monster's own hull data and checks whether the elevated, laterally offset jump point is unobstructed. The launch vector is then calculated from the resulting displacement and `sv_gravity`, and stored at `+0x2D4`. The enemy handle at `+0x100` gates whether the leap check is eligible; it is not the source of the candidate endpoint coordinates.

This also clarifies why RunTask 0x5E separately consumes `m_vecEnemyLKP` at `+0x25C`: the launch trajectory is a self-relative ballistic impulse, while the enemy last-known position controls the monster's facing during the airborne phase.


## 93. Exact distance gates in the two leap checks

The second argument to both range-check methods is the distance argument (the methods use the standard two-float range-check calling convention). The disassembly exposes these exact gates:

- In RVA 0x32170, the distance is compared with 128.0. Distances at or below 128 bypass the extra condition test. Greater distances require bit 0x80000000 to be set in the state word at object +0x254. The method then validates m_hEnemy, performs the clear-hull trace, and calculates/stores the launch vector.
- In RVA 0x32380, the enemy is first resolved and must have FL_ONGROUND (bit 0x200 in its pev flags). If the jump cooldown has elapsed, the object's +0xFC bit 0x20 is clear, and the distance is at or below 512.0, this method has an early success return before the full trajectory calculation. Otherwise it enters the full path: the cooldown must have elapsed, and distances above 128.0 again require bit 0x80000000 at +0x254; then the enemy handle is validated, the same hull-clearance/ballistic calculation runs, and +0x2D4 is written.

The early-success branch in RVA 0x32380 does not write +0x2D4 itself. The code therefore distinguishes an eligibility shortcut from the full path that refreshes the ballistic launch vector. Do not simplify the two checks into one shared distance threshold: their grounded-state, cooldown, +0xFC bit, and +0x254 bit gates differ.


## 94. Memory-flag tasks explain the +0x254 leap-check gate

The inherited save-table descriptor identifies object offset +0x254 as `m_afMemory` (FIELD_INTEGER), not an unnamed custom condition word. The base StartTask jump table maps task ID 0x59 to RVA 0x8547A and task ID 0x5A to RVA 0x8549F:

- Task 0x59 converts its task float to an integer and ORs the result into `m_afMemory`.
- Task 0x5A converts its task float to an integer, inverts that mask, and ANDs it out of `m_afMemory`.

In FZombieJumpLand, the first task 0x59 carries float bit pattern 0xCF000000 (−2147483648.0); the conversion produces 0x80000000, setting the high memory bit. Task 0x5A later carries the same value and clears that bit. The second task 0x59 carries 2.0 and sets bit 0x2. This directly explains why the leap-check routines gate long-distance attempts on `(m_afMemory & 0x80000000) != 0`: the schedule explicitly sets and clears that inherited memory bit.

The save-table descriptor also resolves the custom render field precisely: `m_iTargetRanderamt` is FIELD_INTEGER at offset +0x2F4. PrescheduleThink at RVA 0x325F0 writes 20 or 255 to this field before moving `pev->renderamt` toward it.


## 95. JumpLand task 0x3D sets the pending schedule-type override at +0x294

The base StartTask branch for task 0x3D is RVA 0x864D5. It converts the task's float data to an integer and writes the result to object +0x294. This field is consumed by the base monster scheduler at RVA 0x84C35: when the schedule transition condition is met, a nonzero +0x294 value is passed to virtual GetScheduleOfType at vtable slot +0x174; if +0x294 is zero, the scheduler requests type 0x29 instead. The field is therefore a pending schedule-type override, although its original member name is not present in the recovered save table.

FZombieJumpLand uses task 0x3D twice:

- At the start, task data 45.0 becomes schedule type 0x2D, which the Fast Zombie dispatcher maps to FZombieExposed.
- At the end, task data 22.0 becomes schedule type 0x16, which falls through to the base schedule-type handler.

This explains why the JumpLand task list carries two different task-0x3D values: it changes the schedule to request on the next transition, rather than setting a render amount or a movement vector. The field at +0x294 is distinct from `m_iTargetRanderamt` at +0x2F4 and `m_iFrustration` at +0x2F8.


## 96. Additional JumpLand task behavior: ideal activity, facing, and movement completion

Several remaining tasks in FZombieJumpLand can now be tied to concrete base StartTask branches:

- Task 0x3B maps to RVA 0x85C48. It converts task data to an integer and writes it to object +0x184 (`m_IdealActivity`). In JumpLand its data is 1.
- Task 0x1F maps to RVA 0x85966. It copies `m_vecEnemyLKP` from +0x25C into a temporary vector, calls helper 0x5A770 to update ideal yaw toward that position, and then calls the base task-completion helper at RVA 0x85380.
- Task 0x13 maps to RVA 0x86012. It requests a route using movement mode 4 through helper 0x5410; it stores route mode 4 when successful or mode 3 on failure, and sets `m_IdealActivity` to 4 when the monster is not in the airborne state.
- Task 0x5B maps to RVA 0x86207. It calls helper 0x57530, which checks the current route/movement state, then evaluates the monster's task-state flag at +0xFC before continuing through the common task-completion path.

Together with sections 89, 94, and 95, this gives a much clearer JumpLand flow: set a pending exposed/fallback schedule type, set activity and memory bits, validate the current enemy through task 0x49, configure route/movement state, clear or replace memory bits, face the enemy's last-known position, and finally restore the ordinary schedule-type override. None of these mapped tasks uses m_hTargetEnt.


## 98. Exact GetSchedule frustration and jump-selection gates

The Fast Zombie GetSchedule override at RVA 0x32870 has a narrow custom path before falling back to the base scheduler:

1. It only enters the custom branch when `m_MonsterState` at +0x18C is 1 or 2.
2. It requires condition bit 0x10000000 in `m_afConditions` at +0xFC to be clear; if set, it immediately falls back to the base GetSchedule.
3. It reads `pev->movetype` at offset +0x108. When that value equals 6 (`MOVETYPE_TOSS`), it checks the Fast Zombie's own `FL_ONGROUND` bit at `pev->flags` (+0x1A4). If grounded, it changes movetype back to 4 (`MOVETYPE_STEP`) and requests schedule type 0x30 (FZombieJumpLand); if still airborne, it requests type 0x2E (FZombieJumpAttack).
4. Outside that special state, condition bit 0x20000 increments `m_iFrustration` at +0x2F8. Once the counter exceeds 3, it resets the counter to zero and requests schedule type 0x13 (FZombieTakeCoverFromBestSound).
5. If the frustration branch is not taken, condition bit 0x800 requests schedule type 0x16; otherwise the method falls back to the base GetSchedule.

The `MOVETYPE_TOSS`/`FL_ONGROUND` transition is explicit in the code; the condition masks and schedule-type results are direct from the branch logic. This provides the exact frustration threshold and explains how the jump attack/landing schedules are selected separately.


## 100. Animation event 3 launches with MOVETYPE_TOSS; events 1 and 2 are melee slashes

The corrected HandleAnimEvent method at RVA 0x31D30 has three class-specific event branches:

- Event 1 emits the `Slash left!` diagnostic and invokes the melee trace/attack helper with range 70.0, damage `sk_zombie_dmg_one_slash + 10.0` (converted to integer), and damage type 4 (`DMG_SLASH`).
- Event 2 emits the `Slash right!` diagnostic and invokes the same melee trace/attack helper with the same range, damage formula, and damage type.
- Event 3 is the leap-launch event. It sets `pev->movetype` (offset +0x108) to 6 (`MOVETYPE_TOSS`), clears `FL_ONGROUND` (bit 0x200 in `pev->flags`), copies `m_vecJumpVelocity` (+0x2D4) into `pev->velocity`, and sets `m_flNextJump` (+0x2D0) to global time + 3.0 seconds.

This closes the state transition seen in GetSchedule: after event 3, the monster is in MOVETYPE_TOSS with FL_ONGROUND cleared. While airborne, GetSchedule can request FZombieJumpAttack (type 0x2E); once the same entity is observed with FL_ONGROUND set, it changes movetype back to MOVETYPE_STEP and requests FZombieJumpLand (type 0x30).


## 101. Recovered ballistic scale used to construct m_vecJumpVelocity

Both leap-check routines use the same gravity-derived scale after the hull trace succeeds. Let g be the value returned by the `sv_gravity` cvar and let D be the candidate displacement from the monster's origin. The x87 sequence evaluates:

`scale = sqrt(320 / g) * g / 160 = sqrt(320 * g) / 160`

It then stores each component of `D * scale` into `m_vecJumpVelocity` at +0x2D4. Because the candidate point is constructed with a +160 Z displacement, the resulting vertical component is `sqrt(320 * g)`, the standard initial vertical speed required to reach a 160-unit rise under gravity g. The horizontal components use the same scale factor and the randomized X/Y displacement.

The trace start is raised 36 units above the monster origin, while the candidate endpoint is raised 160 units and receives the two random horizontal offsets. The candidate is rejected if the hull trace is obstructed or its fraction is not exactly 1.0. This records the actual constants and formula without substituting a generic jump-velocity approximation.


## 102. JumpAttack explicitly schedules JumpLand as its successor

The exact task data in the schedule arrays closes the normal leap sequence:

- FZombieJumpAttack contains task 0x3D with data 48.0, followed by task 0x5E. Task 0x3D writes 48 (0x30) to the pending schedule-type field at +0x294. Type 0x30 resolves to FZombieJumpLand. Task 0x5E then runs the custom airborne facing/animation logic.
- FZombieJumpLand begins with task 0x3D data 45.0, setting pending type 0x2D (FZombieExposed), runs its landing/movement/memory tasks, and ends with task 0x3D data 22.0, setting pending type 0x16 for the base schedule handler.

This confirms that +0x294 is used as a schedule-transition override across the leap chain: JumpAttack queues JumpLand, and JumpLand queues Exposed before finally returning to the base schedule path. The GetSchedule MOVETYPE_TOSS/FL_ONGROUND check is the state-based selector during the transition, while the task 0x3D values explicitly prepare the successor schedule.


## 103. Original archive inventory and remaining reverse-engineering inputs

The full 31-entry `ZombieEd11.rar` archive was listed after the server-DLL pass. Besides `zombie/dlls/hl.dll`, the remaining executable/resource inputs are:

- `zombie/cl_dlls/client.dll` (421,888 bytes): client-side HUD, prediction, event, and presentation code; not yet reverse-engineered in this pass.
- `zombie/cached.wad` and `zombie/cached_old.wad` (616,036 bytes each), plus `zombie/editor.wad` (41,360 bytes): texture resources.
- `zombie/devkit/zombie.fgd` (71,639 bytes) and `zombie/devkit/zombiehulls.txt`: editor entity definitions and hull notes.
- `zombie/events/barnaclegun.sc`: client event script.
- Configuration, menu/splash assets, and text-scheme files.

The archive contains no separate model or sound files; those are expected to be supplied by the game's shared content or other installation packages. No additional custom `monster_*` classname beyond the already identified Fast Zombie, base Zombie, dead Zombie, and four infected-human variants was found in the server DLL string scan. The next distinct executable target after completing the Fast Zombie server behavior is therefore the client DLL, rather than another custom zombie NPC in this archive.


## 104. JumpLand does not establish m_hTargetEnt before task 0x49

The raw schedule data at VA `0x100DE510` points to the FZombieJumpLand task array at VA `0x100DE4C0`. Decoding its ten task records in order gives:

| Order | Task ID | Task data |
|---:|---:|---:|
| 1 | `0x3D` | 45.0 |
| 2 | `0x3B` | 1.0 |
| 3 | `0x59` | -2147483648.0 |
| 4 | `0x49` | 0.0 |
| 5 | `0x13` | 0.0 |
| 6 | `0x5A` | -2147483648.0 |
| 7 | `0x5B` | 0.0 |
| 8 | `0x59` | 2.0 |
| 9 | `0x1F` | 0.0 |
| 10 | `0x3D` | 22.0 |

Task `0x49` is therefore the fourth task in JumpLand. The three preceding tasks have already been mapped: task `0x3D` sets the pending schedule-type override at `+0x294`; task `0x3B` sets ideal activity at `+0x184`; and task `0x59` sets a bit in `m_afMemory` at `+0x254`. None of these branches assigns the EHANDLE at `+0x114`.

This proves that JumpLand's own task sequence does not prepare `m_hTargetEnt` before task `0x49` consumes it. The handle must already have been populated before JumpLand reaches that task, or be populated by an external callback that runs between task transitions. The schedule table itself provides no target-handle setter.

The route code confirms the member's role but is not its producer. In the movement-route dispatcher at RVA `0x57560`, route mode 1 resolves `this + 0x114` and passes the target entity's origin to route builder `0x58A90`; route mode 2 instead resolves `this + 0x100` (`m_hEnemy`) and uses the enemy last-known position. The movement update routine at RVA `0x596E0` independently selects the target handle for route mode 1 and the enemy handle for route mode 2. These are read/consume paths, not assignments.

The remaining producer search is consequently narrowed to the code that prepares or transitions the Fast Zombie into FZombieJumpLand, including the preceding FZombieJumpAttack completion path and any inherited movement-target setup callback. No assignment is inferred from the route readers.


## 105. Fast Zombie GetSchedule and base fallback do not assign m_hTargetEnt

The Fast Zombie GetSchedule override at RVA `0x32870` was checked again as a possible pre-JumpLand producer. Its custom branches inspect `m_MonsterState` at `+0x18C`, condition bits at `+0xFC`, `pev->movetype` at `pev + 0x108`, and `pev->flags` at `pev + 0x1A4`. It requests schedule types through virtual slot `+0x174`; the grounded airborne transition requests type `0x30` (FZombieJumpLand), while the airborne branch requests type `0x2E` (FZombieJumpAttack). No branch reads or writes `this + 0x114), and there is no EHANDLE assignment call in this method.

When its custom state checks do not select a special schedule, the override calls the base GetSchedule implementation at RVA `0x866C0`. The base implementation was cross-checked across its body: it manipulates schedule/condition state and may clear `m_hEnemy` at `+0x100`, but it contains no access to `m_hTargetEnt` at `+0x114` and no assignment to that handle.

This rules out both the Fast Zombie's schedule-selection override and its ordinary base GetSchedule fallback as the direct producer of the handle before the JumpLand transition. The transition itself is only a schedule-type request; it does not carry an entity pointer or populate `m_hTargetEnt`.

The remaining likely source is earlier target setup in the inherited monster task/movement flow, or an external gameplay callback that stores a target handle before the airborne/landing schedule sequence. The handle producer is still unconfirmed.


## 106. The targetname-to-EHANDLE setter at RVA 0x71B20 belongs to another vtable

Another apparent setter was identified at RVA `0x71B20`. It calls virtual slot `+0xCC` on its receiver, stores the returned entity in `this + 0x114` through the EHANDLE helper, and then computes a destination from the target entity's bounds. Its companion think routine at RVA `0x71BF0` and callback at RVA `0x71E30` also resolve or replace the same handle.

This code is not part of Fast Zombie:

- The method pointer `0x10071B20` is referenced by the vtable at VA `0x100C9AC4`.
- Fast Zombie's vtable is at VA `0x100C078C`; it does not contain `0x10071B20`.
- The constructor at RVA `0x71EAF` installs a separate vtable at VA `0x100C9CC8` for the associated helper/entity object.
- The virtual method at Fast Zombie's own slot `+0xCC` resolves to RVA `0x18CA0`, a targetname lookup helper. That lookup capability alone does not establish that Fast Zombie calls the unrelated `0x71B20` setter.

The setter is therefore another valid `+0x114` writer for a different entity class, not proof of the Fast Zombie producer. The useful distinction is that Fast Zombie inherits a targetname lookup virtual at `+0xCC`, but the method that copies its result into `m_hTargetEnt` has not yet been found in the Fast Zombie call chain.


## 107. Base RunTask has a second independent consumer of m_hTargetEnt

The base RunTask dispatcher at RVA `0x84D50` contains another explicit `m_hTargetEnt` read, separate from JumpLand StartTask task `0x49`:

- At RVA `0x84DA2`, it compares the active task ID with `0x41`.
- For task `0x41`, it resolves the handle at `this + 0x114`.
- For the alternate branch, it resolves `this + 0x100` (`m_hEnemy`).
- Both paths then calculate a distance from the selected entity to the monster and use that distance in the task's completion/range logic.

This is a second base task path that deliberately distinguishes a target entity from the current enemy. It reinforces that `m_hTargetEnt` is a general-purpose movement/task target inherited by Fast Zombie, not a synonym for the active combat enemy.

The branch is read-only with respect to the handle. It does not reveal who assigns it. The producer search must therefore include the setup paths for base task `0x41` as well as the setup path for JumpLand task `0x49`; both may share an earlier target-acquisition helper.


## 108. Fast Zombie inherits the targetname resolver at vtable slot +0xCC

The Fast Zombie vtable entry at slot `+0xCC` points to RVA `0x18CA0`. The method reads the receiver's `pev->target` string at `pev + 0x1C8`, calls the global entity finder with the key `targetname`, validates the returned entity, and returns its private entity pointer. It is therefore the inherited GetNextTarget-style resolver.

This explains the source of the entity returned by the unrelated setter at RVA `0x71B20`: that method calls virtual slot `+0xCC`, then copies the returned entity into its own `+0x114` EHANDLE. Fast Zombie has the same resolver available through its own vtable, but its known class-specific methods and GetSchedule path do not call a setter that stores this return value into `m_hTargetEnt`.

The distinction is important for the port:
- `pev->target` is a targetname string used by the resolver.
- Slot `+0xCC` returns the entity whose `targetname` matches that string.
- `m_hTargetEnt` at `+0x114` is a separate EHANDLE that must be explicitly assigned.
- The presence of the resolver in Fast Zombie's vtable does not prove that Spawn, Think, or the jump schedules populate the handle.

This gives a concrete candidate input for the still-missing setter (the monster's `pev->target` field), but the Fast Zombie callsite that copies the resolved entity into `m_hTargetEnt` remains unlocated.


## 109. Corrected target-handle null-guard path: generic task 0x07

The earlier attribution of this null-dereference to JumpLand task `0x49` was incorrect. Fast Zombie task `0x49` is the enemy-relative far-cover/navigation operation described in section 74 and uses `m_hEnemy`.

The actual unsafe path is the generic base StartTask task `0x07`:

- EHANDLE resolver RVA `0x18840` returns null when the edict/serial pair is invalid.
- Generic StartTask task `0x07` resolves `this+0x114` (`m_hTargetEnt`) and dereferences the returned pointer without a null check.
- No Fast Zombie custom schedule contains task `0x07`.

**Disposition:** keep this as a post-port compatibility test only. Do not add a speculative setter or alter the recovered Fast Zombie schedules. After the full native port, test whether any real Fast Zombie runtime path can invoke generic task `0x07` with an invalid `m_hTargetEnt`. Only address it if that condition is reproduced.

## 110. Fast Zombie schedules do not contain a target-handle setup task

All ten custom schedule task arrays were decoded directly from the data section:

| Schedule | Task IDs in execution order |
|---|---|
| FZombieFail | 56, 3B, 02, 3C |
| FZombieExposed | 56, 24, 3D, 3C |
| FZombieTakeCoverFromEnemy | 56, 01, 3D, 47, 13, 5B, 59, 1F |
| FZombieTakeCoverFromEnemy2 | 56, 01, 1F, 3D, 4B, 13, 5B, 59, 1F |
| FZombieTakeCoverFromBestSound | 3D, 56, 46, 13, 5B, 59, 57 |
| FZombieHide | 56, 3B, 01, 3C |
| FZombieHunt | 08, 13, 5B |
| FZombieJump | 56, 3F, 3C |
| FZombieJumpAttack | 3D, 5E |
| FZombieJumpLand | 3D, 3B, 59, 49, 13, 5A, 5B, 59, 1F, 3D |

Task `0x49` is the enemy-relative far-cover operation and uses `m_hEnemy`; it does not consume `m_hTargetEnt`. None of the tasks in these ten schedules assigns `m_hTargetEnt`.

The generic task `0x07` null-handle dereference is outside these schedule arrays. Its post-port test disposition is recorded in section 111.

## 111. Deferred compatibility check: generic target-handle task 0x07 validity

**Status: recorded for post-port validation; do not change the original behavior or block the port on this issue.**

The null-dereference path described in the earlier analysis belongs to base StartTask task ID 0x07, not Fast Zombie's JumpLand task 0x49. This is retained as a post-port compatibility check only. Complete the Fast Zombie port first; then test whether any actual Fast Zombie runtime path can invoke task 0x07 with an invalid m_hTargetEnt.

Until that post-port test:
- Do not add a speculative m_hTargetEnt assignment.
- Do not alter Fast Zombie's recovered schedule sequence to hide the condition.
- Do not add an unverified fallback target.
- Keep this as a known compatibility/test item, not a current implementation blocker.

The runtime test should record whether task 0x07 is ever entered by Fast Zombie, the handle validity at entry, and the schedule/task transition that led there. Only if the port actually reaches this path with an invalid handle should a fix be considered.


## 112. Client DLL recovered: zombie gameplay is implemented as a client-side HUD/UI layer too

The original archive's `zombie/cl_dlls/client.dll` has now been extracted and fingerprinted separately from the server DLL:

- PE32 i386, image base `0x10000000`, timestamp `2008-11-22 11:43:50`.
- File size: 421,888 bytes.
- SHA-256: `3eac040e7096ce7b1a51fc76c4b44e1fcbb36b38135e37fea8de4d547a1e6925`.

Its import table shows a conventional GoldSrc client DLL with VGUI support. Its exported GoldSrc HUD entry points include `HUD_Init`, `HUD_Redraw`, `HUD_UpdateClientData`, `HUD_Frame`, `HUD_PostRunCmd`, `HUD_ProcessPlayerState`, `HUD_StudioEvent`, `HUD_TempEntUpdate`, and the normal player-movement/prediction callbacks.

The string table establishes that the client is not merely a stock HUD. It contains zombie-specific presentation and menu content, including:

- A custom claw weapon sprite reference: `sprites/weapon_claws_alt.spr`.
- Zombie shop/upgrade descriptions: resurrection of dead zombies, host-health drain with doubled attack speed, protecting the headcrab with claws, commanding other zombies, increased ammo capacity, faster/longer jumping, host-health gain from eating, headcrab health, and a speed/damage upgrade.
- Zombie Orders UI strings.
- Team selection UI strings and commands, including `jointeam 1` through `jointeam 5`, team names/colors, and team information text.
- Standard multiplayer message handlers and HUD strings: `DeathMsg`, `TeamInfo`, `TeamScore`, `ScoreInfo`, `InitHUD`, and `ResetHUD`.

This proves the original mod's infection/zombie gameplay includes client-side HUD, team selection, upgrade/shop UI, and zombie command presentation. These are separate from the server-side NPC behavior and must be ported through the client bridge or launcher UI; implementing only the server entities would leave major visible functionality missing.

No client code has been modified yet. The next client pass will map the message handlers and identify which zombie-specific strings belong to the shop, zombie order menu, team selection, and claw HUD paths.


## 113. Original client upgrade and zombie-class menu data

The client string references and their UI-construction code identify a dedicated zombie class/upgrade interface. The three zombie classes are represented by distinct menu entries:

| Class | Display label | Description | Cost |
|---|---|---|---:|
| Breeder | Breeder | Incubator for parasites | 20 gp |
| Rusher | Rusher | Fastest and deadliest | 20 gp |
| Crasher | Crasher | Strong, solid and... slow | 20 gp |

The upgrade menu contains the following entries and exact displayed prices:

| Upgrade label | Client description | Cost |
|---|---|---:|
| Move Command | Order your species to move in position | 80 gp |
| Mass Ressurect | Allows you to ressurect dead zombies | 80 gp |
| BabyCrabs | Creates an babycrab eggsack on you | 80 gp |
| Critical Strike | Instantly kills not awared enemy | 80 gp |
| Stealth | Now your steps won't be heard | 80 gp |
| Frenzy | Drains host health, doubles attack speed | 80 gp |
| Shield | Ability to protect headcrab with your claws | 80 gp |
| 30% bullet dmg | Bullets does only 30% damage to you | 80 gp |
| Regeneration | Slowly regenerates headcrab hp | 80 gp |
| Zombie Orders | Ability to command other zombies | 30 gp |
| Barnacles | Ability to use barnacles as weapon | 30 gp |
| Ammo Upgrade | You can carry more ammo | 30 gp |
| Ignore Armor | Ability to pierce any armor | 30 gp |
| Silent Walk | Now your steps won't be heard | 30 gp |
| Long Jump | Ability to jump faster and longer | 30 gp |
| Acid Throw | Ability to throw acid | 30 gp |
| Armor Upgrade | +0.5 host healthpoints from eating | 30 gp |
| Health Upgrade | +5 headcrab healthpoint | 30 gp |

The prices and labels above are literal client-side display strings. They establish the intended shop catalogue and UI costs, but do not by themselves prove the server-side purchase validation, stacking rules, prerequisites, or exact mechanical implementation. Those must be recovered from server message/command handlers before reproducing the shop.

The UI construction code references the class descriptions and labels while creating VGUI panels and action controls. This confirms that the three zombie classes and the upgrade catalogue are actual client UI elements, not unused documentation strings. The same client also contains separate Zombie Orders UI text and team-selection controls; these should be treated as separate screens/flows rather than merged into the ordinary GoldSrc scoreboard.

## 114. Deferred JumpLand bug remains a post-port test only

Section 111 is the active disposition for the task-0x49 invalid-handle concern: it is recorded, intentionally not fixed during reverse engineering, and must not delay implementation. The client UI analysis does not change that decision. Revisit it only after the Fast Zombie/server code has been ported and a runtime test can establish whether the Android build actually reaches task 0x49 with an invalid target handle.


## 115. Client-side command/menu hooks confirm separate zombie interaction paths

The client binary contains a separate command-menu configuration path, distinct from the VGUI upgrade catalogue. Its strings include:

- `commandmenu.txt` as the configuration file.
- `ForceCloseCommandMenu` as a registered/recognized command string.
- `zomtypechoose%d` as a parameterized zombie-class selection command.
- `T1Chckd`, `T2Chckd`, `T2NewBut`, and `BuyKey` as internal menu/control identifiers.
- `Breeder menu`, `Rusher menu`, and `Crasher menu` as class-specific menu names.
- Error paths for invalid upgrade indices and invalid class values outside 1, 2, or 3.

This establishes three client-side control layers: the class-selection UI, the upgrade purchase UI, and the configurable command menu. The `zomtypechoose%d` string indicates that class selection is emitted through a numbered command family; the exact number-to-class mapping and server-side handler still need to be recovered rather than guessed from menu order.

The invalid-class diagnostic explicitly limits the accepted class selector to values 1, 2, and 3. This is consistent with the three class choices (Breeder, Rusher, Crasher), but the exact mapping from numeric value to displayed class remains unconfirmed in this pass.


## 116. Server command suffixes map the three zombie classes and upgrade IDs

The server-side command dispatcher contains literal command strings and the corresponding purchase/grant branches. The class-selection mapping is now confirmed by the success messages and the class setter arguments:

| Console command | Selected class | Internal class value | Price |
|---|---|---:|---:|
| `zomtypechoose0` | Crasher | 1 | 20 gp |
| `zomtypechoose1` | Rusher | 2 | 20 gp |
| `zomtypechoose2` | Breeder | 3 | 20 gp |

The class selection branches check the player's available points, subtract 20, set the class value through the class setter, and emit the matching success message. The command suffix is therefore not the internal class value: it is zero-based while the stored class value is one-based.

The server also embeds the complete numbered ability-command family:

| Command | Ability name / server confirmation string | Client menu price |
|---|---|---:|
| `zomtypechoose10` | Health Up | 30 gp |
| `zomtypechoose11` | Armor Up | 30 gp |
| `zomtypechoose12` | Acid Throw | 30 gp |
| `zomtypechoose20` | Long Jump | 30 gp |
| `zomtypechoose21` | Silent Walk | 30 gp |
| `zomtypechoose22` | Ignore Armor | 30 gp |
| `zomtypechoose30` | Ammo Up | 30 gp |
| `zomtypechoose31` | Barnacles | 30 gp |
| `zomtypechoose32` | Zombie Commands | 30 gp |
| `zomtypechoose40` | Regeneration | 80 gp |
| `zomtypechoose41` | 30% bullet damage | 80 gp |
| `zomtypechoose42` | Shield | 80 gp |
| `zomtypechoose50` | Frenzy | 80 gp |
| `zomtypechoose51` | Stealth | 80 gp |
| `zomtypechoose52` | Critical Strike | 80 gp |
| `zomtypechoose60` | BabyCrab gun | 80 gp |
| `zomtypechoose61` | Mass Resurrection | 80 gp |
| `zomtypechoose62` | Move Command | 80 gp |

The command strings and server confirmation/already-owned messages were cross-referenced with the client menu's displayed costs. This gives a stable command-to-upgrade lookup for the port. The prices in the final column are client display values; individual server-side point checks and class prerequisites still need to be audited branch-by-branch before implementation.

The class setter and ability setter are separate code paths. The numeric suffix must not be treated as the stored class number or as a raw bitmask: the class commands use values 1-3, while ability commands use the two-digit tier/slot encoding above.


## 117. Internal ability indices are separate from command suffixes

The server purchase branches call the ability-query helper at RVA `0x72300` and the ability-grant helper at RVA `0x72410`. The immediate argument to both helpers is the internal ability index. Cross-referencing each numbered command branch gives:

| Command suffix | Internal ability index | Ability | Server-side point threshold |
|---:|---:|---|---:|
| 10 | 0 | Health Up | 30 |
| 11 | 1 | Armor Up | 30 |
| 12 | 2 | Acid Throw | 30 |
| 20 | 3 | Long Jump | 30 |
| 21 | 4 | Silent Walk | 30 |
| 22 | 5 | Ignore Armor | 30 |
| 30 | 6 | Ammo Up | 30 |
| 31 | 7 | Barnacles | 30 |
| 32 | 8 | Zombie Commands | 30 |
| 40 | 10 | Regeneration | 80 |
| 41 | 11 | 30% bullet damage | 80 |
| 42 | 12 | Shield | 80 |
| 50 | 13 | Frenzy | 80 |
| 51 | 14 | Stealth | 80 |
| 52 | 15 | Critical Strike | 80 |
| 60 | 16 | BabyCrab gun | 80 |
| 61 | 17 | Mass Resurrection | 80 |
| 62 | 18 | Move Command | 80 |

The point thresholds are not inferred only from the client strings: each server branch calls the player's point getter at RVA `0x725C0`, compares the result with the immediate threshold (30 or 80), subtracts that same amount through RVA `0x725B0`, checks ownership with `0x72300`, and grants the internal ability index through `0x72410`.

There is an intentional-looking gap in the internal index sequence: no command string `zomtypechoose39` was found, and the command `zomtypechoose40` grants index 10 rather than 9. Do not renumber the indices to make them contiguous. The command suffix, internal ability index, and player class value are three separate namespaces.

This pass establishes the purchase cost and internal ability index. It does not yet establish every class prerequisite or the complete runtime effect implementation for each ability.


## 118. Player-side class and ability storage layout recovered

The server helper routines expose the player custom-data layout directly:

- Class getter RVA `0x722D0` reads `player + 0x784`.
- Class setter RVA `0x72270` writes the requested value to `player + 0x784` after its weapon/item cleanup calls.
- Ability getter RVA `0x72300` reads one of the per-ability integer fields.
- Ability setter RVA `0x72410` writes value 1 to the selected per-ability field.
- Ability reset selector `0x63` (decimal 99) clears all supported ability fields.
- Point getter/setter are RVAs `0x725C0` and `0x725B0`, operating on `player + 0x80C`.

The per-ability storage map is:

| Internal ability index | Player offset |
|---:|---:|
| 0 | +0x788 |
| 1 | +0x78C |
| 2 | +0x790 |
| 3 | +0x794 |
| 4 | +0x798 |
| 5 | +0x79C |
| 6 | +0x7A0 |
| 7 | +0x7A4 |
| 8 | +0x7A8 |
| 9 | Not handled by getter/setter |
| 10 | +0x7AC |
| 11 | +0x7B0 |
| 12 | +0x7B4 |
| 13 | +0x7B8 |
| 14 | +0x7BC |
| 15 | +0x7C0 |
| 16 | +0x7C4 |
| 17 | +0x7C8 |
| 18 | +0x7CC |

The index-9 gap is confirmed by both getter and setter dispatch: after index 8, both jump directly to index 10. The setter's special selector 99 explicitly zeroes every listed field, including indices 10-18, but does not write the class field at +0x784 or point balance at +0x80C.

This establishes the exact persistent runtime state layout needed by a native port. It also distinguishes three values that must not be conflated: class ID at +0x784, ability ownership flags at +0x788..+0x7CC (with index 9 absent), and experience/points at +0x80C.


## 119. Save-table names map every upgrade to its owning zombie class

The player's save-table descriptors at file offset `0xE9160` provide the exact member names and offsets. Matching these names against the numbered purchase branches resolves the class ownership of every upgrade:

| Command | Ability index | Save-table member | Owning class | Displayed ability |
|---|---:|---|---|---|
| `zomtypechoose10` | 0 | `CrHealthUp` | Crasher | Health Upgrade |
| `zomtypechoose11` | 1 | `CrArmorUp` | Crasher | Armor Upgrade |
| `zomtypechoose12` | 2 | `CrAcidThrow` | Crasher | Acid Throw |
| `zomtypechoose20` | 3 | `RuLongJump` | Rusher | Long Jump |
| `zomtypechoose21` | 4 | `RuSilentWalk` | Rusher | Silent Walk |
| `zomtypechoose22` | 5 | `RuIgnoreArmor` | Rusher | Ignore Armor |
| `zomtypechoose30` | 6 | `BrAmmoUp` | Breeder | Ammo Upgrade |
| `zomtypechoose31` | 7 | `BrBarnacle` | Breeder | Barnacles |
| `zomtypechoose32` | 8 | `BrZomFollow` | Breeder | Zombie Orders |
| `zomtypechoose40` | 10 | `CrRegeneration` | Crasher | Regeneration |
| `zomtypechoose41` | 11 | `Cr30Percent` | Crasher | 30% bullet damage |
| `zomtypechoose42` | 12 | `CrRockets` | Crasher | Shield |
| `zomtypechoose50` | 13 | `RuFrenzy` | Rusher | Frenzy |
| `zomtypechoose51` | 14 | `RuStealth` | Rusher | Stealth |
| `zomtypechoose52` | 15 | `RuCriticalStrike` | Rusher | Critical Strike |
| `zomtypechoose60` | 16 | `BrBabyCrab` | Breeder | BabyCrabs |
| `zomtypechoose61` | 17 | `BrRessurect` | Breeder | Mass Ressurect |
| `zomtypechoose62` | 18 | `BrDummy` | Breeder | Move Command |

This resolves the internal index-9 gap: the descriptor array contains no member at that slot. The next saved field is `CrRegeneration` at offset `+0x7AC`, which the getter/setter intentionally exposes as ability index 10.

The save table also confirms these additional player fields:
- `zombieclass`: integer at `+0x784`.
- `Experience`: integer at `+0x80C`.
- `OldHealth`: integer at `+0x824`.
- `ThrowStrength`: field at `+0x828`.
- `flShieldTime`: float at `+0x830`.
- `bShieldOn`: integer/boolean at `+0x834`.

The `Cr`, `Ru`, and `Br` prefixes are consistent with Crasher, Rusher, and Breeder respectively. This is no longer inferred from the client menu order: the save-table field names and the purchase command's ability index independently agree.


## 120. Confirmed zombie class health values and Crasher regeneration

The player class-stat update routine at RVA `0x74510` reads the saved class ID at `+0x784` and writes `pev->max_health` at `pev + 0x1B0`. The resulting values are:

| Internal class ID | Class | Base max health | With class health upgrade |
|---:|---|---:|---:|
| 1 | Crasher | 40 | 45 |
| 2 | Rusher | 25 | Not applicable |
| 3 | Breeder | 30 | Not applicable |

For Crasher, the routine checks `CrHealthUp` at `+0x788`: it writes 45 when owned and 40 otherwise. It then clamps current `pev->health` at `pev + 0x160` down to the selected maximum. The Rusher and Breeder branches write 25 and 30 respectively. This confirms the menu's Health Upgrade is a +5 maximum-health upgrade for Crasher.

The same routine contains a regeneration path keyed by `CrRegeneration` at `+0x7AC`. When the regeneration timer at `+0x7D4` expires and current health is below max health, it adds exactly 1.0 health and schedules the next regeneration time 10.0 seconds later. This gives the actual server-side regeneration rate: +1 HP per 10 seconds, capped by the class maximum.

## 121. Shield toggle and bullet-resistance implementation leads

The Shield ability is stored as `CrRockets` at `+0x7B4`, with runtime state in `bShieldOn` at `+0x834` and a timer in `flShieldTime` at `+0x830`. The handler at RVA `0x72A20` requires the ability flag and the player's active-state field at `+0x7F8`, then checks the timer against global time. It sends user-message type `0x23` with subtype `0x14` when enabling the shield and subtype `0x16` when disabling it, includes the player's class ID, updates the shield state byte, and advances the timer. This is a toggle/state machine, not merely a static ownership flag.

The Crasher `Cr30Percent` ability is checked in the player damage routine at RVA `0x73CF1`. The routine initializes a damage scalar to `0.5`; when `Cr30Percent` at `+0x7B0` is owned and the incoming damage-type mask contains bit `0x2`, it changes that scalar to the exact float `0.15`. The client text advertises 30% bullet damage, but the observed intermediate scalar is 15%; the full damage/armor pipeline must be traced before deciding whether this is a real discrepancy or an intermediate multiplier. Do not hardcode 0.30 based only on the UI wording.


## 122. Mass Resurrection activation path and its bounded nearby-entity scan

The `BrRessurect` ability flag at player offset `+0x7C8` is consumed by the player update routine around RVA `0x74936`. The activation state uses:
- `+0x7EC`: activation/cooldown timestamp.
- `+0x7E8`: next-use timestamp.
- `+0x808`: pending activation latch.

When the ability is owned and the pending latch is set, the update routine waits until the `+0x7EC` timestamp is reached, clears `+0x808`, advances `+0x7E8`, and calls helper RVA `0x73400`.

Helper `0x73400` enumerates entities around the player's origin using the engine sphere/entity query at RVA `0xA0300`, with radius 512 units and a maximum result capacity of 25. For each returned entity it:
1. Calls virtual slot `+0xA4` and requires a nonzero result.
2. Calls virtual slot `+0x88` and requires a zero result.
3. Requires the entity field at `+0x2C0` to be nonzero.
4. Calls the entity's virtual slot `+0x00` and then clears its `+0x2C0` field.

This is the concrete server-side work reached by the Mass Resurrection ability. The nearby scan and eligibility gates are confirmed, but the semantic names of the two virtual predicates and the `+0x2C0` entity field have not yet been established. Do not replace the routine with a generic "revive all corpses" implementation until those entity classes and virtual methods are identified.


## 123. Mass Resurrection candidate callback invokes the entity Spawn virtual

The entity-side cross-reference for the `+0x2C0` marker reaches the ordinary Zombie implementation. The base Zombie Spawn routine at RVA `0xA96A0` initializes this marker to 1; another Zombie lifecycle path at RVA `0xA9F30` clears it.

In the Mass Resurrection scan at RVA `0x73400`, the call through vtable offset `+0x00` is the entity's first virtual method. The known Fast Zombie and ordinary Zombie vtables both place Spawn in this first slot. Thus the scan's operation is not a generic delete: for each candidate passing the virtual predicates and carrying a nonzero `+0x2C0` marker, it invokes that entity's Spawn implementation and then clears the marker.

This is consistent with the server's Mass Resurrection label: the ability re-runs the candidate entity's Spawn path within the nearby scan. The exact eligibility predicates at vtable offsets `+0xA4` and `+0x88` remain to be symbolically mapped, so the port must preserve those gates rather than broadening the effect to every entity in range.


## 124. Mass Resurrection eligibility predicates: dead ordinary Zombies, not Fast Zombies

The two virtual predicates used by the Mass Resurrection entity scan are now identified from the actual entity vtables:

- Vtable slot `+0x88` points to shared helper RVA `0x33F0`. It returns true when `pev->deadflag` at `pev + 0x170` is not 2. Because the Mass Resurrection scan requires this predicate to return zero, the candidate must have `deadflag == 2` (fully dead).
- Vtable slot `+0xA4` differs by class. The ordinary Zombie vtable points to RVA `0xA82B0`, which returns 1. The Fast Zombie vtable points to RVA `0x30D0`, which returns 0.

Combined with the nonzero `+0x2C0` marker and the subsequent Spawn virtual call, this means the recovered Mass Resurrection scan accepts ordinary Zombie entities that are fully dead and still carry the marker. The known Fast Zombie class is explicitly rejected by its `+0xA4` override.

The recovered behavior is therefore narrower than "resurrect every zombie NPC": it targets the ordinary Zombie class path and does not include Fast Zombies through the same predicate. Other infected-human classes must be checked individually before deciding whether they participate.


## 125. Rusher Long Jump runtime gate and cooldown

The Rusher Long Jump ability is stored as `RuLongJump` at player offset `+0x794` (internal ability index 3, command `zomtypechoose20`, 30 points). Its runtime check is in the player movement/ability routine at RVA `0x75EB0`.

The custom long-jump path requires all of the following:
- The player is on ground (the `FL_ONGROUND` bit is set).
- Water level is below 2 and the `FL_WATERJUMP` bit is not set.
- A ground entity is present.
- The jump-button state bit tested at player offset `+0x2F0` is set.
- Player horizontal/total velocity magnitude passes the 50-unit threshold.
- The standard long-jump equipment flag `m_fLongJump` at `+0x4B4` is set.
- The purchased Rusher ability `RuLongJump` at `+0x794` is set.

On the successful path the routine emits one of the two jump/scream sounds (`player/fz_scream1.wav` or `player/leap1.wav`) and writes the next-jump timestamp at `+0x7D0` to global time + 6.0 seconds. The ability is therefore not a simple unconditional jump-height multiplier: it is a gated movement action with a six-second cooldown and an additional standard long-jump equipment-state requirement.

The client menu price is 30 gp; the server purchase branch independently confirms the 30-point threshold and grants internal ability index 3. The runtime path does not itself grant `m_fLongJump`; that equipment flag is maintained by a separate player/item path and must be preserved as a distinct prerequisite in the port.


## 126. The BrZomFollow m_hTargetEnt setter belongs to ordinary Zombie Think, not Fast Zombie

The new setter at RVA `0x95AF0` is real, but its owner is now identified precisely:

- Ordinary Zombie Spawn at RVA `0xA96A0` installs think callback RVA `0x95C00` at `this + 0x1C`.
- Fast Zombie uses its own Think callback at RVA `0xA0B0`; its Spawn/callback chain does not install or call `0x95C00`.
- The only code reference that installs `0x95C00` is the ordinary Zombie Spawn path. The function pointer is not present in either the Fast Zombie or ordinary Zombie vtable as a virtual entry; it is assigned directly as the entity think callback.

The ordinary Zombie Think callback `0x95C00` checks player ability index 8 (`BrZomFollow`) and then calls:
1. `0x95B90` to validate the current target handle and state.
2. `0x94A00` to count/limit nearby zombies already assigned to the same target (the call passes a limit of 10).
3. `0x95AF0` with the player entity as its argument.

The setter `0x95AF0` clears/replaces the receiver's EHANDLE at `this + 0x114` through helper `0x18800`, then updates the monster's movement/schedule state. This is the concrete source of `m_hTargetEnt` for ordinary Zombies following a player through the Breeder's Zombie Orders ability.

This does **not** close the Fast Zombie assignment question. Fast Zombie's own Think callback is `0xA0B0`, not `0x95C00`, and no direct call from its known Think path to `0x95AF0` has been found. Keep the distinction: the shared field has a confirmed ordinary-Zombie producer, while the Fast Zombie JumpLand consumer's producer remains unresolved.


## 112. Correction: the BrZomFollow +0x114 setter belongs to the ordinary Zombie, not Fast Zombie

The tentative lead reported outside this document as a possible Fast Zombie setter has now been checked against the original disassembly and is **not** a Fast Zombie call path.

- RVA `0x000A96A0` is the ordinary `monster_zombie` Spawn routine (the ordinary Zombie class vtable is the one previously mapped at VA `0x100D0C20`).
- That Spawn routine installs RVA `0x00095C00` as the entity's think callback at `pev->think` (object `+0x24`).
- RVA `0x00095C00` checks player ability ID 8 through helper `0x00072300` (the BrZomFollow ability), validates the supplied player/state arguments, and calls RVA `0x00095AF0`.
- RVA `0x00095AF0` copies its supplied EHANDLE argument into `this + 0x114` using helper `0x00018800`, then mirrors the handle words into `this + 0x330/+0x334`. It also updates movement/schedule state.
- A complete direct-call search of the disassembly finds only one call to `0x00095AF0`: the call from `0x00095C00` at VA `0x10095C4C`.

Therefore this is a real `m_hTargetEnt` producer for the ordinary Zombie's BrZomFollow behavior, but it is not evidence for the Fast Zombie producer. The callback is explicitly installed by ordinary Zombie Spawn, and Fast Zombie uses its own Think callback at RVA `0x0000A0B0`. The earlier tentative attribution to a Fast-Zombie-reachable inherited method is withdrawn.

This is still useful comparative evidence: it demonstrates one concrete way the shared base `m_hTargetEnt` field is populated—by a player ability callback passing an entity handle to a movement-target setup helper. It does not establish that Fast Zombie supports BrZomFollow or that its own handle is populated through this route. The Fast Zombie producer remains unresolved.


## 113. BrZomFollow setup is an ordinary-Zombie-only think callback, not a shared inherited update

The callback identity is confirmed by the ordinary Zombie Spawn body itself: at VA `0x100A979E`, Spawn writes the absolute address `0x10095C00` directly into `pev->think` (`this + 0x24`). It also sets `pev->nextthink` and initializes ordinary-Zombie-specific state in the same Spawn routine. There is no virtual dispatch involved in installing this callback.

The only direct call to the handle setter `0x95AF0` is inside that callback. The setter therefore cannot run for Fast Zombie merely because the latter shares the inherited `m_hTargetEnt` field or the same base-class layout. Fast Zombie's Think callback is a different routine and does not call `0x95C00` or `0x95AF0`.

For porting purposes, the recovered BrZomFollow behavior should remain attached to ordinary Zombie only unless further evidence shows that Fast Zombie explicitly opts into the same ability. Do not wire this callback into Fast Zombie as a shortcut for initializing `m_hTargetEnt`.


## 114. Other +0x114 writer candidates remain tied to non-Fast-Zombie callback paths

A broader scan of instructions that pass an address based on `+0x114` to EHANDLE helper `0x18800` found additional code outside the Fast Zombie vtable:

- RVA `0x8AB90` searches for an entity using the name string at VA `0x100D9720`, clears/replaces the receiver's `+0x114` handle, and stores the resulting entity handle when valid. Its only direct caller is RVA `0x8B220`.
- RVA `0x8B220` is installed as an entity think callback by code at RVAs `0x8AA60` and `0x8AB31`. It calls `0x8AB90` and then updates timing/state. The owning classname has not yet been established, so this path is recorded as an unresolved non-vtable callback candidate, not attributed to Fast Zombie.
- RVA `0x8AD70` resolves an existing `+0x114` handle and copies relationship/state data between the two entities; the inspected body is a consumer/relationship operation, not the confirmed Fast Zombie setter.
- RVA `0x8B9C0` clears `+0x114` on an associated entity while restoring movement/entvars state. Its callers include RVAs `0x2845A`, `0x8694E`, `0x8B451`, and `0x8B66E`; this is a reset/cleanup path, not evidence of initial Fast Zombie target acquisition.

None of these routines appears as a method entry in the Fast Zombie vtable at VA `0x100C078C`. Their presence in the same DLL and use of the same inherited offset are insufficient to attribute them to Fast Zombie. The remaining search must establish a concrete call edge from a Fast Zombie method or a base method actually invoked on its instance.


## 127. Fast Zombie inherited StartTask path does not populate m_hTargetEnt

The Fast Zombie vtable confirms the relevant task dispatch chain:
- StartTask slot `+0x16C` -> Fast Zombie override RVA `0x32730`; its non-special-task path delegates to base StartTask RVA `0x853F0`.
- RunTask slot `+0x170` -> Fast Zombie override RVA `0x32770`; its non-special-task path delegates to base RunTask RVA `0x84D50`.
- GetScheduleOfType slot `+0x174` -> Fast Zombie override RVA `0x32990`.

A possible false lead was task ID `0x26`: base StartTask's dispatch table sends it to RVA `0x85BBC`, but that branch only writes constant `0x1E` to `this + 0x184` and returns. It does not touch `m_hTargetEnt`.

This task is present in base schedule type 22. Its task array at VA `0x100DD000` is:
`(0x56, 0), (0x1F, 0), (0x26, 0)`.
Fast Zombie can fall back to base GetSchedule in monster states 1 and 3; base GetSchedule can request schedule type 22 (virtual GetScheduleOfType argument `0x16`) when condition bit `0x800` is set. Fast Zombie's GetScheduleOfType maps this unimplemented schedule type to the base implementation. Even on this reachable inherited schedule path, task `0x26` does not assign the target handle.

The separate task dispatcher at RVA `0x10680` does contain a branch that resolves/replaces an object at offset `+0x114`, but it is not the Fast Zombie StartTask or RunTask implementation: Fast Zombie's vtable slots above point to `0x32730` and `0x32770`, and those explicitly delegate to `0x853F0`/`0x84D50`. Do not attribute the `0x10680` path to Fast Zombie without a real call edge.

This narrows the unresolved question further: neither Fast Zombie's own task overrides, nor the base StartTask branch for task `0x26`, supplies the handle consumed by JumpLand task `0x49`.


## 128. Fast Zombie's jump animation event and leap solvers do not initialize m_hTargetEnt

The remaining Fast-Zombie-specific jump path has been checked as a separate producer candidate:

- `HandleAnimEvent` at RVA `0x31D30` handles events 1/2 as melee attacks and event 3 as the leap launch. Event 3 copies the precomputed vector from `this + 0x2D4` to `pev->velocity`, sets toss movement, clears on-ground, and advances `m_flNextJump`. It never reads or writes `this + 0x114`.
- Leap solver RVAs `0x32170` and `0x32380` resolve `m_hEnemy` at `this + 0x100`, calculate a candidate point/trajectory, and store the accepted velocity in `m_vecJumpVelocity` at `this + 0x2D4`. Neither solver accesses `m_hTargetEnt` at `+0x114`.
- Fast Zombie StartTask/RunTask overrides (`0x32730`/`0x32770`) likewise contain no target-handle assignment. Their custom task paths use the launch vector / facing vector, while inherited task handling remains delegated to `0x853F0`/`0x84D50`.

This rules out the obvious jump-launch producer candidates: the target handle is not copied from the enemy during trajectory calculation or at the animation event. The enemy handle and jump vector are separate data paths, and the JumpLand task's `m_hTargetEnt` dependency remains unexplained.


## 129. Fast Zombie allocation and Spawn do not seed m_hTargetEnt

The Fast Zombie private-data factory/constructor path at RVA `0x31C5F` allocates the `0x2FC`-byte object, installs the Fast Zombie vtable at VA `0x100C078C`, and stores the `entvars` pointer at object `+0x4`. It does not initialize the `m_hTargetEnt` member at `+0x114`.

Fast Zombie Spawn at RVA `0x31FF0` was rechecked through its complete body. It calls Precache, configures the hull and movement/health state, initializes several custom fields, and finally invokes virtual slot `+0x124` (the inherited lifecycle/state routine at RVA `0x59C80`). That routine clears `m_hEnemy` at `+0x100`, resets monster state, and schedules its own think callback; it does not set `m_hTargetEnt`.

Thus neither object construction, Fast Zombie Spawn, nor the lifecycle routine called at the end of Spawn initializes `m_hTargetEnt`. This is not a JumpLand blocker: task `0x49` uses `m_hEnemy`. The only remaining null-handle concern is the generic task-`0x07` path, which remains deferred for post-port runtime validation.


## 130. Corrected interpretation of the Fast Zombie schedule-type lookup table

The byte table at VA `0x10032A58` contains switch-case indices, and the branch table at VA `0x10032A34` determines their actual meaning. The branch-table order is not the same as the case-code order in the disassembly. Correct mapping:

- Case 0: `FZombieHide` only when `m_MonsterState == 2`; otherwise base fallback.
- Case 1: `FZombieHunt`.
- Case 2: `FZombieTakeCoverFromEnemy` or `FZombieTakeCoverFromEnemy2`, selected by the health comparison at RVA `0x329B0`.
- Case 3: `FZombieTakeCoverFromBestSound`.
- Case 4: `FZombieJumpAttack`.
- Case 5: `FZombieFail` only when `m_MonsterState == 2`; otherwise base fallback.
- Case 6: `FZombieExposed`.
- Case 7: `FZombieJumpLand`.
- Case 8: base `GetScheduleOfType`.

The lookup maps schedule type values as follows (table index is input type minus 8):
- Type 8 -> conditional Hide.
- Types 9-11 -> base.
- Type 12 -> Hunt.
- Types 13-17 -> base.
- Type 18 -> dynamic TakeCoverFromEnemy/Enemy2.
- Type 19 -> TakeCoverFromBestSound.
- Types 20-22 -> base.
- Type 23 -> JumpAttack.
- Types 24-40 -> base.
- Type 41 -> conditional Fail.
- Types 42-44 -> base.
- Type 45 -> Exposed.
- Types 46-47 -> JumpAttack.
- Type 48 -> JumpLand.

This agrees with the independently recovered runtime call sites: StartTask task `0x25` requests type `0x2E` and receives JumpAttack; GetSchedule requests `0x30` for JumpLand, `0x2E` while airborne, `0x13` for TakeCoverFromBestSound, and `0x16` for the base schedule-type path.


## 131. Critical correction: the deferred null-handle concern is not in Fast Zombie JumpLand

The task jump table has been checked again against the actual task ID in the schedule record:

- Fast Zombie's `FZombieJumpLand` task ID `0x49` dispatches to RVA `0x856DC`. That branch validates and resolves `this + 0x100` (`m_hEnemy`), not `this + 0x114`.
- The unguarded `m_hTargetEnt` dereference previously attributed to JumpLand is at RVA `0x85A14`, which is task ID `0x07` (`TASK_MOVE_TO_TARGET_RANGE` in the portable SDK task numbering), not task ID `0x49`.
- None of the ten recovered Fast Zombie custom schedules contains task ID `0x07`.

Therefore the earlier JumpLand-specific null-handle diagnosis was a task-table indexing error and is withdrawn. The user-requested post-port check remains recorded, but its correct scope is whether Fast Zombie can enter the generic task-0x07 path with an invalid `m_hTargetEnt`. Do not spend current implementation time fixing or synthesizing that handle. Complete the Fast Zombie port first, then run the targeted test only if the runtime can reach task 0x07.


## 132. Native Fast Zombie port: compileable implementation pass

The native server implementation is in `native/server/fast_zombie.cpp` and is registered in the Android server CMake target.

The port currently includes:
- original model and claw/launch sound precache set;
- Spawn configuration, including the original `MOVETYPE_STEP` value;
- custom schedule/type selection and sound-aware schedule selection;
- custom yaw-add/yaw-subtract task remapping, with stock SDK handlers used for schedule, fail-schedule, memory and movement tasks;
- stock node-cover, far-node-cover, lateral-cover and best-sound schedule task routing;
- jump trajectory checks, leap animation task, melee damage, punch-angle and lateral knockback;
- skill-3 render fade and the original `debris/beamstart1.wav` visibility-transition sound.

The original task IDs are explicitly remapped to local IDs above `LAST_COMMON_TASK`; do not assume the portable SDK task enum matches the original DLL after the common task range.

Android ARM64 native compilation passed for commit `851d32d5e8bc8f9602553624757c7fb91614b6ce` through `:app:externalNativeBuildDebug`. This revision includes the corrected task/state dispatch, spawn initialization, leap animation and slash knockback. The check compiles native client/server targets only; it does not package an APK, verify runtime loading, or establish gameplay parity.

The generic task `0x07` invalid-`m_hTargetEnt` issue remains deferred as requested. No speculative target assignment has been added.

## 133. Original task-ID compatibility map for the native port

The original DLL's shared task numbering diverges from the portable SDK after task `0x56`. This was verified against the original `CBaseMonster::StartTask` jump table at RVA `0x853F0` and the `CBaseMonster::RunTask` dispatch table at RVA `0x84D50`.

Original IDs:
- `0x56`: turn right (same semantic task as portable SDK).
- `0x57`: custom yaw-add task; adds `flData` to current yaw, normalizes it, and selects a turn activity.
- `0x58`: custom yaw-subtract task; subtracts `flData` from current yaw, normalizes it, and selects a turn activity.
- `0x59`: remember condition/memory bits.
- `0x5A`: forget condition/memory bits.
- `0x5B`: wait for movement completion.
- `0x5E`: Fast Zombie-specific jump task, handled by the Fast Zombie StartTask/RunTask overrides.

The portable SDK uses `0x57` for TASK_REMEMBER, `0x58` for TASK_FORGET, and `0x59` for TASK_WAIT_FOR_MOVEMENT. Therefore the native port must translate the original `0x57`/`0x58` yaw tasks into private local task IDs, while mapping original `0x59`, `0x5A`, and `0x5B` to the portable SDK's remember, forget, and wait-for-movement constants respectively. Treating original `0x5B` as a custom capability task, or original `0x59` as wait-for-movement, is incorrect.

Fast Zombie StartTask RVA `0x32730` specially intercepts original task `0x25` and `0x5E`; its other tasks delegate to base StartTask. Fast Zombie RunTask RVA `0x32770` specially intercepts `0x26` and `0x5E`; other tasks delegate to base RunTask. The native implementation now preserves this division and translates only the incompatible task IDs.

The same binary pass confirms Spawn sets `pev->movetype = MOVETYPE_STEP` (entvars movetype value 4) and `pev->solid = SOLID_SLIDEBOX` (value 3). The stealth fade target is 20 only on skill 3, with a valid living enemy, while the Fast Zombie is grounded and not in ACT_RUN; otherwise the target is 255. The render amount approaches the target in 10-point steps.


## 134. Fast Zombie melee animation events: left/right share hit-vs-miss audio selection

The original `HandleAnimEvent` at RVA `0x31D30` dispatches animation events 1 and 2 as left and right slashes. Both events perform the same 70-unit hull attack; audio selection depends on whether the trace attack returned a hit entity, not on which hand swung:
- Hit: random one of `zombie/claw_strike1.wav`, `claw_strike2.wav`, `claw_strike3.wav`.
- Miss: random one of `zombie/claw_miss1.wav`, `claw_miss2.wav`.

When the hit entity has `FL_MONSTER` or `FL_CLIENT`, the left slash applies a -18 degree roll punch and -100 right-vector impulse; the right slash applies +18 degrees and +100 right-vector impulse. Both apply a +5 degree pitch punch. The native implementation was corrected to choose the sound from the actual hit result and to preserve the opposite left/right roll signs.


## 135. Leap animation event 3 does not emit the cloak sound

Fast Zombie animation event 3 at RVA `0x31D58` only switches to toss movement, clears `FL_ONGROUND`, copies `m_vecJumpVelocity` into velocity, and sets the next-jump cooldown to current time plus three seconds. It does not emit a sound. The `debris/beamstart1.wav` sample is used by the render-amount/visibility transition path in PrescheduleThink, not by the leap event. The native jump-event sound call was removed; the transition sound remains in PrescheduleThink.


## 136. Fast Zombie GetSchedule state switch: ALERT is the special jump state

The original GetSchedule switch at RVA `0x32870` compares `m_MonsterState` against 1, 2 and 3. With the HLSDK state enum (`IDLE=1`, `ALERT=2`, `COMBAT=3`), states 1 and 3 share the sound-selection path, while state 2 enters the special jump/combat path:
- IDLE and COMBAT: if hearing sound, `m_iType & 0x20` requests schedule type `0x13`; `m_iType & 0x01` requests type `0x09`; otherwise delegate to base GetSchedule.
- ALERT: enemy-dead condition delegates to base; toss movement chooses JumpAttack while airborne and JumpLand after landing; a best-sound condition requests type `0x13`; light/heavy damage increments frustration; CAN_RANGE_ATTACK2 requests base schedule type `0x16`; otherwise delegate to base.

The conditional schedule cases in GetScheduleOfType are also state 2, therefore they are conditional on `MONSTERSTATE_ALERT`, not `MONSTERSTATE_COMBAT`: type `0x08` selects FZombieHide and type `0x29` selects FZombieFail only in ALERT. The native dispatch was corrected to use these exact state cases.
