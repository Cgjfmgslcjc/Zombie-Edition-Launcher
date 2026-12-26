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

The additional custom routine beginning at RVA `0x000325F0` also remains
unmapped. No Android fast-zombie class has been registered yet; the current
portable SDK's stock `monster_zombie` is a separate entity and must not be
mistaken for this class.
