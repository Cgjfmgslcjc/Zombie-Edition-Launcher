#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "schedule.h"
#include "skill.h"

#include <math.h>

namespace
{
/*
 * The original DLL inserts two yaw-adjustment tasks before its common
 * remember/forget/wait tasks. Translate those raw task IDs to the portable
 * SDK's enum values; the original 0x5E leap task is also assigned a local ID.
 */
enum FastZombieTasks
{
    TASK_FZ_TURN_YAW_ADD = LAST_COMMON_TASK + 1,
    TASK_FZ_TURN_YAW_SUB,
    TASK_FZ_JUMP
};

Task_t tlFZombieFail[] =
{
    { TASK_TURN_RIGHT, 0.0f },
    { TASK_SET_FAIL_SCHEDULE, 1.0f },
    { TASK_WAIT_FACE_ENEMY, 2.0f },
    { TASK_CLEAR_FAIL_SCHEDULE, 12.0f },
};
Schedule_t slFZombieFail[] =
{
    { tlFZombieFail, ARRAYSIZE(tlFZombieFail), 0x28B00, 0x24, "FZombieFail" },
};

Task_t tlFZombieExposed[] =
{
    { TASK_TURN_RIGHT, 0.0f },
    { TASK_MELEE_ATTACK1, 0.0f },
    { TASK_PLAY_SEQUENCE, 46.0f },
    { TASK_CLEAR_FAIL_SCHEDULE, 18.0f },
};
Schedule_t slFZombieExposed[] =
{
    { tlFZombieExposed, ARRAYSIZE(tlFZombieExposed), 0x800, 0, "FZombieExposed" },
};

Task_t tlFZombieTakeCoverFromEnemy[] =
{
    { TASK_TURN_RIGHT, 0.0f },
    { TASK_WAIT, 0.2f },
    { TASK_PLAY_SEQUENCE, 22.0f },
    { TASK_FIND_NODE_COVER_FROM_ENEMY, 0.0f },
    { TASK_WALK_PATH, 0.0f },
    { TASK_WAIT_FOR_MOVEMENT, 0.0f },
    { TASK_REMEMBER, 2.0f },
    { TASK_FACE_HINTNODE, 0.0f },
};
Schedule_t slFZombieTakeCoverFromEnemy[] =
{
    { tlFZombieTakeCoverFromEnemy, ARRAYSIZE(tlFZombieTakeCoverFromEnemy), 0x30800, 0x20, "FZombieTakeCoverFromEnemy" },
};

Task_t tlFZombieTakeCoverFromEnemy2[] =
{
    { TASK_TURN_RIGHT, 0.0f },
    { TASK_WAIT, 0.2f },
    { TASK_FACE_HINTNODE, 0.0f },
    { TASK_PLAY_SEQUENCE, 22.0f },
    { TASK_EAT, 384.0f },
    { TASK_WALK_PATH, 0.0f },
    { TASK_WAIT_FOR_MOVEMENT, 0.0f },
    { TASK_REMEMBER, 2.0f },
    { TASK_FACE_HINTNODE, 0.0f },
};
Schedule_t slFZombieTakeCoverFromEnemy2[] =
{
    { tlFZombieTakeCoverFromEnemy2, ARRAYSIZE(tlFZombieTakeCoverFromEnemy2), 0x32000, 0x20, "FZombieTakeCoverFromEnemy2" },
};

Task_t tlFZombieTakeCoverFromBestSound[] =
{
    { TASK_PLAY_SEQUENCE, 46.0f },
    { TASK_TURN_RIGHT, 0.0f },
    { TASK_FIND_LATERAL_COVER_FROM_ENEMY, 0.0f },
    { TASK_WALK_PATH, 0.0f },
    { TASK_WAIT_FOR_MOVEMENT, 0.0f },
    { TASK_REMEMBER, 2.0f },
    { TASK_FZ_TURN_YAW_ADD, 179.0f },
};
Schedule_t slFZombieTakeCoverFromBestSound[] =
{
    { tlFZombieTakeCoverFromBestSound, ARRAYSIZE(tlFZombieTakeCoverFromBestSound), 0x10000, 0, "FZombieTakeCoverFromBestSound" },
};

Task_t tlFZombieHide[] =
{
    { TASK_TURN_RIGHT, 0.0f },
    { TASK_SET_FAIL_SCHEDULE, 1.0f },
    { TASK_WAIT, 2.0f },
    { TASK_CLEAR_FAIL_SCHEDULE, 12.0f },
};
Schedule_t slFZombieHide[] =
{
    { tlFZombieHide, ARRAYSIZE(tlFZombieHide), 0x38314, 0x20, "FZombieHide" },
};

Task_t tlFZombieHunt[] =
{
    { TASK_GET_PATH_TO_ENEMY, 0.0f },
    { TASK_WALK_PATH, 0.0f },
    { TASK_WAIT_FOR_MOVEMENT, 0.0f },
};
Schedule_t slFZombieHunt[] =
{
    { tlFZombieHunt, ARRAYSIZE(tlFZombieHunt), 0x30800, 0x20, "FZombieHunt" },
};

Task_t tlFZombieJump[] =
{
    { TASK_TURN_RIGHT, 0.0f },
    { TASK_PLAY_SEQUENCE_FACE_TARGET, 7.0f },
    { TASK_CLEAR_FAIL_SCHEDULE, 47.0f },
};
Schedule_t slFZombieJump[] =
{
    { tlFZombieJump, ARRAYSIZE(tlFZombieJump), 0, 0, "FZombieJump" },
};

Task_t tlFZombieJumpAttack[] =
{
    { TASK_PLAY_SEQUENCE, 48.0f },
    { TASK_FZ_JUMP, 0.0f },
};
Schedule_t slFZombieJumpAttack[] =
{
    { tlFZombieJumpAttack, ARRAYSIZE(tlFZombieJumpAttack), 0, 0, "FZombieJumpAttack" },
};

Task_t tlFZombieJumpLand[] =
{
    { TASK_PLAY_SEQUENCE, 45.0f },
    { TASK_SET_FAIL_SCHEDULE, 1.0f },
    { TASK_REMEMBER, -2147483648.0f },
    { TASK_FIND_FAR_NODE_COVER_FROM_ENEMY, 0.0f },
    { TASK_WALK_PATH, 0.0f },
    { TASK_FORGET, -2147483648.0f },
    { TASK_WAIT_FOR_MOVEMENT, 0.0f },
    { TASK_REMEMBER, 2.0f },
    { TASK_FACE_HINTNODE, 0.0f },
    { TASK_PLAY_SEQUENCE, 22.0f },
};
Schedule_t slFZombieJumpLand[] =
{
    { tlFZombieJumpLand, ARRAYSIZE(tlFZombieJumpLand), 0, 0, "FZombieJumpLand" },
};

const char *const g_FastZombieHitSounds[] =
{
    "zombie/claw_strike1.wav",
    "zombie/claw_strike2.wav",
    "zombie/claw_strike3.wav",
};
const char *const g_FastZombieMissSounds[] =
{
    "zombie/claw_miss1.wav",
    "zombie/claw_miss2.wav",
};
const char *const g_FastZombiePainSounds[] =
{
    "zombie/zo_pain1.wav",
    "zombie/zo_pain2.wav",
};
const char *const g_FastZombieIdleSounds[] =
{
    "zombie/zo_idle1.wav",
    "zombie/zo_idle2.wav",
    "zombie/zo_idle3.wav",
    "zombie/zo_idle4.wav",
};
const char *const g_FastZombieAlertSounds[] =
{
    "zombie/zo_alert10.wav",
    "zombie/zo_alert20.wav",
    "zombie/zo_alert30.wav",
};
const char *const g_FastZombieAttackSounds[] =
{
    "zombie/zo_attack1.wav",
    "zombie/zo_attack2.wav",
};

template <size_t N>
void PrecacheSoundList(const char *const (&sounds)[N])
{
    for (size_t i = 0; i < N; ++i)
        PRECACHE_SOUND((char *)sounds[i]);
}
}

class CFastZombie : public CBaseMonster
{
public:
    void Spawn() override;
    void Precache() override;
    int Classify() override { return CLASS_ALIEN_MONSTER; }
    void SetYawSpeed() override;
    void HandleAnimEvent(MonsterEvent_t *pEvent) override;
    BOOL CheckRangeAttack1(float flDot, float flDist) override;
    BOOL CheckRangeAttack2(float flDot, float flDist) override;
    void PrescheduleThink() override;
    Schedule_t *GetSchedule() override;
    Schedule_t *GetScheduleOfType(int Type) override;
    void StartTask(Task_t *pTask) override;
    void RunTask(Task_t *pTask) override;
    void PainSound() override;
    void AlertSound() override;
    void IdleSound() override;
    void AttackSound();

    static TYPEDESCRIPTION m_SaveData[];

    float m_flDiviation;
    float m_flNextJump;
    Vector m_vecJumpVelocity;
    int m_iTargetRanderamt;
    int m_iFrustration;

    CUSTOM_SCHEDULES

private:
    BOOL BuildJumpVelocity(float flDist);
};

LINK_ENTITY_TO_CLASS(monster_fast_zombie, CFastZombie)

TYPEDESCRIPTION CFastZombie::m_SaveData[] =
{
    DEFINE_FIELD(CFastZombie, m_flDiviation, FIELD_FLOAT),
    DEFINE_FIELD(CFastZombie, m_flNextJump, FIELD_TIME),
    DEFINE_FIELD(CFastZombie, m_vecJumpVelocity, FIELD_VECTOR),
    DEFINE_FIELD(CFastZombie, m_iTargetRanderamt, FIELD_INTEGER),
    DEFINE_FIELD(CFastZombie, m_iFrustration, FIELD_INTEGER),
};

IMPLEMENT_SAVERESTORE(CFastZombie, CBaseMonster)

DEFINE_CUSTOM_SCHEDULES(CFastZombie)
{
    slFZombieFail,
    slFZombieExposed,
    slFZombieTakeCoverFromEnemy,
    slFZombieTakeCoverFromEnemy2,
    slFZombieTakeCoverFromBestSound,
    slFZombieHide,
    slFZombieHunt,
    slFZombieJump,
    slFZombieJumpAttack,
    slFZombieJumpLand,
}
IMPLEMENT_CUSTOM_SCHEDULES(CFastZombie, CBaseMonster)

void CFastZombie::Precache()
{
    PRECACHE_MODEL("models/fastzombie.mdl");
    PrecacheSoundList(g_FastZombieHitSounds);
    PrecacheSoundList(g_FastZombieMissSounds);
    PrecacheSoundList(g_FastZombiePainSounds);
    PrecacheSoundList(g_FastZombieIdleSounds);
    PrecacheSoundList(g_FastZombieAlertSounds);
    PrecacheSoundList(g_FastZombieAttackSounds);
    PRECACHE_SOUND("debris/beamstart1.wav");
}

void CFastZombie::Spawn()
{
    Precache();
    SET_MODEL(ENT(pev), "models/fastzombie.mdl");
    UTIL_SetSize(pev, Vector(-16, -16, 0), Vector(16, 16, 72));

    pev->solid = SOLID_SLIDEBOX;
    pev->movetype = MOVETYPE_STEP;
    pev->effects = 0;
    pev->sequence = 0;
    pev->health = 60.0f;
    pev->max_health = 60.0f;
    pev->friction = 1.0f;

    m_bloodColor = BLOOD_COLOR_GREEN;
    m_flFieldOfView = -0.7f;
    m_Activity = ACT_RESET;
    m_afCapability = 0x2340;

    m_flDiviation = 0.0f;
    m_flNextJump = 0.0f;
    m_vecJumpVelocity = g_vecZero;
    m_iTargetRanderamt = 20;
    m_iFrustration = 0;

    MonsterInit();
}

void CFastZombie::SetYawSpeed()
{
    pev->yaw_speed = 120.0f;
}

BOOL CFastZombie::BuildJumpVelocity(float flDist)
{
    if (m_flNextJump > gpGlobals->time)
        return FALSE;

    if (flDist > 128.0f && !HasMemory(0x80000000))
        return FALSE;

    if (m_hEnemy == NULL)
        return FALSE;

    const float flGravity = CVAR_GET_FLOAT("sv_gravity");
    if (flGravity <= 0.0f)
        return FALSE;

    const Vector vecStart = pev->origin + Vector(0, 0, 36);
    const Vector vecTarget = pev->origin + Vector(
        RANDOM_FLOAT(-64.0f, 64.0f),
        RANDOM_FLOAT(-64.0f, 64.0f),
        160.0f);

    TraceResult tr;
    UTIL_TraceHull(vecStart, vecTarget, dont_ignore_monsters,
                   human_hull, ENT(pev), &tr);
    if (tr.fStartSolid || tr.fAllSolid || tr.flFraction != 1.0f)
        return FALSE;

    const Vector vecDisplacement = vecTarget - pev->origin;
    const float flScale = sqrtf(320.0f * flGravity) / 160.0f;
    m_vecJumpVelocity = vecDisplacement * flScale;
    return TRUE;
}

BOOL CFastZombie::CheckRangeAttack1(float flDot, float flDist)
{
    (void)flDot;
    return BuildJumpVelocity(flDist);
}

BOOL CFastZombie::CheckRangeAttack2(float flDot, float flDist)
{
    (void)flDot;
    if (m_hEnemy == NULL)
        return FALSE;

    if (!(m_hEnemy->pev->flags & FL_ONGROUND))
        return FALSE;

    if (m_flNextJump > gpGlobals->time)
        return FALSE;

    if (!HasConditions(bits_COND_ENEMY_OCCLUDED) && flDist <= 512.0f)
        return TRUE;

    return BuildJumpVelocity(flDist);
}

void CFastZombie::HandleAnimEvent(MonsterEvent_t *pEvent)
{
    switch (pEvent->event)
    {
    case 1:
    case 2:
    {
        CBaseEntity *pHit = CheckTraceHullAttack(
            70.0f, (int)(gSkillData.zombieDmgOneSlash + 10.0f), DMG_SLASH);
        if (pHit)
        {
            EMIT_SOUND_DYN(ENT(pev), CHAN_WEAPON,
                RANDOM_SOUND_ARRAY(g_FastZombieHitSounds),
                1.0f, ATTN_NORM, 0, RANDOM_LONG(95, 105));
        }
        else
        {
            EMIT_SOUND_DYN(ENT(pev), CHAN_WEAPON,
                RANDOM_SOUND_ARRAY(g_FastZombieMissSounds),
                1.0f, ATTN_NORM, 0, RANDOM_LONG(95, 105));
        }
        break;
    }
    case 3:
        pev->movetype = MOVETYPE_TOSS;
        pev->flags &= ~FL_ONGROUND;
        pev->velocity = m_vecJumpVelocity;
        m_flNextJump = gpGlobals->time + 3.0f;
        EMIT_SOUND_DYN(ENT(pev), CHAN_BODY, "debris/beamstart1.wav",
                       1.0f, ATTN_NORM, 0, PITCH_NORM);
        break;
    default:
        CBaseMonster::HandleAnimEvent(pEvent);
        break;
    }
}

Schedule_t *CFastZombie::GetScheduleOfType(int Type)
{
    switch (Type)
    {
    case 0x08:
        if (m_MonsterState == MONSTERSTATE_COMBAT)
            return slFZombieHide;
        break;
    case 0x0C:
        return slFZombieHunt;
    case 0x12:
        return (pev->health > 30.0f) ? slFZombieTakeCoverFromEnemy
                                    : slFZombieTakeCoverFromEnemy2;
    case 0x13:
        return slFZombieTakeCoverFromBestSound;
    case 0x17:
    case 0x2E:
    case 0x2F:
        return slFZombieJumpAttack;
    case 0x29:
        if (m_MonsterState == MONSTERSTATE_COMBAT)
            return slFZombieFail;
        break;
    case 0x2D:
        return slFZombieExposed;
    case 0x30:
        return slFZombieJumpLand;
    default:
        break;
    }

    return CBaseMonster::GetScheduleOfType(Type);
}

Schedule_t *CFastZombie::GetSchedule()
{
    if (m_MonsterState == MONSTERSTATE_ALERT ||
        m_MonsterState == MONSTERSTATE_COMBAT)
    {
        if (HasConditions(bits_COND_ENEMY_DEAD))
            return CBaseMonster::GetSchedule();

        if (pev->movetype == MOVETYPE_TOSS)
        {
            if (pev->flags & FL_ONGROUND)
            {
                pev->movetype = MOVETYPE_STEP;
                return GetScheduleOfType(0x30);
            }
            return GetScheduleOfType(0x2E);
        }

        if (m_MonsterState == MONSTERSTATE_COMBAT)
        {
            if (HasConditions(bits_COND_LIGHT_DAMAGE))
                ++m_iFrustration;
            if (HasConditions(bits_COND_HEAVY_DAMAGE))
                ++m_iFrustration;

            if (HasConditions(bits_COND_CAN_RANGE_ATTACK2))
                return CBaseMonster::GetScheduleOfType(0x16);
        }
    }

    return CBaseMonster::GetSchedule();
}

void CFastZombie::StartTask(Task_t *pTask)
{
    switch (pTask->iTask)
    {
    case TASK_FZ_TURN_YAW_ADD:
        pev->ideal_yaw = UTIL_AngleMod(pev->angles.y + pTask->flData);
        TaskComplete();
        return;
    case TASK_FZ_TURN_YAW_SUB:
        pev->ideal_yaw = UTIL_AngleMod(pev->angles.y - pTask->flData);
        TaskComplete();
        return;
    case TASK_FZ_JUMP:
        return;
    case TASK_MELEE_ATTACK2:
    {
        Schedule_t *pJumpSchedule = GetScheduleOfType(0x2E);
        if (pJumpSchedule)
            ChangeSchedule(pJumpSchedule);
        return;
    }
    default:
        CBaseMonster::StartTask(pTask);
        return;
    }
}

void CFastZombie::RunTask(Task_t *pTask)
{
    if (pTask->iTask == TASK_FZ_JUMP || pTask->iTask == TASK_RELOAD)
    {
        MakeIdealYaw(m_vecEnemyLKP);
        SetTurnActivity();

        const char *pszSequence = (pev->frame <= 0.0f) ? "fly_down" : "fly_up";
        const int iSequence = LookupSequence(pszSequence);
        if (iSequence >= 0 && pev->sequence != iSequence)
        {
            pev->sequence = iSequence;
            ResetSequenceInfo();
        }

        StudioFrameAdvance();
        DispatchAnimEvents();
        if (m_fSequenceFinished)
            TaskComplete();
        return;
    }

    CBaseMonster::RunTask(pTask);
}

void CFastZombie::PrescheduleThink()
{
    CBaseMonster::PrescheduleThink();

    int iTarget = 255;
    if (CVAR_GET_FLOAT("skill") >= 3.0f &&
        m_hEnemy != NULL &&
        m_MonsterState != MONSTERSTATE_COMBAT &&
        (pev->flags & FL_ONGROUND) &&
        m_Activity != ACT_RUN)
    {
        iTarget = 20;
    }

    m_iTargetRanderamt = iTarget;
    if (pev->renderamt < (float)iTarget)
        pev->renderamt = (float)fminf((float)iTarget, pev->renderamt + 1.0f);
    else if (pev->renderamt > (float)iTarget)
        pev->renderamt = (float)fmaxf((float)iTarget, pev->renderamt - 1.0f);

    if (pev->renderamt >= 255.0f)
        pev->renderfx = 0;
    else
        pev->renderfx = 2;
}

void CFastZombie::PainSound()
{
    EMIT_SOUND_DYN(ENT(pev), CHAN_VOICE,
        RANDOM_SOUND_ARRAY(g_FastZombiePainSounds),
        1.0f, ATTN_NORM, 0, RANDOM_LONG(95, 105));
}

void CFastZombie::AlertSound()
{
    EMIT_SOUND_DYN(ENT(pev), CHAN_VOICE,
        RANDOM_SOUND_ARRAY(g_FastZombieAlertSounds),
        1.0f, ATTN_NORM, 0, RANDOM_LONG(95, 105));
}

void CFastZombie::IdleSound()
{
    EMIT_SOUND_DYN(ENT(pev), CHAN_VOICE,
        RANDOM_SOUND_ARRAY(g_FastZombieIdleSounds),
        1.0f, ATTN_NORM, 0, RANDOM_LONG(95, 105));
}

void CFastZombie::AttackSound()
{
    EMIT_SOUND_DYN(ENT(pev), CHAN_VOICE,
        RANDOM_SOUND_ARRAY(g_FastZombieAttackSounds),
        1.0f, ATTN_NORM, 0, RANDOM_LONG(95, 105));
}
