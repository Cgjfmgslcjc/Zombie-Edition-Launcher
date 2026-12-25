# Recovered server behavior: human-to-zombie conversion

This note records the function family recovered directly from the supplied
Zombie Edition 1.01 `hl.dll`. The addresses below are RVAs in the original
PE32 image. This is an assembly-derived behavioral specification, not original
source code.

## 1. Source NPCs begin conversion during Spawn

The four custom entities do not wait for a death event. Their custom Spawn
routines initialize the human NPC and immediately enter the first zombifying
state, then schedule their Mutate callback.

| Entity classname | Spawn RVA | First-stage delay | Source `pev->skin` | Source `pev->body` |
|---|---:|---:|---:|---:|
| `monster_zombie_barney` | `0x0000E890` | 5 seconds | 1 | inherited/default |
| `monster_zombie_grunt1` | `0x00049DA0` | 1 second | 2 | inherited/default |
| `monster_zombie_grunt2` | `0x0004A040` | 1 second | 2 | inherited/default |
| `monster_zombie_scientist` | `0x0008A470` | 3 seconds | 2 | 4 |

The Spawn routines set the source entity's solid type to 3
(`SOLID_BBOX`), movement type to 4 (`MOVETYPE_STEP`), clear effects and
sequence, set health and max health to 8, set blood color to `BLOOD_COLOR_RED`
(247), and set `deadflag=1`. They then write the class-specific skin/body
values, play `zombify_begin`, and schedule the corresponding Mutate callback.

**Correction to the earlier notes:** Barney's first-stage delay is 5 seconds,
not 15. The Scientist source has `skin=2` and `body=4`; the value 4 is not
its skin marker. These values are read from the original Spawn instructions
(`entvars_t` offsets `0x110` and `0x114` respectively).

## 2. Mutate callbacks

| Entity | Mutate RVA | Create callback RVA |
|---|---:|---:|
| Barney | `0x0000E9D0` | `0x0000EA70` |
| Grunt 1 | `0x00049EF0` | `0x00049F90` |
| Grunt 2 | `0x0004A140` | `0x0004A1E0` |
| Scientist | `0x0008A5C0` | `0x0008A660` |

All four Mutate methods perform the same transition:

1. Set source bounds to mins `(-16, -16, 0)`, maxs `(16, 16, 36)`.
2. Play the `zombify_continues` sentence.
3. Set `pev->deadflag = 2` (`DEAD_DEAD`).
4. Set `pev->movetype = 0` (`MOVETYPE_NONE`).
5. Write the class-member field at `this + 0x18c` to 8.
6. Schedule the class-specific Create callback 30 seconds later.

The field at `this + 0x18c` is still unresolved. The port deliberately does
not write an unexplained magic value into a guessed SDK member. The separate
Spawn write at `this + 0x290` is mapped to `CBaseMonster::m_bloodColor`:
its value `0xf7` matches the SDK's `BLOOD_COLOR_RED` constant (247), and the
port sets the named field.

## 3. Create callbacks

All four Create methods call the same entity-creation helper with classname
`monster_zombie`, the source origin, source angles, and the source's containing
edict. The call signature matches the portable SDK's
`CBaseEntity::Create(name, origin, angles, owner)` helper. That helper
dispatches Spawn before returning the new entity pointer.

After the helper returns, the original code sets the zombie body and sequence:

| Follow-up | New zombie `pev->body` | FGD body |
|---|---:|---|
| `CreateZombie` (Scientist) | 0 | Scientist |
| `CreateBZombie` | 1 | Barney |
| `CreateG1Zombie` | 2 | Human Grunt |
| `CreateG2Zombie` | 3 | Human Grunt with grenades |

All four set `pev->sequence = 19`, then call the removal helper on the source
NPC. The removal helper calls `UpdateOnRemove`, sets `FL_KILLME`, and clears
its next-think time. The Scientist branch additionally performs
`pev->effects |= 0x20` and sets `pev->framerate = 0.0f`.

The Barney and Scientist Create routines also write 6 to the returned entity
object at offset `+0x18`. That object-member write has not yet been mapped
with enough certainty and is not currently reproduced.

## 4. Android port implementation

The ARM64 server port uses a shared template that derives from the portable
NPC base class and overrides Spawn, Mutate, and Create:

- Barney wrapper derives from portable `CBarney`.
- Grunt wrappers derive from `CHGrunt`; because the SDK declares that class
  privately inside `hgrunt.cpp`, CMake injects the two thin derived wrappers
  immediately after its class declaration.
- Scientist wrapper derives from portable `CScientist`.

The wrappers use spawn-time conversion, not Killed hooks. They retain the
portable base NPC Spawn setup, then apply the recovered Zombie Edition state
and timing. The Create path uses `CBaseEntity::Create`, then applies the
recovered body/sequence/effects values after DispatchSpawn, matching the
observed call order.

This is the first custom server subsystem wired to the recovered Zombie
Edition classnames. It still requires an in-engine regression pass for all
four variants. A successful compile alone does not verify runtime behavior.
