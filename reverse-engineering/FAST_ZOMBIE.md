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
| `m_Activity` | `ACT_RESET` |
| `m_afCapability` | raw value `0x2340` |

The Spawn routine also clears its sequence and invokes a virtual initialization
method after writing the entity and monster fields. The virtual slot has not
yet been mapped with enough certainty to name it in the port.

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
- `m_vecJumpVelocity`
- `m_flNextJump`
- `m_flDiviation` (spelling as stored in the binary)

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
| `StartTask` | `0x00031D30` | Handles the fast-zombie's task transitions and jump launch. |
| `HandleAnimEvent` | `0x00032730` | Recognizes animation-event IDs `0x25` and `0x5e`; updates monster activity/state for the first and handles the custom event separately. |
| `RunTask` | `0x00032770` | Recognizes task IDs `0x26` and `0x5e`; the custom path consumes `m_vecJumpVelocity` and applies leap-related movement. |

`StartTask`'s task-ID-3 branch sets `MOVETYPE_FLY`, clears `FL_ONGROUND`,
copies the calculated launch vector at `this + 0x2d4` into `pev->velocity`, and
sets the next-jump time. Its other two special task branches still need their
full state transitions mapped. The `RunTask` and `HandleAnimEvent` handlers
fall back to their corresponding base methods for unrecognized values. The
custom task ID `0x5e` appears in the `FZombieJumpAttack` schedule; its symbolic
name is not present in the recovered string table.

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
- Only on skill level 3 does it consider fading. It requires a valid enemy handle, the fast zombie's own `deadflag` to be alive, the class state field at `this + 0x180` not to equal 4, and the enemy's `FL_ONGROUND` bit to be set.
- When those conditions hold, the target render amount becomes 20.
- The current `pev->renderamt` moves toward the target in steps of 50 per preschedule update. When fading down from exactly 255, it plays `debris/beamstart1.wav` once at the transition.
- It sets `pev->rendermode` to 2 (`kRenderTransTexture`) while performing this alpha behavior.

This is a real custom behavior in the original class, not a stock-zombie property. The class-state field at `this + 0x180` still needs an exact portable member mapping before the behavior is copied into C++.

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
| `m_vecJumpVelocity` | `this + 0x25c` (consumed by the jump animation event handler) |
| `m_flNextJump` | `this + 0x2d0` (checked by both range-attack routines) |
| `m_iTargetRanderamt` | `this + 0x2f4` (target alpha written by `PrescheduleThink`) |
| `m_iFrustration` | `this + 0x2f8` (incremented by custom schedule logic) |

The range-check routines also write a separate vector at `this + 0x2d4`;
its exact member identity is not yet established, so it is deliberately not
aliased to `m_vecJumpVelocity` in the port notes.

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
| 1 | `"Slash left!\\n"` | Emits the sentence, obtains a target through the shared helper path, and writes the target's entity-variable fields at offsets `+0x70` and `+0x68` to `-18.0` and `5.0` respectively before continuing through the common attack-task completion path. |
| 2 | `"Slash right!\\n"` | Emits the sentence, uses the same target/helper path, and writes those fields to `18.0` and `5.0` respectively before the common completion path. |
| 3 | no slash sentence | Calls the position helper with the entity origin plus `0x50`, sets `MOVETYPE_FLY`, clears `FL_ONGROUND`, copies the precomputed vector at `this + 0x2d4` to `pev->velocity`, and sets `m_flNextJump` to engine time plus the recovered constant. |

The strings are confirmed in the original data section at
`0x100de66c` and `0x100de67c`. Task 1 is the left slash and task 2 is the
right slash, based on the actual sentence references and signed values written
by each branch. The two destination entity-variable offsets have not yet been
mapped to named `entvars_t` members, so the port must not assign semantic
names to them solely from these writes.

Both slash branches test the helper's returned entity and inspect flag bits
`0x28` in its `entvars` flags before applying the side-specific values. If
the helper returns no entity, or the flag test fails, execution follows the
shared fallback/completion path rather than applying the side-specific writes.
This confirms that tasks 1 and 2 are not simple animation-only tasks: they
perform a target-dependent left/right attack setup.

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


## 12. Schedule task IDs matched against the portable HLSDK enum

The task IDs stored in the original schedule tables were compared with the
shared task enum in `FWGS/hlsdk-portable/dlls/schedule.h`. The common entries
line up numerically, including `TASK_WAIT_FOR_MOVEMENT = 0x59` and
`LAST_COMMON_TASK = 0x5a`. This provides a reliable mapping for the shared
tasks, while values at and above `0x5a` must be treated as the fast-zombie
class's extension range rather than assigned stock meanings.

| Raw ID | Shared enum mapping |
|---:|---|
| `0x01` | `TASK_WAIT` |
| `0x02` | `TASK_WAIT_FACE_ENEMY` |
| `0x08` | `TASK_GET_PATH_TO_ENEMY` |
| `0x13` | `TASK_WALK_PATH` |
| `0x1f` | `TASK_FACE_HINTNODE` |
| `0x24` | `TASK_MELEE_ATTACK1` |
| `0x26` | `TASK_RELOAD` |
| `0x3b` | `TASK_SET_FAIL_SCHEDULE` |
| `0x3c` | `TASK_CLEAR_FAIL_SCHEDULE` |
| `0x3d` | `TASK_PLAY_SEQUENCE` |
| `0x3f` | `TASK_PLAY_SEQUENCE_FACE_TARGET` |
| `0x46` | `TASK_FIND_LATERAL_COVER_FROM_ENEMY` |
| `0x47` | `TASK_FIND_NODE_COVER_FROM_ENEMY` |
| `0x49` | `TASK_FIND_FAR_NODE_COVER_FROM_ENEMY` |
| `0x56` | `TASK_TURN_RIGHT` |
| `0x57` | `TASK_REMEMBER` |
| `0x59` | `TASK_WAIT_FOR_MOVEMENT` |

The original schedule tables also use `0x5a`, `0x5b`, and `0x5e`.
These are not shared tasks: `0x5a` is the shared enum boundary
(`LAST_COMMON_TASK`), and `0x5b` and `0x5e` are beyond it. Their
class-specific symbolic names and handlers still need to be recovered from
the fast-zombie task dispatch. In particular, the custom `0x5e` task is
handled by the fast-zombie `RunTask` override and appears in
`FZombieJumpAttack`; it must not be substituted with a stock task.
