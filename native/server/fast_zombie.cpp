#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "monsters.h"
#include "schedule.h"
#include "skill.h"
#include "soundent.h"

#include <math.h>

namespace
{
/*
 * The original DLL's task IDs do not fully match the portable SDK.
 * Remap its activity/schedule/cover/movement tasks and custom 0x57-0x5E
 * tasks to local IDs above LAST_COMMON_TASK.
 */
enum FastZombieTasks
{
    TASK_FZ_TURN_YAW_ADD = LAST_COMMON_TASK + 1,
    TASK_FZ_TURN_YAW_SUB,
    TASK_FZ_SET_MEMORY,
    TASK_FZ_CLEAR_MEMORY,
    TASK_FZ_WAIT_ROUTE,
    TASK_FZ_JUMP,
    TASK_FZ_SET_ACTIVITY_IF_NOT_FAILED,
    TASK_FZ_SET_SCHEDULE,
    TASK_FZ_SET_FAIL_SCHEDULE,
    TASK_FZ_SET_ACTIVITY,
    TASK_FZ_SET_MOVE_ACTIVITY,
    TASK_FZ_FIND_LOCAL_COVER,
    TASK_FZ_FIND_GRAPH_COVER,
    TASK_FZ_FIND_FAR_COVER,
    TASK_FZ_FIND_SOUND_COVER
};

Task_t tlFZombieFail[] =
{
    { TASK_TURN_RIGHT, 0.0f },
    { TASK_FZ_SET_ACTIVITY_IF_NOT_FAILED, 1.0f },
    { TASK_WAIT_FACE_ENEMY, 2.0f },
    { TASK_FZ_SET_SCHEDULE, 12.0f },
};
Schedule_t slFZombieFail[] =
{
    { tlFZombieFail, ARRAYSIZE(tlFZombieFail), 0x28B00, 0x24, "FZombieFail" },
};

Task_t tlFZombieExposed[] =
{
    { TASK_TURN_RIGHT, 0.0f },
    { TASK_MELEE_ATTACK1, 0.0f },
    { TASK_FZ_SET_FAIL_SCHEDULE, 46.0f },
    { TASK_FZ_SET_SCHEDULE, 18.0f },
};
Schedule_t slFZombieExposed[] =
{
    { tlFZombieExposed, ARRAYSIZE(tlFZombieExposed), 0x800, 0, "FZombieExposed" },
};

Task_t tlFZombieTakeCoverFromEnemy[] =
{
    { TASK_TURN_RIGHT, 0.0f },
    { TASK_WAIT, 0.2f },
    { TASK_FZ_SET_FAIL_SCHEDULE, 22.0f },
    { TASK_FZ_FIND_LOCAL_COVER, 0.0f },
    { TASK_FZ_SET_MOVE_ACTIVITY, 0.0f },
    { TASK_FZ_WAIT_ROUTE, 0.0f },
    { TASK_FZ_SET_MEMORY, 2.0f },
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
    { TASK_FZ_SET_FAIL_SCHEDULE, 22.0f },
    { TASK_FZ_FIND_GRAPH_COVER, 384.0f },
    { TASK_FZ_SET_MOVE_ACTIVITY, 0.0f },
    { TASK_FZ_WAIT_ROUTE, 0.0f },
    { TASK_FZ_SET_MEMORY, 2.0f },
    { TASK_FACE_HINTNODE, 0.0f },
};
Schedule_t slFZombieTakeCoverFromEnemy2[] =
{
    { tlFZombieTakeCoverFromEnemy2, ARRAYSIZE(tlFZombieTakeCoverFromEnemy2), 0x32000, 0x20, "FZombieTakeCoverFromEnemy2" },
};

Task_t tlFZombieTakeCoverFromBestSound[] =
{
    { TASK_FZ_SET_FAIL_SCHEDULE, 46.0f },
    { TASK_TURN_RIGHT, 0.0f },
    { TASK_FZ_FIND_SOUND_COVER, 0.0f },
    { TASK_FZ_SET_MOVE_ACTIVITY, 0.0f },
    { TASK_FZ_WAIT_ROUTE, 0.0f },
    { TASK_FZ_SET_MEMORY, 2.0f },
    { TASK_FZ_TURN_YAW_ADD, 179.0f },
};
Schedule_t slFZombieTakeCoverFromBestSound[] =
{
    { tlFZombieTakeCoverFromBestSound, ARRAYSIZE(tlFZombieTakeCoverFromBestSound), 0x10000, 0, "FZombieTakeCoverFromBestSound" },
};

Task_t tlFZombieHide[] =
{
    { TASK_TURN_RIGHT, 0.0f },
    { TASK_FZ_SET_ACTIVITY_IF_NOT_FAILED, 1.0f },
    { TASK_WAIT, 2.0f },
    { TASK_FZ_SET_SCHEDULE, 12.0f },
};
Schedule_t slFZombieHide[] =
{
    { tlFZombieHide, ARRAYSIZE(tlFZombieHide), 0x38314, 0x20, "FZombieHide" },
};

Task_t tlFZombieHunt[] =
{
    { TASK_GET_PATH_TO_ENEMY, 0.0f },
    { TASK_FZ_SET_MOVE_ACTIVITY, 0.0f },
    { TASK_FZ_WAIT_ROUTE, 0.0f },
};
Schedule_t slFZombieHunt[] =
{
    { tlFZombieHunt, ARRAYSIZE(tlFZombieHunt), 0x30800, 0x20, "FZombieHunt" },
};

Task_t tlFZombieJump[] =
{
    { TASK_TURN_RIGHT, 0.0f },
    { TASK_FZ_SET_ACTIVITY, 7.0f },
    { TASK_FZ_SET_SCHEDULE, 47.0f },
};
Schedule_t slFZombieJump[] =
{
    { tlFZombieJump, ARRAYSIZE(tlFZombieJump), 0, 0, "FZombieJump" },
};

Task_t tlFZombieJumpAttack[] =
{
    { TASK_FZ_SET_FAIL_SCHEDULE, 48.0f },
    { TASK_FZ_JUMP, 0.0f },
};
Schedule_t slFZombieJumpAttack[] =
{
    { tlFZombieJumpAttack, ARRAYSIZE(tlFZombieJumpAttack), 0, 0, "FZombieJumpAttack" },
};

Task_t tlFZombieJumpLand[] =
{
    { TASK_FZ_SET_FAIL_SCHEDULE, 45.0f },
    { TASK_FZ_SET_ACTIVITY_IF_NOT_FAILED, 1.0f },
    { TASK_FZ_SET_MEMORY, -2147483648.0f },
    { TASK_FZ_FIND_FAR_COVER, 0.0f },
    { TASK_FZ_SET_MOVE_ACTIVITY, 0.0f },
    { TASK_FZ_CLEAR_MEMORY, -2147483648.0f },
    { TASK_FZ_WAIT_ROUTE, 0.0f },
    { TASK_FZ_SET_MEMORY, 2.0f },
    { TASK_FACE_HINTNODE, 0.0f },
    { TASK_FZ_SET_FAIL_SCHEDULE, 22.0f },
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
    int Save(CSave &save) override;
    int Restore(CRestore &restore) override;

    static TYPEDESCRIPTION m_SaveData[];

    float m_flDiviation;
    float m_flNextJump;
    Vector m_vecJumpVelocity;
    int m_iTargetRanderamt;
    int m_iFrustration;

    CUSTOM_SCHEDULES

private:
    BOOL BuildJumpVelocity(float flDist);
    BOOL FindLocalCoverFromEnemy();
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
};
IMPLEMENT_CUSTOM_SCHEDULES(CFastZombie, CBaseMonster)

void CFastZombie::Precache()
{
    PRECACHE_MODEL("models/fastzombie.mdl");
    PRECACHE_SOUND("zombie/claw_strike1.wav");
    PRECACHE_SOUND("zombie/claw_strike2.wav");
    PRECACHE_SOUND("zombie/claw_strike3.wav");
    PRECACHE_SOUND("zombie/claw_miss1.wav");
    PRECACHE_SOUND("zombie/claw_miss2.wav");
    PRECACHE_SOUND("debris/beamstart1.wav");
}

void CFastZombie::Spawn()
{
    Precache();
    SET_MODEL(ENT(pev), "models/fastzombie.mdl");
    UTIL_SetSize(pev, Vector(-16, -16, 0), Vector(16, 16, 72));

    pev->solid = SOLID_SLIDEBOX;
    pev->movetype = MOVETYPE_NONE;
    pev->deadflag = DEAD_NO;
    pev->health = 60.0f;
    pev->friction = 1.0f;

    m_bloodColor = BLOOD_COLOR_GREEN;
    m_flFieldOfView = -0.7f;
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

    if (m_hEnemy.Get() == NULL)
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
    if (m_hEnemy.Get() == NULL)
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
        UTIL_MakeVectors(pev->angles);
        const bool bLeftSlash = (pEvent->event == 1);
        EMIT_SOUND_DYN(ENT(pev), CHAN_WEAPON,
            bLeftSlash ? RANDOM_SOUND_ARRAY(g_FastZombieHitSounds)
                       : RANDOM_SOUND_ARRAY(g_FastZombieMissSounds),
            0.8f, 0.2f, 0, RANDOM_LONG(95, 105));

        CBaseEntity *pHit = CheckTraceHullAttack(
            70.0f, (int)(gSkillData.zombieDmgOneSlash + 10.0f), DMG_SLASH);
        if (pHit && (pHit->pev->flags & (FL_MONSTER | FL_CLIENT)))
        {
            pHit->pev->punchangle.z = bLeftSlash ? 18.0f : -18.0f;
            pHit->pev->punchangle.x = 5.0f;
            if (bLeftSlash)
                pHit->pev->velocity = pHit->pev->velocity + gpGlobals->v_right * 100.0f;
            else
                pHit->pev->velocity = pHit->pev->velocity - gpGlobals->v_right * 100.0f;
        }
        break;
    }
    case 3:
        UTIL_MakeVectors(pev->angles);
        pev->movetype = MOVETYPE_TOSS;
        pev->flags &= ~FL_ONGROUND;
        pev->velocity = m_vecJumpVelocity;
        m_flNextJump = gpGlobals->time + 3.0f;
        EMIT_SOUND_DYN(ENT(pev), CHAN_WEAPON, "debris/beamstart1.wav",
                       0.8f, 0.2f, 0, PITCH_NORM);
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
    if (m_MonsterState == MONSTERSTATE_ALERT)
    {
        if (HasConditions(bits_COND_HEAR_SOUND))
        {
            CSound *pSound = PBestSound();
            if (pSound)
            {
                if (pSound->m_iType & 0x20)
                    return GetScheduleOfType(0x13);
                if (pSound->m_iType & 0x01)
                    return GetScheduleOfType(0x09);
            }
        }
        return CBaseMonster::GetSchedule();
    }

    if (m_MonsterState == MONSTERSTATE_COMBAT)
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

        if (HasConditions(bits_COND_HEAR_SOUND))
        {
            CSound *pSound = PBestSound();
            if (pSound && (pSound->m_iType & 0x20))
                return GetScheduleOfType(0x13);
        }

        if (HasConditions(bits_COND_LIGHT_DAMAGE))
            ++m_iFrustration;
        if (HasConditions(bits_COND_HEAVY_DAMAGE))
            ++m_iFrustration;

        if (HasConditions(bits_COND_CAN_RANGE_ATTACK2))
            return GetScheduleOfType(0x16);
    }

    return CBaseMonster::GetSchedule();
}

BOOL CFastZombie::FindLocalCoverFromEnemy()
{
    if (m_hEnemy.Get() == NULL)
        return FALSE;

    UTIL_MakeVectors(pev->angles);

    Vector vecAway = pev->origin - m_hEnemy->pev->origin;
    vecAway.z = 0.0f;
    if (vecAway.Length2D() < 1.0f)
        vecAway = gpGlobals->v_forward;
    else
        vecAway.Normalize();

    Vector vecRight = gpGlobals->v_right;
    vecRight.z = 0.0f;
    if (vecRight.Length2D() > 1.0f)
        vecRight.Normalize();

    const float flRadius = fminf(CoverRadius() * 0.5f, 384.0f);
    const Vector vecOrigin = pev->origin;
    const Vector vecCandidates[5] =
    {
        vecOrigin + vecAway * flRadius,
        vecOrigin + vecAway * flRadius + vecRight * (flRadius * 0.5f),
        vecOrigin + vecAway * flRadius - vecRight * (flRadius * 0.5f),
        vecOrigin + vecRight * flRadius,
        vecOrigin - vecRight * flRadius
    };

    const Vector vecEnemyEye = m_hEnemy->pev->origin + m_hEnemy->pev->view_ofs;
    for (int i = 0; i < ARRAYSIZE(vecCandidates); ++i)
    {
        Vector vecCandidate = vecCandidates[i];
        vecCandidate.z = vecOrigin.z;

        TraceResult trMove;
        UTIL_TraceHull(vecOrigin, vecCandidate, dont_ignore_monsters,
                       human_hull, ENT(pev), &trMove);
        if (trMove.fStartSolid || trMove.fAllSolid || trMove.flFraction < 1.0f)
            continue;

        TraceResult trSight;
        UTIL_TraceLine(vecEnemyEye, vecCandidate + pev->view_ofs,
                       ignore_monsters, ENT(m_hEnemy->pev), &trSight);
        if (!trSight.fStartSolid && trSight.flFraction >= 1.0f)
            continue;

        if (MoveToLocation(ACT_RUN, 0.0f, vecCandidate))
            return TRUE;
    }

    return FALSE;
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
    case TASK_FZ_SET_ACTIVITY_IF_NOT_FAILED:
        m_IdealActivity = (Activity)(int)pTask->flData;
        if (HasConditions(bits_COND_TASK_FAILED))
            TaskFail();
        else
            TaskComplete();
        return;
    case TASK_FZ_SET_SCHEDULE:
    {
        Schedule_t *pSchedule = GetScheduleOfType((int)pTask->flData);
        if (pSchedule)
            ChangeSchedule(pSchedule);
        else
            TaskFail();
        return;
    }
    case TASK_FZ_SET_FAIL_SCHEDULE:
        m_failSchedule = (int)pTask->flData;
        TaskComplete();
        return;
    case TASK_FZ_SET_ACTIVITY:
        m_IdealActivity = (Activity)(int)pTask->flData;
        TaskComplete();
        return;
    case TASK_FZ_SET_MOVE_ACTIVITY:
        m_movementActivity = (LookupActivity(ACT_RUN) != -1) ? ACT_RUN : ACT_WALK;
        TaskComplete();
        return;
    case TASK_FZ_FIND_LOCAL_COVER:
        if (FindLocalCoverFromEnemy())
            TaskComplete();
        else
            TaskFail();
        return;
    case TASK_FZ_FIND_GRAPH_COVER:
    case TASK_FZ_FIND_FAR_COVER:
    {
        if (m_hEnemy.Get() == NULL)
        {
            TaskFail();
            return;
        }

        float flMaxDist = CoverRadius();
        if (pTask->iTask == TASK_FZ_FIND_GRAPH_COVER)
            flMaxDist = fminf(pTask->flData, flMaxDist * 0.5f);

        if (FindCover(m_hEnemy->pev->origin, m_hEnemy->pev->view_ofs,
                      0.0f, flMaxDist))
            TaskComplete();
        else
            TaskFail();
        return;
    }
    case TASK_FZ_FIND_SOUND_COVER:
    {
        CSound *pSound = PBestSound();
        if (pSound && FindCover(pSound->m_vecOrigin, g_vecZero,
                                0.0f, CoverRadius()))
            TaskComplete();
        else
            TaskFail();
        return;
    }
    case TASK_FZ_SET_MEMORY:
        m_afMemory |= (int)pTask->flData;
        TaskComplete();
        return;
    case TASK_FZ_CLEAR_MEMORY:
        m_afMemory &= ~((int)pTask->flData);
        TaskComplete();
        return;
    case TASK_FZ_WAIT_ROUTE:
    {
        const bool bRouteActive =
            m_movementGoal != MOVEGOAL_NONE &&
            m_iRouteIndex >= 0 &&
            m_iRouteIndex < ROUTE_SIZE &&
            m_Route[m_iRouteIndex].vecLocation.x != 0.0f;
        if (!bRouteActive)
        {
            if (HasConditions(bits_COND_TASK_FAILED))
                TaskFail();
            else
                TaskComplete();
        }
        return;
    }
    case TASK_FZ_JUMP:
        return;
    case TASK_MELEE_ATTACK2:
        if (!HasConditions(bits_COND_TASK_FAILED))
            TaskComplete();
        (void)GetScheduleOfType(0x2E);
        return;
    default:
        CBaseMonster::StartTask(pTask);
        return;
    }
}

void CFastZombie::RunTask(Task_t *pTask)
{
    if (pTask->iTask == TASK_FZ_WAIT_ROUTE)
    {
        if (MovementIsComplete())
        {
            if (HasConditions(bits_COND_TASK_FAILED))
                TaskFail();
            else
                TaskComplete();
        }
        return;
    }

    if (pTask->iTask == TASK_FZ_JUMP || pTask->iTask == TASK_RELOAD)
    {
        MakeIdealYaw(m_vecEnemyLKP);
        ChangeYaw((int)pev->ideal_yaw);

        const bool bFlyDown = (pev->frame <= 1.0f);
        const int iSequence = LookupSequence(bFlyDown ? "fly_down" : "fly_up");
        if (iSequence >= 0)
            pev->sequence = iSequence;
        if (bFlyDown)
            pev->frame = 0.0f;

        ResetSequenceInfo();
        pev->ideal_yaw = 360.0f;

        if ((pev->flags & FL_ONGROUND) &&
            !HasConditions(bits_COND_TASK_FAILED))
            TaskComplete();
        return;
    }

    CBaseMonster::RunTask(pTask);
}

void CFastZombie::PrescheduleThink()
{
    CBaseMonster::PrescheduleThink();

    int iTarget = 255;
    if (CVAR_GET_FLOAT("skill") == 3.0f &&
        m_hEnemy.Get() != NULL &&
        m_hEnemy->pev->view_ofs.x == 0.0f &&
        m_Activity != ACT_RUN &&
        (pev->flags & FL_ONGROUND))
    {
        iTarget = 20;
    }

    m_iTargetRanderamt = iTarget;
    if (pev->renderamt > (float)iTarget)
    {
        if (pev->renderamt >= 255.0f && iTarget < 255)
            SENTENCEG_PlayRndSz(ENT(pev), "*Using...", 0.8f, 0.2f, 0, 100);

        pev->renderamt = (float)fmaxf((float)iTarget, pev->renderamt - 50.0f);
    }
    else if (pev->renderamt < (float)iTarget)
    {
        pev->renderamt = (float)fminf((float)iTarget, pev->renderamt + 50.0f);
    }

    pev->renderfx = (pev->renderamt >= 255.0f) ? 0 : 2;
}

