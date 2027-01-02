# Baby Headcrab reverse engineering

Original source: uploaded Zombie Edition PE32 server DLL.

## Recovered functions

| Function | RVA | Notes |
|---|---:|---|
| Spawn | 0x45290 | Calls CHeadCrab::Spawn, switches to models/baby_headcrab.mdl, sets a 24-unit hull and 10% of the normal headcrab health. |
| SetYawSpeed | 0x45330 | Sets yaw speed to 120. |
| StartTask | 0x45340 | Intercepts TASK_RANGE_ATTACK1, plays the first headcrab attack sound, sets ACT_RANGE_ATTACK1, and installs BabyLeapTouch. Other tasks go to CHeadCrab::StartTask. |
| BabyLeapTouch | 0x453C0 | Rejects non-damageable targets, same-class targets, and CLASS_PLAYER. Only deals the reduced headcrab bite while airborne, then clears Touch. |
| CheckRangeAttack1 | 0x45490 | Uses the stock baby-headcrab ground/nearby target checks. |
| GetScheduleOfType | 0x45500 | Uses the fast range-attack schedule for attack/fail handling. |

Other recovered values:
- Bite damage is 0.3 times gSkillData.headcrabDmgBite.
- Sound volume is 0.8.
- Voice pitch is PITCH_NORM + RANDOM_LONG(40, 50).
- The original BabyCrab::Spawn does not apply the portable SDK's translucent render mode/192 alpha.

## Android port

The CMake SDK source patch adjusts the existing CBabyCrab class rather than registering a duplicate entity:
- health multiplier changed from 0.25 to 0.1;
- SDK transparency setup removed;
- original BabyLeapTouch and StartTask behavior added;
- stock CheckRangeAttack1, GetScheduleOfType, yaw speed, damage scaling, and voice settings retained where they match the recovered binary.

The native Android compile must pass after these source transformations. Gameplay behavior still needs in-engine validation.
