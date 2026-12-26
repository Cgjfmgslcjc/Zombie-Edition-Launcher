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
(`SOLID_SLIDEBOX`), movement type to 4 (`MOVETYPE_STEP`), clear effects and
sequence, set blood color to `BLOOD_COLOR_RED`
(247), and set `deadflag=1`. They also set the model-specific initial hull
and bodygroups, then write the class-specific skin/body values, play
`zombify_begin`, and schedule the corresponding Mutate callback. All four variants set health to 8 and copy it into max-health.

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
5. Set the class activity field at `this + 0x18c` to 8 (`ACT_LEAP`).
6. Schedule the class-specific Create callback 30 seconds later.

The original DLL's `CBaseMonster` layout is 0x2c bytes larger than the
portable SDK layout at these members. The offset correspondence maps
`this + 0x18c` to `m_Activity`; the Spawn value 0 maps to `ACT_RESET`, and
the Mutate value 8 maps to `ACT_LEAP`. The separate Spawn write at
`this + 0x290` has value `0xf7`, matching `BLOOD_COLOR_RED` (247); the port
sets `m_bloodColor` by name.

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
object at offset `+0x18`. The portable `CBaseEntity` layout places
`m_pfnUse` at this offset (after `pev`, `m_pGoalEnt`, `m_pLink`, and
`m_pfnThink`/`m_pfnTouch`), so this is a member-function-pointer write rather
than an entvars field. The raw value 6 appears to be an encoded member-function
pointer, but its target/encoding is not yet resolved and it is not reproduced.

## 4. Android port implementation

The original entity registration stubs allocate approximately `0x2c8` bytes
for the Barney and Scientist variants and `0x2c8` bytes for both Grunt variants.
Those sizes are substantially smaller than the stock `CBarney`, `CScientist`,
and `CHGrunt` classes. The port therefore registers all four as custom
`CBaseMonster`-based entities rather than incorrectly inheriting the stock NPC
classes.

The shared template applies the recovered model, source hull, `SOLID_SLIDEBOX`, skin/body,
health, red blood color, and spawn-time conversion callbacks. Models and
initial hulls are:

| Entity | Model | Initial max Z |
|---|---|---:|
| Barney | `models/barney.mdl` (also precaches `models/barney_helmet.mdl`) | 72 |
| Grunt 1 | `models/hgrunt.mdl` | 72 |
| Grunt 2 | `models/hgrunt.mdl` | 36 |
| Scientist | `models/scientist.mdl` | 72 |

The Mutate stage changes all four to the recovered 36-unit max-Z hull. The
Create path uses `CBaseEntity::Create`, then applies the recovered
body/sequence/effects values after DispatchSpawn, and removes the source NPC.

The Grunt1 and Scientist Spawn helper calls are now mapped: they reset the three monster-state fields, initialize all four bone controllers, and clear the `m_hEnemy` handle. Grunt2 does not call these helpers. Barney precaches `models/barney_helmet.mdl` but the inspected Spawn routine does not create a separate helmet entity. The unresolved object-member writes described above remain outstanding.
This is a first custom server subsystem, not a claim of complete Zombie
Edition behavior. It requires an in-engine regression pass for all four
variants.


## 5. Source NPC classification

The custom class vtables share the same portable `CBaseMonster` methods except for their Spawn and Classify slots. The Classify slot returns:

| Entity | Original return | SDK meaning |
|---|---:|---|
| Barney | 3 | `CLASS_HUMAN_PASSIVE` |
| Grunt 1 | 3 | `CLASS_HUMAN_PASSIVE` |
| Grunt 2 | 3 | `CLASS_HUMAN_PASSIVE` |
| Scientist | 0 | `CLASS_NONE` |

The Android wrappers preserve these per-variant classification results in `CZombieHumanConversion::Classify`; this affects how other monsters classify and select the source NPC while it is in its conversion state.

## 6. Confirmed Spawn helper differences

Further direct disassembly of the four Spawn routines confirms the following differences:

- Barney sets bodygroups `(1,1)` and `(2,2)`. The earlier Android port omitted the second group; it is now included.
- Grunt1 resets `m_LastHitGroup`, `m_MonsterState`, and `m_IdealMonsterState`, initializes all four bone controllers to zero, and clears `m_hEnemy`.
- Grunt2 does not call those Grunt1/Scientist helper routines. The earlier Android port incorrectly applied the state reset to Grunt2; that call has been removed.
- Scientist performs the same three state resets, bone-controller initialization, and enemy-handle clearing as Grunt1.
- All four source entities explicitly initialize health to 8 and copy it into max-health. Barney does not use `gSkillData.barneyHealth`.

The remaining Barney-specific helmet helper is still unresolved. The Grunt/Scientist initialization described above is now represented by `InitBoneControllers()` and `m_hEnemy = NULL` in the Android implementation.
