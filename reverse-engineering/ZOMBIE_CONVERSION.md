# Recovered server behavior: human-to-zombie conversion

This note records the first function family recovered from the supplied `hl.dll`. It is an assembly-derived behavioral specification, not original source code.

## `CZombie*::Mutate`

The four methods `CZombieBarney::Mutate`, `CZombieGrunt1::Mutate`, `CZombieGrunt2::Mutate`, and `CZombieScientist::Mutate` share the same main transition:

1. Set the source entity bounds to mins `(-16, -16, 0)`, maxs `(16, 16, 36)`.
2. Set `pev->deadflag = 2` (`DEAD_DEAD` in the HLSDK constants).
3. Set `pev->movetype = 0` (`MOVETYPE_NONE`).
4. Store a class-specific follow-up callback (`CreateBZombie`, `CreateG1Zombie`, `CreateG2Zombie`, or `CreateZombie`).
5. Set `pev->nextthink = gpGlobals->time + 30.0f`.

One additional class-member field at object offset `0x18c` is assigned `8`; its semantic name has not yet been resolved and should not be copied into the port as an unexplained magic number.

## `CZombie*::Create*`

Each follow-up routine uses the named entity `monster_zombie`, passing the source entity's origin, angles, and containing edict to the entity-creation helper. It then sets the new zombie's model body and animation sequence before calling a shared spawn helper.

| Follow-up | `pev->body` | FGD body |
|---|---:|---|
| `CreateZombie` | 0 | Scientist |
| `CreateBZombie` | 1 | Barney |
| `CreateG1Zombie` | 2 | Human Grunt |
| `CreateG2Zombie` | 3 | Human Grunt with grenades |

All four set `pev->sequence = 19`. The Scientist branch additionally performs `pev->effects |= 0x20` and `pev->framerate = 0.0f`.

These values were verified against the 32-bit `entvars_t` layout from `FWGS/hlsdk-portable/engine/progdefs.h`:

- `0x108`: `movetype`
- `0x114`: `body`
- `0x118`: `effects`
- `0x128`: `sequence`
- `0x138`: `framerate`
- `0x170`: `deadflag`

The included `devkit/zombie.fgd` independently lists the same body selector values. This cross-reference removes ambiguity from the raw offsets.

## Port implementation contract

The Android server implementation should preserve the observable sequence:

- source infected human enters the dead/immobile conversion state;
- a 30-second delay elapses;
- a new `monster_zombie` is created at the source location;
- body and sequence are selected exactly as above;
- the original source-to-zombie relationship is retained.

The common entity-creation helper and the unexplained object field at `this + 0x18c` still need call-graph analysis before this behavior is considered fully reconstructed.
