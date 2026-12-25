# Recovered server behavior: human-to-zombie conversion

This note records the first function family recovered from the supplied `hl.dll`. It is an assembly-derived behavioral specification, not original source code.

## 1. Two-stage transition

The code does not convert the human entity immediately. Each of the four source classes has a short first-stage delay, then a common 30-second mutation phase, then creates a new `monster_zombie`.

| Source class | First-stage delay | `pev->skin` marker | Resulting zombie body |
|---|---:|---:|---|
| `CZombieBarney` | 15 seconds | 1 | 1 — Barney |
| `CZombieGrunt1` | 1 second | 2 | 2 — Human Grunt |
| `CZombieGrunt2` | 1 second | 2 | 3 — Human Grunt with grenades |
| `CZombieScientist` | 3 seconds | 4 | 0 — Scientist |

The first-stage routine sets `pev->deadflag = 1`, stores the skin marker, invokes the `zombify_begin` sentence identifier, sets `pev->nextthink` to the class-specific delay, and installs the corresponding `Mutate` callback.

## 2. `CZombie*::Mutate`

The four `Mutate` methods share the same main transition:

1. Set the source entity bounds to mins `(-16, -16, 0)`, maxs `(16, 16, 36)`.
2. Invoke the `zombify_continues` sentence identifier.
3. Set `pev->deadflag = 2` (`DEAD_DEAD` in the HLSDK constants).
4. Set `pev->movetype = 0` (`MOVETYPE_NONE`).
5. Store the class-specific follow-up callback (`CreateBZombie`, `CreateG1Zombie`, `CreateG2Zombie`, or `CreateZombie`).
6. Set `pev->nextthink = gpGlobals->time + 30.0f`.

One additional class-member field at object offset `0x18c` is assigned `8`; its semantic name has not yet been resolved and should not be copied into the port as an unexplained magic number.

## 3. `CZombie*::Create*`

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
- `0x110`: `skin`
- `0x114`: `body`
- `0x118`: `effects`
- `0x128`: `sequence`
- `0x138`: `framerate`
- `0x170`: `deadflag`

The included `devkit/zombie.fgd` independently lists the same body selector values. This cross-reference removes ambiguity from the raw offsets.

## 4. Port implementation contract

The Android server implementation should preserve the observable sequence:

- begin zombification with the correct class-specific delay and skin marker;
- enter the intermediate dead/dying state and invoke the corresponding sentence;
- make the source entity immobile and keep the 30-second mutation phase;
- create a new `monster_zombie` at the source location;
- set the correct body selector and sequence;
- retain the source-to-zombie relationship.

The common entity-creation helper and the unexplained object field at `this + 0x18c` still need call-graph analysis before this behavior is considered fully reconstructed.
